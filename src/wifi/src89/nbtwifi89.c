/* nbtwifi89: ../src/nbtwifi.c with the rtw89 driver, for the RTL8851BU of the TP-Link Archer TX10UB Nano. Never run with the adapter.
 *   nbtwifi89 switch             the adapter is still a disk with drivers for Windows (0bda:1a2b): ejects it (cdmode.c)
 *   nbtwifi89 info               switches the chip on, loads its firmware, reads its settings
 *   nbtwifi89 scan [channel...]  additionally listens for beacons (sends nothing itself)
 *   nbtwifi89 ap <name> <channel> <seconds>   WPA2 network for tests, password in the environment variable NBTWIFI_PASS
 *   nbtwifi89 carplay <name> <channel> <seconds> <car's Bluetooth address>   the network for wireless CarPlay (carlink.c) */
#include <signal.h>
#include "main.h"
#include "debug.h"
#include "fw.h"
#include "rtw8851b.h"
#include "hci89_usb.h"
#include "usbio.h"
#include "ap.h"
#include "testnet.h"
#include "carlink.h"
#include "channel.h"
#include "cdmode.h"

static const struct rtw89_driver_info g_chip = { .chip = &rtw8851b_chip_info };   /* as in ../rtw89/rtw8851bu.c */
static volatile sig_atomic_t g_stop;
static void on_signal(int s) { (void)s; g_stop = 1; }
static struct { u8 bssid[6]; char ssid[33]; int signal, freq, n; bool rsn; } g_bss[128];
static unsigned g_nbss, g_frames, g_bad;
static bool g_ap, g_carplay;
bool nbt89_restart;   /* the driver gave the chip up: compat89/mac80211_ax.h, ieee80211_restart_hw() */

static void beacon(const struct ieee80211_mgmt *m, unsigned len, const struct ieee80211_rx_status *st)
{
    const u8 *ie = m->u.beacon.variable, *end = (const u8 *)m + len;
    unsigned i, k;
    for (i = 0; i < g_nbss && memcmp(g_bss[i].bssid, m->bssid, 6); ++i) ;
    if (i == ARRAY_SIZE(g_bss)) return;
    if (i == g_nbss) { ++g_nbss; memcpy(g_bss[i].bssid, m->bssid, 6); g_bss[i].signal = -200; }
    for (; ie + 2 <= end && ie + 2 + ie[1] <= end; ie += 2 + ie[1]) {
        if (ie[0] == 0 && ie[1] <= 32) for (k = 0; k < ie[1]; ++k) g_bss[i].ssid[k] = ie[2 + k] >= 32 ? (char)ie[2 + k] : '.';
        if (ie[0] == 48) g_bss[i].rsn = true;
    }
    if (st->signal > g_bss[i].signal) g_bss[i].signal = st->signal;
    g_bss[i].freq = st->freq;
    ++g_bss[i].n;
}
void ap_on_join(struct rtw_dev *d, const u8 *mac, int aid) { testnet_join(d, mac); if (g_carplay) carlink_join(d, mac, aid); }
void ap_on_leave(struct rtw_dev *d, const u8 *mac, int aid, const char *why) { if (g_carplay) carlink_leave(d, mac, aid, why); }
void ap_on_frame(struct rtw_dev *d, const u8 *f, unsigned n) { if (g_carplay) carlink_frame(d, f, n); else testnet_frame(d, f, n); }
void ieee80211_rx_irqsafe(struct ieee80211_hw *hw, struct sk_buff *skb)   /* the frame has its 4 bytes FCS at the end, as with rtw88 */
{
    const struct ieee80211_rx_status *st = IEEE80211_SKB_RXCB(skb);
    const struct ieee80211_mgmt *m = (const void *)skb->data;
    ++g_frames;
    if (st->flag & RX_FLAG_FAILED_FCS_CRC) ++g_bad;
    else if (skb->len > 40 && (ieee80211_is_beacon(m->frame_control) || ieee80211_is_probe_resp(m->frame_control))) beacon(m, skb->len - 4, st);
    if (g_ap && !(st->flag & RX_FLAG_FAILED_FCS_CRC) && skb->len > 4) { skb->len -= 4; ap_receive(hw->priv, skb); }
    compat_free_skb(skb);
}
static int set_channel(struct rtw_dev *d, int ch)
{
    struct ieee80211_supported_band *b = d->hw->wiphy->bands[ch > 14 ? NL80211_BAND_5GHZ : NL80211_BAND_2GHZ];
    int i;
    for (i = 0; b && i < b->n_channels; ++i)
        if (b->channels[i].hw_value == ch) {
            cfg80211_chandef_create(&d->hw->conf.chandef, &b->channels[i], 0);   /* 20 MHz */
            return d->ops->config(d->hw, -1, IEEE80211_CONF_CHANGE_CHANNEL);
        }
    return -1;
}

