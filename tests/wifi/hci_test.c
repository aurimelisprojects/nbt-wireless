/* hci_usb.c without USB and without a chip: what goes to the adapter for each chip. The USB side is make-believe and writes down
 * every register access and every transfer; the chips are make-believe too, except for what hci_usb.c reads of them (the chip's
 * number, the size of its frame header, its queues, its USB table as in rtw88/rtw8822b.c and rtw8723d.c). What is checked: the
 * RTL8821A and RTL8812A get exactly what they got before the other chips came, written out below by hand; the RTL8822B and the
 * RTL8723D get what Linux's usb.c does for them. Nothing here says that a real adapter works. */
#include "hci_usb.c"

static char tr[8192];   /* what went to the adapter since clear() */
static u8 mem[65536];   /* the make-believe registers */
static int the_chip, sums, bad;
static void say(const char *f, ...) { va_list a; size_t n = strlen(tr); va_start(a, f); vsnprintf(tr + n, sizeof tr - n, f, a); va_end(a); }
static void clear(void) { tr[0] = 0; sums = 0; }
int usbio_open(struct usbio_info *i) { memset(i, 0, sizeof *i); i->high_speed = 1; i->in = 0x84; i->out[0] = 5; i->out[1] = 6; i->out[2] = 7; i->n_out = 3; i->chip = the_chip; return 0; }
void usbio_close(void) {}
int usbio_reg(int read, unsigned addr, void *buf, unsigned len)
{
    u32 v = 0;
    if (read) { memcpy(buf, mem + addr, len); say("r%u %04x; ", len, addr); return (int)len; }
    memcpy(&v, buf, len); memcpy(mem + addr, buf, len); say("w%u %04x=%x; ", len, addr, v);
    return (int)len;
}
int usbio_out(unsigned char ep, const void *buf, unsigned len) { say("out %u: %u, waits; ", ep, len); return (int)len; }
int usbio_out_queue(unsigned char ep, const void *buf, unsigned len) { say("out %u: %u, queued; ", ep, len); return 0; }
int usbio_out_room(void) { return USBIO_TXQ; }
int usbio_out_wait(int room, unsigned ms) { return USBIO_TXQ; }
int usbio_in(void *buf, unsigned len, unsigned ms) { return 0; }
unsigned usbio_tx_bad, usbio_rx_bad, usbio_tx_full, usbio_tx_longest, usbio_tx_seen;
/* the driver's side */
void rtw_tx_fill_tx_desc(struct rtw_dev *d, struct rtw_tx_pkt_info *p, struct sk_buff *s) {}
void rtw_rx_query_rx_desc(struct rtw_dev *d, void *r, struct rtw_rx_pkt_stat *p, struct ieee80211_rx_status *s) {}
void rtw_rx_stats(struct rtw_dev *d, struct ieee80211_vif *v, struct sk_buff *s) {}
void rtw_update_rx_freq_from_ie(struct rtw_dev *d, struct sk_buff *k, struct ieee80211_rx_status *s, struct rtw_rx_pkt_stat *p) {}
void rtw_fw_c2h_cmd_rx_irqsafe(struct rtw_dev *d, u32 o, struct sk_buff *s) {}
void ieee80211_rx_irqsafe(struct ieee80211_hw *h, struct sk_buff *s) {}
static void checksum(struct rtw_dev *d, struct rtw_tx_pkt_info *p, u8 *t) { ++sums; }
static const struct rtw_chip_ops chip_ops = { .fill_txdesc_checksum = checksum };
/* three ways out, as an adapter at high speed has: mgmt and the rest of "high" on the first, voice and video on the second, data on the third */
#define ROW { RTW_DMA_MAPPING_NORMAL, RTW_DMA_MAPPING_NORMAL, RTW_DMA_MAPPING_LOW, RTW_DMA_MAPPING_LOW, RTW_DMA_MAPPING_HIGH, RTW_DMA_MAPPING_HIGH }
static const struct rtw_rqpn rqpn[5] = { ROW, ROW, ROW, ROW, ROW };
/* rtw8822b.c: nothing for USB 2, one line for USB 3 on cut D. rtw8723d.c: lines for PCIe only */
static const struct rtw_intf_phy_para none22[] = { { 0xffff, 0, RTW_IP_SEL_PHY, RTW_INTF_PHY_CUT_ALL, 0xffff } };
static const struct rtw_intf_phy_para usb3_22[] = { { 0x0001, 0xa841, RTW_IP_SEL_PHY, RTW_INTF_PHY_CUT_D, 0xffff }, { 0xffff, 0, RTW_IP_SEL_PHY, RTW_INTF_PHY_CUT_ALL, 0xffff } };
static const struct rtw_intf_phy_para pcie[] = { { 0x0008, 0x4a22, RTW_IP_SEL_PHY, RTW_INTF_PHY_CUT_ALL, 0xffff }, { 0xffff, 0, RTW_IP_SEL_PHY, RTW_INTF_PHY_CUT_ALL, 0xffff } };
static const struct rtw_intf_phy_para_table t22 = { .usb2_para = none22, .usb3_para = usb3_22, .gen1_para = pcie }, t23 = { .gen1_para = pcie };
/* no chip of ours: only to walk a table that has a USB 2 part (both pages of it, and a line for the chip's own registers) */
static const struct rtw_intf_phy_para usb2_x[] = { { 0x0010, 0x12, RTW_IP_SEL_PHY, RTW_INTF_PHY_CUT_ALL, 0xffff }, { 0x0110, 0x34, RTW_IP_SEL_PHY, RTW_INTF_PHY_CUT_ALL, 0xffff },
    { 0x0222, 0x56, RTW_IP_SEL_MAC, RTW_INTF_PHY_CUT_ALL, 0xffff }, { 0x0020, 0x78, RTW_IP_SEL_PHY, RTW_INTF_PHY_CUT_A, 0xffff }, { 0xffff, 0, RTW_IP_SEL_PHY, RTW_INTF_PHY_CUT_ALL, 0xffff } };
