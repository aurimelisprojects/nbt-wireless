/* nbtwifi: the rtw88 driver as an ordinary program.
 *   nbtwifi info               switches the chip on, loads its firmware, reads its settings
 *   nbtwifi scan [channel...]  additionally listens for beacons (sends nothing itself)
 *   nbtwifi ap <name> <channel> <seconds>   WPA2 network for tests, password in the environment variable NBTWIFI_PASS
 *   nbtwifi carplay <name> <channel> <seconds> <car's Bluetooth address>   the network for wireless CarPlay (carlink.c) */
#include <signal.h>
#include "main.h"
#include "reg.h"
#include "regd.h"
#include "debug.h"
#include "fw.h"
#include "rtw8821a.h"
#include "rtw8812a.h"
#include "rtw8822b.h"
#include "rtw8723d.h"
#include "hci_usb.h"
#include "usbio.h"
#include "ap.h"
#include "testnet.h"
#include "carlink.h"
#include "channel.h"

_Static_assert(sizeof(struct rtw_vif) <= sizeof(((struct ieee80211_vif *)0)->drv_priv), "vif size");
_Static_assert(sizeof(struct rtw_sta_info) <= sizeof(((struct ieee80211_sta *)0)->drv_priv), "sta size");
_Static_assert(sizeof(struct ieee80211_rx_status) <= sizeof(((struct sk_buff *)0)->cb), "rx status size");

static volatile sig_atomic_t g_stop;
static void on_signal(int s) { (void)s; g_stop = 1; }

static struct { u8 bssid[6]; char ssid[33]; int signal, freq, n; bool rsn; } g_bss[128];
static unsigned g_nbss, g_frames, g_bad;

static void beacon(const struct ieee80211_mgmt *m, unsigned len, const struct ieee80211_rx_status *st)
{
    const u8 *ie = m->u.beacon.variable, *end = (const u8 *)m + len;
    unsigned i, k;
    for (i = 0; i < g_nbss && memcmp(g_bss[i].bssid, m->bssid, 6); ++i) ;
    if (i == ARRAY_SIZE(g_bss)) return;
    if (i == g_nbss) { ++g_nbss; memcpy(g_bss[i].bssid, m->bssid, 6); g_bss[i].signal = -200; }
    for (; ie + 2 <= end && ie + 2 + ie[1] <= end; ie += 2 + ie[1]) {
        if (ie[0] == 0 && ie[1] <= 32)
            for (k = 0; k < ie[1]; ++k) g_bss[i].ssid[k] = ie[2 + k] >= 32 ? (char)ie[2 + k] : '.';
        if (ie[0] == 48) g_bss[i].rsn = true;
    }
    if (st->signal > g_bss[i].signal) g_bss[i].signal = st->signal;
    g_bss[i].freq = st->freq;
    ++g_bss[i].n;
}
static bool g_ap, g_carplay;
static unsigned bcntest, g_fw_pages[3]; extern unsigned nbt_rsvd_count[3], nbt_bcn_nohold; void ap_beacon_test(struct rtw_dev *, unsigned);
void ap_on_join(struct rtw_dev *d, const u8 *mac, int aid) { testnet_join(d, mac); if (g_carplay) carlink_join(d, mac, aid); }
void ap_on_leave(struct rtw_dev *d, const u8 *mac, int aid, const char *why) { if (g_carplay) carlink_leave(d, mac, aid, why); }
/* pauses of the main loop: how long one part kept the others waiting */
static struct { unsigned worst[3], over50, over200; u64 when[3]; } g_pause;
static u64 part(int k, u64 since)
{
    static u64 told; u64 now = compat_ms(); unsigned t = (unsigned)(now - since);
    static const char *const what[3] = { "radio", "driver's own work", "CarPlay link" };
    if (t > g_pause.worst[k]) { g_pause.worst[k] = t; g_pause.when[k] = now; }
    if (t > 50) ++g_pause.over50;
    if (t > 200) { ++g_pause.over200; if (now - told > 5000) { told = now; printf("%6u.%03u pause: %s took %u ms\n", (unsigned)(now / 1000), (unsigned)(now % 1000), what[k], t); fflush(stdout); } }
    return now;
}
void ap_on_frame(struct rtw_dev *d, const u8 *f, unsigned n) { if (g_carplay) carlink_frame(d, f, n); else testnet_frame(d, f, n); }
void ieee80211_rx_irqsafe(struct ieee80211_hw *hw, struct sk_buff *skb)
{
    const struct ieee80211_rx_status *st = IEEE80211_SKB_RXCB(skb);
    const struct ieee80211_mgmt *m = (const void *)skb->data;
    ++g_frames;
    if (st->flag & RX_FLAG_FAILED_FCS_CRC) ++g_bad;
    else if (skb->len > 40 && (ieee80211_is_beacon(m->frame_control) || ieee80211_is_probe_resp(m->frame_control)))
        beacon(m, skb->len - 4, st);
    if (g_ap && !(st->flag & RX_FLAG_FAILED_FCS_CRC) && skb->len > 4) { skb->len -= 4; ap_receive(hw->priv, skb); }
    compat_free_skb(skb);
}
static int set_channel(struct rtw_dev *d, int ch)
{
    struct ieee80211_supported_band *b = d->hw->wiphy->bands[ch > 14 ? NL80211_BAND_5GHZ : NL80211_BAND_2GHZ];
    int i;
    for (i = 0; b && i < b->n_channels; ++i)
        if (b->channels[i].hw_value == ch) {
            struct cfg80211_chan_def *c = &d->hw->conf.chandef;
            c->chan = &b->channels[i];
            c->width = NL80211_CHAN_WIDTH_20_NOHT;
            c->center_freq1 = c->chan->center_freq;
            rtw_set_channel(d);
            return 0;
        }
    return -1;
}

