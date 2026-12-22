// SPDX-License-Identifier: BSD-3-Clause
/* The bus layer of the rtw89 driver over ../src/usbio.h. After drivers/net/wireless/realtek/rtw89/usb.c (Linux 6.18),
 * Copyright(c) 2025 Realtek Corporation, reduced to one thread: nothing reads the USB behind the program's back. */
#include "core.h"
#include "debug.h"
#include "mac.h"
#include "reg.h"
#include "txrx.h"
#include "usb.h"
#include "usbio.h"
#include "hci89_usb.h"

static struct usbio_info g_info;
static struct rtw89_dev *g_d;
static unsigned g_errors, g_io_errors, g_damaged, g_dropped;
static struct sk_buff_head g_late;   /* what came while somebody waited for the firmware's answer: its turn comes in hci_usb_poll() */
#define LATE_MAX 256

static bool gone(struct rtw89_dev *d) { return test_bit(RTW89_FLAG_UNPLUGGED, d->flags); }
static void vendorreq(struct rtw89_dev *d, u32 addr, void *data, unsigned len, int read)
{
    int attempt, r;
    for (attempt = 0; attempt < 10 && !gone(d); ++attempt) {
        r = usbio_reg(read, addr & 0xffffff, data, len);   /* bits 0-15: wValue, 16-23: wIndex */
        if (r == (int)len) { g_io_errors = 0; return; }
        if (g_errors++ < 10) compat_log("err", "%s %06x: %d (attempt %d)", read ? "read" : "write", addr, r, attempt);
        if (++g_io_errors > 4) { compat_log("err", "the adapter does not answer any more"); set_bit(RTW89_FLAG_UNPLUGGED, d->flags); }
    }
}
static void w32(struct rtw89_dev *d, u32 a, u32 v) { vendorreq(d, a, &v, 4, 0); }
static void w16(struct rtw89_dev *d, u32 a, u16 v) { vendorreq(d, a, &v, 2, 0); }
static void w8(struct rtw89_dev *d, u32 a, u8 v) { vendorreq(d, a, &v, 1, 0); }
/* the part of the chip that may sleep: whole words, and again when it says so */
static u32 read_cmac(struct rtw89_dev *d, u32 addr)
{
    u32 v; int n;
    for (n = 0;; ++n) {
        v = 0; vendorreq(d, addr & ~3u, &v, 4, 1);
        if (v != RTW89_R32_DEAD) break;
        if (n >= MAC_REG_POOL_COUNT) { compat_log("warn", "read %06x: %08x", addr, v); break; }
        w32(d, R_AX_CK_EN, B_AX_CMAC_ALLCKEN);
    }
    return v >> (addr & 3) * 8;
}
static u32 rd(struct rtw89_dev *d, u32 a, unsigned len) { u32 v = 0; if (ACCESS_CMAC(a)) return read_cmac(d, a); vendorreq(d, a, &v, len, 1); return v; }
static u8 r8(struct rtw89_dev *d, u32 a) { return (u8)rd(d, a, 1); }
static u16 r16(struct rtw89_dev *d, u32 a) { return (u16)rd(d, a, 2); }
static u32 r32(struct rtw89_dev *d, u32 a) { return rd(d, a, 4); }

/* ---- to the adapter */
static unsigned char ep_of(u8 ch)
{
    switch (ch) {
    case RTW89_DMA_ACH0: return g_info.out[3];
    case RTW89_DMA_ACH1: return g_info.out[4];
    case RTW89_DMA_ACH2: return g_info.out[5];
    case RTW89_DMA_ACH3: return g_info.out[6];
    case RTW89_DMA_B0HI: return g_info.out[1];
    case RTW89_DMA_H2C: return g_info.out[2];
    default: return g_info.out[0];
    }
}
/* a command or a piece of the firmware: it is in the adapter when this returns. A transfer that fills its last packet would need an empty
 * one behind it, so usb.c makes it 4 bytes longer. */