static const struct rtw_intf_phy_para_table tx_ = { .usb2_para = usb2_x };
enum { C21, C12, C22, C23, CX, CHIPS };
static const struct rtw_chip_info info[CHIPS] = {
    [C21] = { .ops = &chip_ops, .id = RTW_CHIP_TYPE_8821A, .tx_pkt_desc_sz = 40, .rx_pkt_desc_sz = 24, .rqpn_table = rqpn },
    [C12] = { .ops = &chip_ops, .id = RTW_CHIP_TYPE_8812A, .tx_pkt_desc_sz = 40, .rx_pkt_desc_sz = 24, .rqpn_table = rqpn },
    [C22] = { .ops = &chip_ops, .id = RTW_CHIP_TYPE_8822B, .tx_pkt_desc_sz = 48, .rx_pkt_desc_sz = 24, .rqpn_table = rqpn, .intf_table = &t22 },
    [C23] = { .ops = &chip_ops, .id = RTW_CHIP_TYPE_8723D, .tx_pkt_desc_sz = 40, .rx_pkt_desc_sz = 24, .rqpn_table = rqpn, .intf_table = &t23 },
    [CX] = { .ops = &chip_ops, .id = RTW_CHIP_TYPE_8822C, .tx_pkt_desc_sz = 48, .rx_pkt_desc_sz = 24, .rqpn_table = rqpn, .intf_table = &tx_ } };
static const struct rtw_chip_info *const list[CHIPS] = { &info[C21], &info[C12], &info[C22], &info[C23], &info[CX] };
static const char *const name[CHIPS] = { "RTL8821A", "RTL8812A", "RTL8822B", "RTL8723D", "a chip with a USB 2 table" };