static const struct rtw_chip_info *const g_chips[] = { [USBIO_8821A] = &rtw8821a_hw_spec, [USBIO_8812A] = &rtw8812a_hw_spec,
                                                       [USBIO_8822B] = &rtw8822b_hw_spec, [USBIO_8723D] = &rtw8723d_hw_spec };
static const char *chip_name(const struct rtw_dev *d)
{
    switch (d->chip->id) {
    case RTW_CHIP_TYPE_8812A: return "8812A";
    case RTW_CHIP_TYPE_8822B: return "8822B";
    case RTW_CHIP_TYPE_8723D: return "8723D";
    default: return "8821A";
    }
}

#ifdef CONFIG_RTW88_DEBUG
/* The driver's own debug messages. They are off (the mask is 0) unless the controller starts us with NBTWIFI_DEBUG, which
 * "install.py start --adapter-debug" asks for: then the log shows how far an adapter that does not start came. The count
 * is limited, so that the start is still in the log later. */
#define DBG_MAX 1500
void rtw_dbg(struct rtw_dev *rtwdev, enum rtw_debug_mask mask, const char *fmt, ...)
{
    static unsigned lines;
    char b[400];
    va_list a;
    (void)rtwdev;
    if (!(rtw_debug_mask & mask) || lines > DBG_MAX) return;
    if (lines++ == DBG_MAX) { compat_log("debug", "%u debug lines written: the rest is left out", DBG_MAX); return; }
    va_start(a, fmt);
    vsnprintf(b, sizeof(b), fmt, a);
    va_end(a);
    compat_log("debug", "%s", b);
}
#endif

