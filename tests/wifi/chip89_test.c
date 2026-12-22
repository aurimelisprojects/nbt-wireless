/* nbtwifi89 as a whole on this computer: the real rtw89 driver with its real firmware file, the real access point, the real main(). Only
 * the USB, the chip and a phone are make-believe. The chip is a memory of registers; when the driver asks one register again and again,
 * it gets other answers until it is content. So this says that nothing crashes, reads past its memory or waits for ever, that the frames
 * go where Linux's usb.c would send them, and that a phone gets in. It does not say that a real adapter works. */
#include <unistd.h>
#include "main.h"
#include "reg.h"
#include "txrx.h"
#include "fw.h"
#include "usb.h"
#include "rtw8851b.h"
#include "usbio.h"
#include "crypto.h"
#include "testnet.h"

int wifi_main(int, char **);
static int bad;
#define OK(x, ...) do { bool r_ = (x); printf("%s ", r_ ? "  ok  " : "BAD   "); printf(__VA_ARGS__); printf("\n"); bad += !r_; } while (0)

/* ---- the chip */
static u8 mem[1 << 24], efuse[4096];
static unsigned asked[64], fresh, high, same, commands, firmware, cmd512, zero_after, need_zero, beacons, broken;
static u32 last_addr = ~0u;
static u8 phy_e[4096];
static unsigned phy_n = 4;
static void block(unsigned at, const u8 *b)   /* 8 bytes of the settings, packed as the chip keeps them */
{ phy_e[phy_n] = (u8)(0x30 | at >> 7); phy_e[phy_n + 1] = (u8)((at >> 3 & 15) << 4); memcpy(phy_e + phy_n + 2, b, 8); phy_n += 10; }
static void settings(void)
{
    static const u8 mac[6] = { 0x60, 1, 2, 3, 4, 5 };
    struct rtw8851b_efuse *e = (void *)efuse;
    unsigned i, k;
    memset(efuse, 0xff, sizeof(efuse)); memset(phy_e, 0xff, sizeof(phy_e));
    memcpy(e->u.mac_addr, mac, 6); e->xtal_k = 0x40; e->rfe_type = 1; e->country_code[0] = 'D'; e->country_code[1] = 'E'; e->channel_plan = 0x7f;
    for (i = 0; i < 2048; i += 8) { for (k = 0; k < 8 && efuse[i + k] == 0xff; ++k) ; if (k < 8) block(i, efuse + i); }
    mem[R_AX_SYS_CFG1 + 1] = 1 << 4;   /* cut B */
    memset(mem + R_AX_SYS_WL_EFUSE_CTRL, 0xff, 2);
}
int usbio_open(struct usbio_info *i)
{ static const u8 out[7] = { 5, 6, 7, 9, 10, 11, 12 }; memset(i, 0, sizeof(*i)); i->high_speed = 1; i->in = 0x84; memcpy(i->out, out, 7); i->n_out = 7; i->vendor = 0x3625; i->device = 0x010b; i->chip = USBIO_8851B; return 0; }
void usbio_close(void) {}
int cdmode_switch(void) { return 1; }   /* cdmode_test.c */
int usbio_reg(int read, unsigned addr, void *buf, unsigned len)
{
    static const u32 other[] = { 0xffffffff, 0, 4, 0x55, 0x8000, 0xaaaaaaaa, 0x55555555, 1 };
    u32 v;
    if (addr + len > sizeof(mem) || len > 4) { ++broken; return -1; }
    if (addr > 0xffff) ++high;
    { static u64 t0; if (!t0) t0 = compat_ms(); ++asked[min_t(u64, (compat_ms() - t0) / 250, 63)]; }
    if (!read) {
        memcpy(mem + addr, buf, len); last_addr = ~0u; ++fresh;
        if (addr == R_AX_EFUSE_CTRL) { memcpy(&v, mem + addr, 4); v = (v & B_AX_EF_ADDR_MASK) | B_AX_EF_RDY | phy_e[(v & B_AX_EF_ADDR_MASK) >> 16]; memcpy(mem + addr, &v, 4); }
        if (addr == R_AX_PUB_PAGE_CTRL2) memcpy(mem + R_AX_PUB_PAGE_INFO2, buf, len);   /* its send buffer: all of it is free */
        if (addr == R_AX_H2CREG_CTRL && mem[addr]) {   /* the firmware's letter box: it is asked what the chip can do, or to pause */
            u32 q; memcpy(&q, mem + R_AX_H2CREG_DATA0, 4); q &= 0x7f;
            v = (q == RTW89_FWCMD_H2CREG_FUNC_GET_FEATURE ? RTW89_FWCMD_C2HREG_FUNC_PHY_CAP : RTW89_FWCMD_C2HREG_FUNC_TX_PAUSE_RPT) | 4 << 8 | 1 << 16;
            memcpy(mem + R_AX_C2HREG_DATA0, &v, 4); v = 1 | RTW89_C2HREG_PHYCAP_W1_PROT_11AX << 8; memcpy(mem + R_AX_C2HREG_DATA1, &v, 4);
            v = 1 << 8 | 1 << 16; memcpy(mem + R_AX_C2HREG_DATA3, &v, 4);
            mem[R_AX_H2CREG_CTRL] = 0; mem[R_AX_C2HREG_CTRL] = 1;
        }
        return (int)len;
    }
    same = addr == last_addr ? same + 1 : 0; last_addr = addr; if (same < 3) ++fresh;
    memcpy(buf, same > 2 ? (const u8 *)&other[(same - 3) % ARRAY_SIZE(other)] : mem + addr, len);
    return (int)len;
}