#define OK(x, ...) do { int r_ = (x); printf("%s ", r_ ? "  ok  " : "BAD   "); printf(__VA_ARGS__); printf("\n"); bad |= !r_; } while (0)
static void same(const char *want, const char *what, int c)
{ OK(!strcmp(tr, want), "%s, %s", name[c], what); if (strcmp(tr, want)) printf("       wanted: %s\n       went:   %s\n", want, tr); }
static struct sk_buff *frame(u16 fc, u8 to, u8 prio)
{ struct sk_buff *s = dev_alloc_skb(200); struct ieee80211_hdr *h = skb_put_zero(s, 100); h->frame_control = cpu_to_le16(fc); h->addr1[0] = to; s->priority = prio; return s; }

/* ---- the registers and the transfers of the RTL8821A, as hci_usb.c made them when it knew no other chip */
#define REGS_OLD "r1 0004; r2 00fe; r4 1000; r1 10ff; r1 0100; r4 1100; r1 fe58; r1 04e0; " \
                 "w1 0003=ab; w2 1008=1234; w4 04e0=55667788; w1 0100=1; w4 0fff=a1b2c3d4; w2 00ff=beef; w1 fe40=7; "
#define AGG_ON_OLD "w2 0280=2005; r1 010c; w1 010c=f4; "
#define AGG_OFF_OLD "w2 0280=100; r1 010c; w1 010c=f4; "
#define CFG_OLD "w1 0290=1e; r2 020c; w2 020c=3a11; "
/* ---- and with usb.c's rtw_usb_reg_sec() for the RTL8822B: after 0x00-0xff and 0x1000-0x10ff the first byte goes to 0x4e0 */
#define REGS_22 "r1 0004; w1 04e0=4; r2 00fe; w1 04e0=fe; r4 1000; w1 04e0=0; r1 10ff; w1 04e0=ff; r1 0100; r4 1100; r1 fe58; r1 04e0; " \
                "w1 0003=ab; w1 04e0=ab; w2 1008=1234; w1 04e0=34; w4 04e0=55667788; w1 0100=1; w4 0fff=a1b2c3d4; w2 00ff=beef; w1 04e0=ef; w1 fe40=7; "
/* usb.c's rtw_usb_dynamic_rx_agg_v1() */
#define AGG_ON_22 "r1 010c; w1 010c=f4; r1 0283; w1 0283=7f; w2 0280=2005; "
#define AGG_OFF_22 "r1 010c; w1 010c=f4; r1 0283; w1 0283=7f; w2 0280=100; "

static void registers(struct rtw_dev *d)
{
    int i;
    for (i = 0; i < 65536; ++i) mem[i] = (u8)i;   /* each register reads as its own address */
    clear();
    rtw_read8(d, 0x04); rtw_read16(d, 0xfe); rtw_read32(d, 0x1000); rtw_read8(d, 0x10ff); rtw_read8(d, 0x100); rtw_read32(d, 0x1100); rtw_read8(d, 0xfe58); rtw_read8(d, 0x4e0);
    rtw_write8(d, 0x03, 0xab); rtw_write16(d, 0x1008, 0x1234); rtw_write32(d, 0x4e0, 0x55667788); rtw_write8(d, 0x100, 1); rtw_write32(d, 0xfff, 0xa1b2c3d4);
    rtw_write16(d, 0xff, 0xbeef); rtw_write8(d, 0xfe40, 7);
}
static void aggregation(struct rtw_dev *d, bool on) { mem[0x10c] = 0xf0; mem[0x283] = 0xff; mem[0x280] = mem[0x281] = 0; clear(); d->hci.ops->dynamic_rx_agg(d, on); }