int main(int argc, char **argv)
{
    static const int all[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116,
                               132, 136, 140, 149, 153, 157, 161, 165 };
    struct rtw_dev *d;
    bool scan = argc > 1 && !strcmp(argv[1], "scan");
    unsigned i, n = argc > 2 ? (unsigned)argc - 2 : ARRAY_SIZE(all);
    int rc = 1;

    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);
    signal(SIGHUP, on_signal);
    if (getenv("NBTWIFI_DEBUG")) {   /* not the messages of every packet and of the periodic tuning */
        rtw_debug_mask = RTW_DBG_ALL & ~(unsigned)(RTW_DBG_TX | RTW_DBG_RX | RTW_DBG_PS | RTW_DBG_CFO | RTW_DBG_PATH_DIV | RTW_DBG_ADAPTIVITY);
        compat_log("debug", "the driver's debug messages are on (at most %u lines)", DBG_MAX);
    }
    d = hci_usb_open(g_chips);
    if (!d) return 1;
    if (rtw_core_init(d) || rtw_chip_info_setup(d) || hci_usb_phy_cfg(d) || rtw_register_hw(d, d->hw)) {
        compat_log("err", "chip setup failed");
        goto out;
    }
    printf("chip %s cut %u, RF paths %u, firmware %u.%u, address %02x:%02x:%02x:xx:xx:xx, rfe %u, crystal %02x\n",
           chip_name(d), d->hal.cut_version, d->hal.rf_path_num, d->fw.version, d->fw.sub_version, d->efuse.addr[0], d->efuse.addr[1],
           d->efuse.addr[2], d->efuse.rfe_option, d->efuse.crystal_cap);
    printf("efuse country=\"%c%c\" (0x%02x 0x%02x), efuse_regd=%u, hw_cap(bw=%u nss=%u ptcl=%u), active_regd=%u (%c%c)\n",
           (d->efuse.country_code[0] >= 32 && d->efuse.country_code[0] < 127) ? d->efuse.country_code[0] : '?',
           (d->efuse.country_code[1] >= 32 && d->efuse.country_code[1] < 127) ? d->efuse.country_code[1] : '?',
           (u8)d->efuse.country_code[0], (u8)d->efuse.country_code[1],
           d->efuse.regd, d->efuse.hw_cap.bw, d->efuse.hw_cap.nss, d->efuse.hw_cap.ptcl,
           rtw_regd_get(d), d->regd.regulatory->alpha2[0], d->regd.regulatory->alpha2[1]);
    if (rtw_core_start(d)) { compat_log("err", "start failed"); goto out; }
    printf("radio on: MCUFW %08x CR %04x\n", rtw_read32(d, REG_MCUFW_CTRL), rtw_read16(d, REG_CR));
    memcpy(g_fw_pages, nbt_rsvd_count, sizeof(g_fw_pages));   /* the RTL8822B's firmware went through the beacon's page: not counted below */
    rc = 0;
    if (getenv("NBTWIFI_BCNTEST")) bcntest = (unsigned)atoi(getenv("NBTWIFI_BCNTEST"));
    nbt_bcn_nohold = !!getenv("NBTWIFI_NOHOLD");
    g_carplay = argc > 5 && !strcmp(argv[1], "carplay");
    if (g_carplay) testnet_quiet = true;
    if (getenv("NBTWIFI_QUIET")) testnet_quiet = true;   /* no pings of our own: the computer on the other side measures */
    if (g_carplay || (argc > 4 && !strcmp(argv[1], "ap"))) {
        u64 end = compat_ms() + 1000u * (u64)atoi(argv[4]);
        int asked = atoi(argv[3]), ch = channel_for(d->hw->wiphy, asked);   /* ch: the channel really used, for everybody below */
        char chs[16];
        snprintf(chs, sizeof(chs), "%d", ch);
        if (ch != asked) {   /* the controller reads this line: the number at its end */
            printf("channel %d is not possible with this adapter (%s GHz only): using channel %d\n", asked, ch > 14 ? "5" : "2.4", ch);
            fflush(stdout);
        }
        if (set_channel(d, ch) || !getenv("NBTWIFI_PASS") || ap_start(d, argv[2], getenv("NBTWIFI_PASS"), ch)) { compat_log("err", "AP start failed"); rc = 1; goto off; }
        {
            u16 tim_off = 0, tim_len = 0;
            struct sk_buff *bcn = ieee80211_beacon_get_tim(d->hw, NULL, &tim_off, &tim_len, 0);
            struct sk_buff *prb = ieee80211_proberesp_get(d->hw, NULL);
            struct sk_buff *frames[2] = { bcn, prb };
            const char *names[2] = { "beacon", "probe_resp" };
            int fi;
            printf("txpwr ch %d (regd=%u, base5g_grp0=%u): OFDM 6M..54M idx=[%u %u %u %u %u %u %u %u], by_rate_5g=[%d %d %d %d %d %d %d %d], lmt_5g_ww_ofdm=%d, lmt_5g_etsi_ofdm=%d\n",
                   ch, rtw_regd_get(d), d->efuse.txpwr_idx_table[0].pwr_idx_5g.bw40_base[0],
                   d->hal.tx_pwr_tbl[0][DESC_RATE6M], d->hal.tx_pwr_tbl[0][DESC_RATE9M],
                   d->hal.tx_pwr_tbl[0][DESC_RATE12M], d->hal.tx_pwr_tbl[0][DESC_RATE18M],
                   d->hal.tx_pwr_tbl[0][DESC_RATE24M], d->hal.tx_pwr_tbl[0][DESC_RATE36M],
                   d->hal.tx_pwr_tbl[0][DESC_RATE48M], d->hal.tx_pwr_tbl[0][DESC_RATE54M],
                   d->hal.tx_pwr_by_rate_offset_5g[0][DESC_RATE6M], d->hal.tx_pwr_by_rate_offset_5g[0][DESC_RATE9M],
                   d->hal.tx_pwr_by_rate_offset_5g[0][DESC_RATE12M], d->hal.tx_pwr_by_rate_offset_5g[0][DESC_RATE18M],
                   d->hal.tx_pwr_by_rate_offset_5g[0][DESC_RATE24M], d->hal.tx_pwr_by_rate_offset_5g[0][DESC_RATE36M],
                   d->hal.tx_pwr_by_rate_offset_5g[0][DESC_RATE48M], d->hal.tx_pwr_by_rate_offset_5g[0][DESC_RATE54M],
                   d->hal.tx_pwr_limit_5g[RTW_REGD_WW][0][RTW_RATE_SECTION_OFDM][14],
                   d->hal.tx_pwr_limit_5g[RTW_REGD_ETSI][0][RTW_RATE_SECTION_OFDM][14]);
            for (fi = 0; fi < 2; ++fi) {
                struct sk_buff *f = frames[fi];
                if (f && f->len >= 36) {
                    const struct ieee80211_mgmt *mgmt = (const void *)f->data;
                    const u8 *ie = mgmt->u.beacon.variable, *ie_end = f->data + f->len;
                    printf("%s len=%u capab=0x%04x bint=%u IEs:", names[fi], f->len,
                           le16_to_cpu(mgmt->u.beacon.capab_info), le16_to_cpu(mgmt->u.beacon.beacon_int));
                    while (ie + 2 <= ie_end && ie + 2 + ie[1] <= ie_end) {
                        u8 id = ie[0], ilen = ie[1];
                        printf(" [id=%u len=%u", id, ilen);
                        if (id == 1 || id == 50) {
                            u8 k;
                            printf(" rates=");
                            for (k = 0; k < ilen; ++k) {
                                u8 r = ie[2 + k];
                                printf("%s%.1f%s", k ? "," : "", (r & 0x7f) * 0.5, (r & 0x80) ? "*" : "");
                            }
                        } else if (id == 3 && ilen == 1) {
                            printf(" ds_ch=%u", ie[2]);
                        }
                        printf("]");
                        ie += 2 + ilen;
                    }
                    printf("\n");
                }
                compat_free_skb(f);
            }
        }
        printf("announcing \"%s\" on channel %s\n", argv[2], ch == asked ? argv[3] : chs);
        fflush(stdout);
        if (g_carplay && carlink_start(d, argv[2], getenv("NBTWIFI_PASS"), ch, argv[5])) { rc = 1; ap_stop(d); goto off; }
        g_ap = true;
        while (compat_ms() < end && !g_stop) {
            u64 t = compat_ms();
            if (hci_usb_poll(d, g_carplay || testnet_hook ? 1 : 20) < 0) { compat_log("err", "USB receive failed"); rc = 1; break; }
            t = part(0, t);
            compat_run_work();
            t = part(1, t);
            if (g_carplay) carlink_poll(); else testnet_poll(d);
            part(2, t);
            if (bcntest) ap_beacon_test(d, bcntest);
        }
        printf("%u frames heard\n", g_frames);
        printf("usb queue: a frame was sent after at most %u ms (the program noticed after at most %u ms), full %u times, failed %u, reads failed %u\n", usbio_tx_longest, usbio_tx_seen, usbio_tx_full, usbio_tx_bad, usbio_rx_bad);
        printf("main loop: longest pause radio %u ms (at %u s), driver %u ms (at %u s), CarPlay link %u ms (at %u s); over 50 ms %u times, over 200 ms %u times\n", g_pause.worst[0], (unsigned)(g_pause.when[0] / 1000),
               g_pause.worst[1], (unsigned)(g_pause.when[1] / 1000), g_pause.worst[2], (unsigned)(g_pause.when[2] / 1000), g_pause.over50, g_pause.over200);
        printf("beacon pages: %u written, %u repeated, %u given up\n", nbt_rsvd_count[0] - g_fw_pages[0], nbt_rsvd_count[1] - g_fw_pages[1], nbt_rsvd_count[2] - g_fw_pages[2]);
        ap_stop(d);
    }
    for (i = 0; scan && i < n && !g_stop; ++i) {
        u64 end;
        int ch = argc > 2 ? atoi(argv[2 + i]) : all[i];
        unsigned f = g_frames;
        if (set_channel(d, ch)) continue;
        for (end = compat_ms() + 250; compat_ms() < end && !g_stop;)
            if (hci_usb_poll(d, 50) < 0) { compat_log("err", "USB receive failed"); rc = 1; goto off; }
        compat_run_work();
        printf("channel %3d: %u frames\n", ch, g_frames - f);
    }
    for (i = 0; i < g_nbss; ++i)
        printf("%4d dBm  %d MHz  %s  %3d x  %s\n", g_bss[i].signal, g_bss[i].freq, g_bss[i].rsn ? "WPA2" : "    ", g_bss[i].n,
               g_bss[i].ssid[0] ? g_bss[i].ssid : "(hidden)");
    if (scan) printf("%u networks, %u frames, %u damaged\n", g_nbss, g_frames, g_bad);
off:
    d->chip->ops->power_off(d);
out:
    hci_usb_close();
    return rc;
}