/* ---- the phone */
static struct { u8 f[2600]; unsigned n; } line[64];
static unsigned put, get;
static u8 ap_mac[6] = { 0x60, 1, 2, 3, 4, 5 }, me[6] = { 2, 1, 1, 1, 1, 1 }, tk[48], snonce[32], pmk[32];
static u16 seq; static u64 pn;
static bool old;   /* 2.4 GHz: without 802.11n, so nothing is aggregated */
static struct { int auth, assoc, m1, m3, ba_ask, ba_yes, arp, agg, sec, deauth; unsigned ep_auth, ep_data; } seen;
/* one packet as the chip gives it: descriptor (short, or long with a type), frame, 4 bytes FCS */
static void air(const u8 *f, unsigned n, bool dec, bool lng)
{
    static u8 count;
    u32 *d = (void *)line[put % 64].f; unsigned k = lng ? 32 : 16;
    memset(d, 0, 32);
    d[0] = (n + 4) | RTW89_CORE_RX_TYPE_WIFI << 24 | (lng ? AX_RXD_LONG_RXD : 0);
    d[1] = 4u << 16 | (u32)(++count & 7) << 4;   /* OFDM, 6 Mbit/s; every frame its own transmission */
    d[3] = dec ? AX_RXD_HW_DEC : 0;
    if (lng) d[4] = 2;
    memcpy(line[put % 64].f + k, f, n); memset(line[put % 64].f + k + n, 0, 4);
    line[put % 64].n = k + n + 4; ++put;
    if (lng) {   /* the chip's report about the signal comes behind it: until then the driver keeps the frame */
        u32 *r = (void *)line[put % 64].f;
        memset(r, 0, 32 + 8);
        r[0] = 8 | (u32)RTW89_CORE_RX_TYPE_PPDU_STAT << 24 | AX_RXD_LONG_RXD; r[1] = d[1];
        r[8] = 1 | RTW89_PHY_STS_HDR_W0_VALID | 1 << 8 | 120u << 24;
        line[put % 64].n = 40; ++put;
    }
}
static unsigned hdr(u8 *f, u16 fc, int tid)
{ f[0] = (u8)fc; f[1] = (u8)(fc >> 8); f[2] = f[3] = 0; memcpy(f + 4, ap_mac, 6); memcpy(f + 10, me, 6); memcpy(f + 16, ap_mac, 6);
  f[22] = (u8)(seq << 4); f[23] = (u8)(seq >> 4); ++seq; if (tid < 0) return 24; f[24] = (u8)tid; f[25] = 0; return 26; }
static void ask(void) { u8 f[60] = { 0x40 }; memset(f + 4, 255, 6); memcpy(f + 10, me, 6); memset(f + 16, 255, 6); air(f, 26, false, false); }
static void auth(void) { u8 f[40] = { 0 }; unsigned n = hdr(f, 0xb0, -1); f[n + 2] = 1; air(f, n + 6, false, false); }
static void assoc(void)
{ u8 f[200] = { 0 }; unsigned n = hdr(f, 0, -1) + 4; static const u8 r[] = { 1, 8, 12, 18, 24, 36, 48, 72, 96, 108 }, w[] = { 221, 7, 0, 0x50, 0xf2, 2, 0, 1, 0 };
  memcpy(f + n, r, 10); n += 10; f[n] = 45; f[n + 1] = 26; f[n + 2] = 0x2c; f[n + 4] = 0x17; f[n + 5] = 0xff; n += 28; memcpy(f + n, w, 9); air(f, n + 9, false, false); }