static int write_fwcmd(struct rtw89_dev *d, struct rtw89_core_tx_request *q)
{
    static u8 b[16384] __aligned(16);
    struct rtw89_tx_desc_info *i = &q->desc_info;
    unsigned desc = d->chip->h2c_desc_size, len = q->skb->len;
    int r;
    if (desc + len + RTW89_USB_MOD512_PADDING > sizeof(b)) return -EINVAL;
    memset(b, 0, desc);
    memcpy(b + desc, q->skb->data, len);
    if (!((i->pkt_size + desc) % 512)) { memset(b + desc + len, 0, RTW89_USB_MOD512_PADDING); len += RTW89_USB_MOD512_PADDING; i->pkt_size += RTW89_USB_MOD512_PADDING; }
    rtw89_chip_fill_txdesc_fwcmd(d, i, b);
    r = usbio_out(ep_of(RTW89_DMA_H2C), b, desc + len);
    if (r != (int)(desc + len)) { if (g_errors++ < 10) compat_log("err", "command not sent: %d", r); return -EIO; }
    dev_kfree_skb_any(q->skb);
    return 0;
}
static int queue(unsigned char ep, const void *b, unsigned n)
{
    int r = usbio_out_queue(ep, b, n);
    if (r == 1 && usbio_out_wait(1, 1000)) r = usbio_out_queue(ep, b, n);
    return r;
}
static int tx_write(struct rtw89_dev *d, struct rtw89_core_tx_request *q)
{
    struct rtw89_tx_desc_info *i = &q->desc_info;
    struct sk_buff *skb = q->skb;
    struct rtw89_txwd_body *w;
    unsigned n = d->chip->txwd_body_size + (i->en_wd_info ? d->chip->txwd_info_size : 0);
    int r;
    if (gone(d)) return -ENODEV;
    if ((i->ch_dma == RTW89_TXCH_CH12) != (q->tx_type == RTW89_CORE_TX_TYPE_FWCMD)) { compat_log("err", "channel %d for a frame of type %d", i->ch_dma, q->tx_type); return -EINVAL; }
    if (i->ch_dma == RTW89_TXCH_CH12) return write_fwcmd(d, q);
    if (skb_headroom(skb) < n) { if (g_errors++ < 10) compat_log("err", "no room for the descriptor"); return -ENOMEM; }
    w = skb_push(skb, n);
    memset(w, 0, n);
    rtw89_chip_fill_txdesc(d, i, w);
    le32p_replace_bits(&w->dword0, 1, RTW89_TXWD_BODY0_STF_MODE);
    r = queue(ep_of(i->ch_dma), skb->data, skb->len);
    if (!r && !(skb->len % (g_info.high_speed ? 512 : 64))) queue(ep_of(i->ch_dma), skb->data, 0);   /* Linux: URB_ZERO_PACKET */
    if (r) { if (g_errors++ < 10) compat_log("err", "frame not queued"); return -EIO; }
    dev_kfree_skb_any(skb);   /* on an error the caller frees it */
    return 0;
}
static void kick(struct rtw89_dev *d, u8 ch) { }   /* tx_write() has sent it */
static u32 room(struct rtw89_dev *d, u8 ch) { return ch == RTW89_TXCH_CH12 ? 1 : 42; }
static void flush(struct rtw89_dev *d, u32 q, bool drop) { usbio_out_wait(USBIO_TXQ, 300); }   /* e.g. before a key goes */
int hci_usb_room(void) { return usbio_out_room(); }

/* ---- from the adapter: one packet in a transfer */
static bool look(const u8 *b, unsigned n, struct rtw89_rx_desc_info *i)
{
    memset(i, 0, sizeof(*i));
    if (n < sizeof(struct rtw89_rxdesc_short)) return false;
    rtw89_chip_query_rxdesc(g_d, i, (u8 *)b, 0);
    return (u64)i->offset + i->rxd_len + i->pkt_size <= n;
}
static void take(const u8 *b, struct rtw89_rx_desc_info *i)
{
    struct sk_buff *skb = dev_alloc_skb(i->pkt_size);
    if (!skb) return;
    skb_put_data(skb, b + i->offset + i->rxd_len, i->pkt_size);
    rtw89_core_rx(g_d, i, skb);
}
/* 1: something came, 0: nothing within ms, negative: the adapter is gone. answers: only the firmware's messages are taken now */
static int receive(unsigned ms, bool answers)
{
    static u8 b[32768 + 64] __aligned(16);   /* 64: zeros behind a short descriptor. take() copies before anybody can come here again */
    struct rtw89_rx_desc_info i;
    struct sk_buff *skb;
    int n = usbio_in(b, 32768, ms);
    if (n < 0) { set_bit(RTW89_FLAG_UNPLUGGED, g_d->flags); return n; }
    if (!n) return 0;
    memset(b + n, 0, 64);
    if (!look(b, (unsigned)n, &i)) { ++g_damaged; return 1; }
    if (!answers || i.pkt_type == RTW89_CORE_RX_TYPE_C2H) { take(b, &i); return 1; }
    if (skb_queue_len(&g_late) >= LATE_MAX || !(skb = dev_alloc_skb((unsigned)n + 64))) { ++g_dropped; return 1; }
    skb_put_data(skb, b, (unsigned)n + 64);
    skb_queue_tail(&g_late, skb);
    return 1;
}
int hci_usb_poll(struct rtw89_dev *d, unsigned timeout_ms)
{
    struct rtw89_rx_desc_info i;
    struct sk_buff *skb;
    int n = 0, r;
    while ((skb = skb_dequeue(&g_late))) {
        if (look(skb->data, skb->len - 64, &i)) take(skb->data, &i);
        compat_free_skb(skb);
        ++n;
    }
    if (gone(d)) return -ENODEV;
    r = receive(n ? 0 : timeout_ms, false);
    return r < 0 ? r : n + r;
}
unsigned long compat_wait(struct completion *c, unsigned long ms)
{
    u64 end = compat_ms() + ms, now;
    if (!ms) { if (!c->done) compat_run_work(); return c->done; }   /* the firmware file: read by a work that is queued */
    while (!c->done && !gone(g_d) && (now = compat_ms()) < end)
        if (receive(end - now < 10 ? (unsigned)(end - now) : 10, true) < 0) break;
    now = compat_ms();
    return !c->done ? 0 : now < end ? (unsigned long)(end - now) : 1;
}