int main(void)
{
    static struct rtw_dev *devs[CHIPS]; int c;
    for (c = 0; c < CHIPS; ++c) {
        struct rtw_dev *d; struct rtw_tx_pkt_info p; struct sk_buff *s; u8 page[100] = { 0 }, cmd[32] = { 0 }; char want[400]; unsigned hd = info[c].tx_pkt_desc_sz;
        bool old = c == C21 || c == C12, b22 = c == C22;
        the_chip = c; d = devs[c] = hci_usb_open(list);
        OK(d && d->chip == &info[c] && d->hci.bulkout_num == 3 && d->hci.type == RTW_HCI_TYPE_USB, "%s: the chip that the USB ID named is the one driven", name[c]);
        if (!d) return 1;
        if (c == CX) {   /* cut B: the line for cut A is left out; the page is told before each line of the USB 2 part */
            d->hal.cut_version = 1; clear(); hci_usb_phy_cfg(d);
            same("w1 fe41=9b; w1 fe40=f4; w1 fe42=81; w1 fe41=12; w1 fe40=10; w1 fe42=81; w1 fe41=bb; w1 fe40=f4; w1 fe42=81; w1 fe41=34; w1 fe40=10; w1 fe42=81; w1 0222=56; ",
                 "walked as usb.c's rtw_usb_phy_cfg() does", c);
            continue;
        }
        registers(d);
        same(b22 ? REGS_22 : REGS_OLD, b22 ? "registers: one more write after each access to the always-powered part" : "registers: one transfer for each access, nothing more", c);
        aggregation(d, true); same(old ? AGG_ON_OLD : b22 ? AGG_ON_22 : "", c == C23 ? "frames in one read: not set up at all" : "frames in one read: switched on", c);
        aggregation(d, false); same(old ? AGG_OFF_OLD : b22 ? AGG_OFF_22 : "", c == C23 ? "... nor switched off" : "... and off", c);
        mem[0x20c] = 0x11; mem[0x20d] = 0x38; clear(); d->hci.ops->interface_cfg(d);
        same(CFG_OLD, "the USB settings at start: the same for every chip", c);
        /* between the chip's settings and the start: nothing for the two old chips, whatever cut and whatever the chip asks */
        d->hal.cut_version = 3; d->efuse.usb_mode_switch = 1; clear(); OK(!hci_usb_phy_cfg(d), "%s: the step before the start says 0", name[c]);
        same(b22 ? "w1 ff0d=41; w1 ff0e=a8; w1 ff0c=81; " : "", b22 ? "cut D, asks for USB 3: its three USB writes and no switch to USB 3" : "before the start: nothing is sent", c);
        d->hal.cut_version = 2; clear(); hci_usb_phy_cfg(d); same("", "cut C, before the start: nothing is sent", c);
        /* frames: to the same ways out for every chip, each with one checksum, the chip's header in front */
        clear(); memset(&p, 0, sizeof p); s = frame(0x0080, 0xff, 0); d->hci.ops->tx_write(d, &p, s);        /* beacon-like management frame */
        memset(&p, 0, sizeof p); s = frame(0x0208, 0x02, 0); d->hci.ops->tx_write(d, &p, s);                 /* data to one station, best effort */
        memset(&p, 0, sizeof p); s = frame(0x0208, 0x02, 6); d->hci.ops->tx_write(d, &p, s);                 /* voice */
        memset(&p, 0, sizeof p); s = frame(0x0208, 0x01, 0); d->hci.ops->tx_write(d, &p, s);                 /* data to everybody */
        d->hci.ops->write_data_rsvd_page(d, page, 100); d->hci.ops->write_data_h2c(d, cmd, 32);
        snprintf(want, sizeof want, "out 5: %u, queued; out 7: %u, queued; out 6: %u, queued; out 5: %u, queued; out 5: %u, waits; out 5: %u, waits; ", hd + 100, hd + 100, hd + 100, hd + 100, hd + 100, hd + 32);
        same(want, "frames, a beacon page and a command to the firmware: one transfer each, no register touched", c);
        OK(sums == 6, "%s: each of the 6 got the chip's checksum (%d)", name[c], sums);
    }
    printf(bad ? "ERRORS\n" : "ALL GOOD\n"); return bad;
}