int main(int argc, char **argv)
{
    static const int all[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116,
                               132, 136, 140, 149, 153, 157, 161, 165 };
    struct rtw_dev *d;
    bool scan = argc > 1 && !strcmp(argv[1], "scan");
    unsigned i, n = argc > 2 ? (unsigned)argc - 2 : ARRAY_SIZE(all);
    int rc = 1;

    if (argc > 1 && !strcmp(argv[1], "switch")) return cdmode_switch();
    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);
    signal(SIGHUP, on_signal);
    if (getenv("NBTWIFI_DEBUG")) {   /* not the messages of every packet and of the periodic tuning */
        rtw89_debug_mask = ~(unsigned)(RTW89_DBG_TXRX | RTW89_DBG_RA | RTW89_DBG_CFO | RTW89_DBG_DIG | RTW89_DBG_EDCCA | RTW89_DBG_BTC | RTW89_DBG_HCI);
        compat_log("debug", "the driver's debug messages are on");
    }
    d = hci_usb_open(&g_chip);
    if (!d) return 1;
    if (rtw89_core_init(d) || rtw89_chip_info_setup(d) || rtw89_core_register(d)) { compat_log("err", "chip setup failed"); goto out; }
    set_bit(RTW89_FLAG_PROBE_DONE, d->flags);
    /* "install.py report" looks for this line: "chip ... cut ..., RF paths ..., firmware ..." */
    printf("chip 8851B cut %u, RF paths %u, firmware %u.%u.%u.%u, address %02x:%02x:%02x:xx:xx:xx, rfe %u, crystal %02x\n", d->hal.cv, d->chip->rf_path_num,
           d->fw.normal.major_ver, d->fw.normal.minor_ver, d->fw.normal.sub_ver, d->fw.normal.sub_idex, d->efuse.addr[0], d->efuse.addr[1],
           d->efuse.addr[2], d->efuse.rfe_type, d->efuse.xtal_cap);
    if (d->ops->start(d->hw)) { compat_log("err", "start failed"); goto out; }
    printf("radio on\n");
    fflush(stdout);
    rc = 0;
    g_carplay = argc > 5 && !strcmp(argv[1], "carplay");
    if (g_carplay || getenv("NBTWIFI_QUIET")) testnet_quiet = true;
    if (g_carplay || (argc > 4 && !strcmp(argv[1], "ap"))) {
        u64 end = compat_ms() + 1000u * (u64)atoi(argv[4]);
        int asked = atoi(argv[3]), ch = channel_for(d->hw->wiphy, asked);
        if (ch != asked) printf("channel %d is not possible with this adapter (%s GHz only): using channel %d\n", asked, ch > 14 ? "5" : "2.4", ch);
        if (set_channel(d, ch) || !getenv("NBTWIFI_PASS") || ap_start(d, argv[2], getenv("NBTWIFI_PASS"), ch)) { compat_log("err", "AP start failed"); rc = 1; goto off; }
        printf("announcing \"%s\" on channel %d\n", argv[2], ch);
        fflush(stdout);
        if (g_carplay && carlink_start(d, argv[2], getenv("NBTWIFI_PASS"), ch, argv[5])) { rc = 1; ap_stop(d); goto off; }
        g_ap = true;
        while (compat_ms() < end && !g_stop) {
            if (hci_usb_poll(d, g_carplay || testnet_hook ? 1 : 20) < 0) { compat_log("err", "USB receive failed"); rc = 1; break; }
            compat_run_work();
            if (g_carplay) carlink_poll(); else testnet_poll(d);
            if (nbt89_restart) { rc = 1; break; }   /* the controller starts us again */
        }
        printf("%u frames heard\n", g_frames);
        printf("usb queue: a frame was sent after at most %u ms (the program noticed after at most %u ms), full %u times, failed %u, reads failed %u\n", usbio_tx_longest, usbio_tx_seen, usbio_tx_full, usbio_tx_bad, usbio_rx_bad);
        ap_stop(d);
        g_ap = false;
    }
    if (scan) {   /* the beacons of others: the chip gives them only when it is told to */
        unsigned want = FIF_BCN_PRBRESP_PROMISC;
        d->ops->configure_filter(d->hw, FIF_BCN_PRBRESP_PROMISC, &want, 0);
    }
    for (i = 0; scan && i < n && !g_stop; ++i) {
        u64 end;
        int ch = argc > 2 ? atoi(argv[2 + i]) : all[i];
        unsigned f = g_frames;
        if (set_channel(d, ch)) continue;
        for (end = compat_ms() + 250; compat_ms() < end && !g_stop;) {
            if (hci_usb_poll(d, 50) < 0) { compat_log("err", "USB receive failed"); rc = 1; goto off; }
            compat_run_work();
        }
        printf("channel %3d: %u frames\n", ch, g_frames - f);
    }
    for (i = 0; i < g_nbss; ++i)
        printf("%4d dBm  %d MHz  %s  %3d x  %s\n", g_bss[i].signal, g_bss[i].freq, g_bss[i].rsn ? "WPA2" : "    ", g_bss[i].n,
               g_bss[i].ssid[0] ? g_bss[i].ssid : "(hidden)");
    if (scan) printf("%u networks, %u frames, %u damaged\n", g_nbss, g_frames, g_bad);
off:
    d->ops->stop(d->hw, false);
out:
    hci_usb_close();
    return rc;
}