static void answer(const u8 *key, bool m2)
{
    u8 f[200] = { 0 }, mac[20], x[76], *e; unsigned n = hdr(f, 0x0108, -1); bool lt;
    memcpy(f + n, "\xaa\xaa\x03\0\0\0\x88\x8e", 8); e = f + n + 8;
    if (m2) {
        random_bytes(snonce, 32); lt = memcmp(ap_mac, me, 6) < 0; memcpy(x, lt ? ap_mac : me, 6); memcpy(x + 6, lt ? me : ap_mac, 6);
        lt = memcmp(key + 17, snonce, 32) < 0; memcpy(x + 12, lt ? key + 17 : snonce, 32); memcpy(x + 44, lt ? snonce : key + 17, 32);
        prf(pmk, 32, "Pairwise key expansion", x, 76, tk, 48);
    }
    e[0] = 1; e[1] = 3; e[3] = 95; e[4] = 2; e[5] = m2 ? 1 : 3; e[6] = 0x0a; memcpy(e + 9, key + 9, 8); if (m2) memcpy(e + 17, snonce, 32);
    hmac_sha1(tk, 16, e, 99, mac); memcpy(e + 81, mac, 16); air(f, n + 8 + 99, false, true);
}
static void action(const u8 *b) { u8 f[60]; unsigned n = hdr(f, 0xd0, -1); memcpy(f + n, b, 9); air(f, n + 9, false, false); }
static void who_has(void)   /* ARP: who is 192.168.77.1? encrypted, as the chip hands it over after it decrypted it */
{
    static const u8 arp[] = { 0xaa, 0xaa, 3, 0, 0, 0, 8, 6, 0, 1, 8, 0, 6, 4, 0, 1, 2, 1, 1, 1, 1, 1, 192, 168, 77, 2, 0, 0, 0, 0, 0, 0, 192, 168, 77, 1 };
    u8 f[200]; unsigned k = hdr(f, 0x4188, 0); u8 c[8] = { 0 };
    ++pn; c[0] = (u8)pn; c[3] = 0x20; memset(f + 16, 255, 6);
    memcpy(f + k, c, 8); memcpy(f + k + 8, arp, sizeof(arp)); memset(f + k + 8 + sizeof(arp), 0, 8); air(f, k + 16 + sizeof(arp), true, true);
}
static void hears(unsigned ep, const u8 *b, unsigned n)
{
    const struct rtw89_txwd_body *w = (const void *)b; const u8 *f, *e; unsigned k, h;
    k = sizeof(*w) + (le32_get_bits(w->dword0, RTW89_TXWD_BODY0_WD_INFO_EN) ? sizeof(struct rtw89_txwd_info) : 0);
    if (n < k + 24 || !le32_get_bits(w->dword0, RTW89_TXWD_BODY0_STF_MODE)) { ++broken; return; }
    if (le32_get_bits(w->dword2, RTW89_TXWD_BODY2_TXPKT_SIZE) != n - k) ++broken;
    f = b + k; n -= k;
    if (memcmp(f + 4, me, 6)) return;
    switch (f[0] & 0xfc) {
    case 0xb0: seen.ep_auth = ep; if (!f[28] && !f[29]) { ++seen.auth; assoc(); } return;
    case 0x10: if (!f[26] && !f[27]) ++seen.assoc; return;
    case 0xc0: ++seen.deauth; return;
    case 0xd0:
        if (f[24] == 3 && f[25] == 0) { u8 a[9] = { 3, 1, f[26], 0, 0, f[27], f[28] }; ++seen.ba_ask; action(a); action((const u8 *)"\x03\x00\x09\x03\x10\0\0\0\0"); }
        if (f[24] == 3 && f[25] == 1 && !f[27] && !f[28]) { ++seen.ba_yes; who_has(); }
        return;
    }
    if ((f[0] & 0x0c) != 8) return;
    seen.ep_data = ep; h = (f[0] & 0x80) ? 26 : 24;
    if (f[1] & 0x40) {   /* the chip encrypts it: here it is still readable */
        seen.sec += !!le32_get_bits(((const struct rtw89_txwd_info *)(w + 1))->dword2, RTW89_TXWD_INFO2_SEC_CAM_IDX) || le32_get_bits(((const struct rtw89_txwd_info *)(w + 1))->dword2, RTW89_TXWD_INFO2_SEC_TYPE);
        h += 8; if (f[h + 6] == 8 && f[h + 7] == 6 && f[h + 15] == 2) { ++seen.arp; seen.agg += !!le32_get_bits(w->dword3, RTW89_TXWD_BODY3_AGG_EN); }
        return;
    }
    e = f + h + 8; if (f[h + 6] != 0x88 || f[h + 7] != 0x8e) return;
    if (e[5] & 1) { ++seen.m3; answer(e, false); if (old) who_has(); } else { ++seen.m1; answer(e, true); }
}