/* ---- usb.c's register sequences */
static int mac_pre_init(struct rtw89_dev *d)
{
    u32 v;
    rtw89_write32_set(d, R_AX_USB_HOST_REQUEST_2, B_AX_R_USBIO_MODE);
    rtw89_write32_clr(d, R_AX_USB_WLAN0_1, B_AX_USBRX_RST | B_AX_USBTX_RST);
    v = rtw89_read32(d, R_AX_HCI_FUNC_EN) & ~(B_AX_HCI_RXDMA_EN | B_AX_HCI_TXDMA_EN);
    rtw89_write32(d, R_AX_HCI_FUNC_EN, v);
    rtw89_write32(d, R_AX_HCI_FUNC_EN, v | B_AX_HCI_RXDMA_EN | B_AX_HCI_TXDMA_EN);
    return 0;
}
static int mac_post_init(struct rtw89_dev *d)
{
    u32 ep;
    rtw89_write32_clr(d, R_AX_USB3_MAC_NPI_CONFIG_INTF_0, B_AX_SSPHY_LFPS_FILTER);
    rtw89_write8(d, R_AX_RXDMA_SETTING, g_info.high_speed ? USB2_BULKSIZE : USB11_BULKSIZE);   /* the NBT's port is never USB 3 */
    for (ep = 5; ep <= 12; ++ep) {
        if (ep == 8) continue;
        rtw89_write8_mask(d, R_AX_USB_ENDPOINT_0, B_AX_EP_IDX, ep);
        rtw89_write8(d, R_AX_USB_ENDPOINT_2 + 1, NUMP);
    }
    return 0;
}
static int lv1_rcvy(struct rtw89_dev *d, enum rtw89_lv1_rcvy_step step)
{
    if (step == RTW89_LV1_RCVY_STEP_1) { rtw89_write32_set(d, R_AX_USB_WLAN0_1, B_AX_USBRX_RST | B_AX_USBTX_RST); msleep(30); return 0; }
    if (step == RTW89_LV1_RCVY_STEP_2) { rtw89_write32_clr(d, R_AX_USB_WLAN0_1, B_AX_USBRX_RST | B_AX_USBTX_RST); return 0; }
    return -EINVAL;
}
static void nothing(struct rtw89_dev *d) { }
static void nothing_b(struct rtw89_dev *d, bool b) { }
static int zero(struct rtw89_dev *d) { return 0; }
static const struct rtw89_hci_ops ops = {
    .tx_write = tx_write, .tx_kick_off = kick, .flush_queues = flush, .reset = nothing, .start = zero, .stop = nothing,
    .pause = nothing_b, .switch_mode = nothing_b, .recalc_int_mit = nothing,
    .read8 = r8, .read16 = r16, .read32 = r32, .write8 = w8, .write16 = w16, .write32 = w32,
    .mac_pre_init = mac_pre_init, .mac_pre_deinit = zero, .mac_post_init = mac_post_init, .deinit = zero,
    .check_and_reclaim_tx_resource = room, .mac_lv1_rcvy = lv1_rcvy, .dump_err_status = nothing,
};

struct rtw89_dev *hci_usb_open(const struct rtw89_driver_info *info)
{
    static struct device dev;
    struct rtw89_dev *d;
    skb_queue_head_init(&g_late);
    if (usbio_open(&g_info)) { compat_log("err", "adapter not found or busy"); return NULL; }
    if (g_info.n_out < RTW89_MAX_BULKOUT_NUM) { compat_log("err", "the adapter shows %d ways to send, %d are needed", g_info.n_out, RTW89_MAX_BULKOUT_NUM); usbio_close(); return NULL; }
    d = rtw89_alloc_ieee80211_hw(&dev, sizeof(struct rtw89_usb), info->chip, info->variant);
    if (!d) { usbio_close(); return NULL; }
    g_d = d;
    d->hci.ops = &ops; d->hci.type = RTW89_HCI_TYPE_USB; d->hci.dle_type = RTW89_HCI_DLE_TYPE_USB2;
    return d;
}
void hci_usb_close(void)
{
    if (g_damaged || g_dropped) printf("usb: %u transfers were damaged, %u dropped while the firmware was asked\n", g_damaged, g_dropped);
    usbio_close();
}