/* ---- the USB */
unsigned usbio_tx_bad, usbio_rx_bad, usbio_tx_full, usbio_tx_longest, usbio_tx_seen;
int usbio_out(unsigned char ep, const void *buf, unsigned len)
{
    unsigned i;
    ++commands; if (ep != 7) ++broken; if (!(len % 512)) ++cmd512; if (len > 1500) firmware += len;
    if (len < 1500) for (i = 0; i + 11 < len; ++i) if (!memcmp((const u8 *)buf + i, "\0\x09MADE-UP-9", 11)) { ++beacons; break; }
    return (int)len;
}
int usbio_out_queue(unsigned char ep, const void *buf, unsigned len)
{ if (!len) { ++zero_after; return 0; } if (!(len % 512)) ++need_zero; hears(ep, buf, len); return 0; }
int usbio_out_room(void) { return USBIO_TXQ; }
int usbio_out_wait(int room, unsigned ms) { return USBIO_TXQ; }
int usbio_in(void *buf, unsigned len, unsigned ms)
{
    static int step; static u64 at; u64 now = compat_ms(); unsigned n;
    if (get != put) { n = line[get % 64].n; memcpy(buf, line[get % 64].f, n); ++get; return (int)n; }
    if (beacons && !step) { step = 1; at = now; memcpy(buf, "\x10\0\0\0broken", 10); ask(); auth(); return 10; }   /* first a damaged transfer */
    if (step == 1 && now - at > 900) { u8 f[40] = { 0 }; n = hdr(f, 0xa0, -1); f[n] = 8; step = 2; air(f, n + 2, false, false); return 0; }
    usleep((ms < 2 ? ms : 2) * 1000);
    return 0;
}

/* ---- what carlink.c would do */
void carlink_join(struct rtw89_dev *d, const u8 *m, int a) {} void carlink_leave(struct rtw89_dev *d, const u8 *m, int a, const char *w) {}
void carlink_frame(struct rtw89_dev *d, const u8 *f, unsigned n) {} int carlink_start(struct rtw89_dev *d, const char *s, const char *p, int c, const char *b) { return -1; } void carlink_poll(void) {}

int main(int argc, char **argv)
{
    char *ap[] = { "nbtwifi89", "ap", "MADE-UP-9", argc > 2 ? argv[2] : "36", argc > 3 ? argv[3] : "2", NULL }; int r;
    setenv("NBTWIFI_FW", argc > 1 ? argv[1] : "../deps", 1); setenv("NBTWIFI_PASS", "made-up-password", 1); setenv("NBTWIFI_QUIET", "1", 1);
    pbkdf2_sha1("made-up-password", (const u8 *)"MADE-UP-9", 9, 4096, pmk, 32);
    settings(); old = atoi(ap[3]) <= 14;
    r = wifi_main(5, ap);
    OK(!r, "the program ran to its end (%d)", r);
    OK(firmware > 200000, "the firmware went to the chip: %u bytes", firmware);
    OK(commands > 100 && !cmd512, "%u commands, none fills its last USB packet (%u)", commands, cmd512);
    OK(high > 1000, "registers above 0xffff are asked by their whole address (%u times)", high);
    OK(beacons, "the beacon with our name went to the firmware (%u times)", beacons);
    OK(seen.auth == 1 && seen.ep_auth == 5, "authentication: answered, on the way for management frames (endpoint %u)", seen.ep_auth);
    OK(seen.assoc == 1, "association: answered with yes");
    OK(seen.m1 == 1 && seen.m3 == 1, "WPA2: the handshake went through (%d, %d)", seen.m1, seen.m3);
    OK(seen.ba_ask == !old && seen.ba_yes == !old, old ? "no A-MPDU on 2.4 GHz" : "A-MPDU: asked for, and agreed to the phone's");
    OK(seen.arp == 1 && seen.sec == 1 && seen.ep_data == 9, "data: ARP answered, with the key for the chip to encrypt it, on the way for data (endpoint %u)", seen.ep_data);
    OK(seen.agg == !old, old ? "... and the chip may not aggregate it" : "... and the chip may aggregate it");
    OK(zero_after == need_zero, "an empty packet behind each full one (%u of %u)", zero_after, need_zero);
    OK(!broken, "nothing impossible was sent or asked (%u)", broken);
    if (getenv("ASKED")) { unsigned i; for (i = 0; i < 64; ++i) printf("%u ", asked[i]); printf("\nwithout the repeated ones: %u\n", fresh); }
    printf(bad ? "ERRORS\n" : "ALL GOOD\n"); return !!bad;
}
