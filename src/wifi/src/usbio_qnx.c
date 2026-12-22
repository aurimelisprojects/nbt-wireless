/* usbio.h with QNX 6.5's USB client library. Four reads are always queued, so nothing is lost between two polls. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "../usbdi.h"
#include "usbio.h"
typedef struct { int count; unsigned owner; } sem_t;   /* sync_t */
int sem_init(sem_t *, int, unsigned); int sem_post(sem_t *); int sem_timedwait_monotonic(sem_t *, const struct timespec *);
#define N_IN 4
#define IN_SIZE 32768
#define OUT_SIZE 16384
#define FOREVER 0xffffffffu

struct xfer { struct usbd_urb *urb; unsigned char *buf; volatile int done; u32 status, got; sem_t *sem; int pipe, counted; unsigned long long at; volatile unsigned long long end; };
static struct usbd_connection *g_conn;
static struct usbd_device *g_dev;
static struct usbd_pipe *g_ctl, *g_in, *g_out[USBIO_N_OUT];
static unsigned char g_out_ep[USBIO_N_OUT];
static int g_n_out;
static struct usbd_urb *g_ctl_urb;
static unsigned char *g_ctl_buf;
static struct xfer g_rx[N_IN], g_tx;
#define TXQ_SIZE 4096
static struct xfer g_txq[USBIO_TXQ];
static unsigned long long g_moved[USBIO_N_OUT];   /* when the endpoint last finished something, or began after a rest */
unsigned usbio_tx_bad, usbio_rx_bad, usbio_tx_full, usbio_tx_longest, usbio_tx_seen;
static unsigned g_head;
static sem_t g_rx_sem, g_tx_sem, g_txq_sem;
static volatile int g_have, g_gone;
static usbd_instance g_inst;

/* The adapters we drive, by chip: the USB IDs of rtw88/rtw8821au.c, rtw8812au.c, rtw8822bu.c and rtw8723du.c, in their order
 * (tools/adapter_ids.py compares the lists). Only 2357:011e was tried in a car; no RTL8812AU, RTL8822BU or RTL8723DU adapter was
 * ever run with this program. */
#ifndef NBT_RTW89
static const u16 g_ids_8821a[][2] = {
    { 0x0bda, 0x0811 }, { 0x0bda, 0x0820 }, { 0x0bda, 0x0821 }, { 0x0bda, 0x8822 }, { 0x0bda, 0x0823 }, { 0x0bda, 0xa811 },
    { 0x0411, 0x0242 }, { 0x0411, 0x029b }, { 0x04bb, 0x0953 }, { 0x056e, 0x4007 }, { 0x056e, 0x400e }, { 0x056e, 0x400f },
    { 0x0846, 0x9052 }, { 0x0e66, 0x0023 }, { 0x2001, 0x3314 }, { 0x2001, 0x3318 }, { 0x2019, 0xab32 }, { 0x20f4, 0x804b },
    { 0x2357, 0x011e }, { 0x2357, 0x011f }, { 0x2357, 0x0120 }, { 0x3823, 0x6249 }, { 0x7392, 0xa811 }, { 0x7392, 0xa812 },
    { 0x7392, 0xa813 }, { 0x7392, 0xb611 },
};
static const u16 g_ids_8812a[][2] = {
    { 0x0bda, 0x8812 }, { 0x0bda, 0x881a }, { 0x0bda, 0x881b }, { 0x0bda, 0x881c }, { 0x0409, 0x0408 }, { 0x0411, 0x025d },
    { 0x04bb, 0x0952 }, { 0x050d, 0x1106 }, { 0x050d, 0x1109 }, { 0x0586, 0x3426 }, { 0x0789, 0x016e }, { 0x07b8, 0x8812 },
    { 0x0846, 0x9051 }, { 0x0b05, 0x17d2 }, { 0x0df6, 0x0074 }, { 0x0e66, 0x0022 }, { 0x1058, 0x0632 }, { 0x13b1, 0x003f },
    { 0x148f, 0x9097 }, { 0x1740, 0x0100 }, { 0x2001, 0x330e }, { 0x2001, 0x3313 }, { 0x2001, 0x3315 }, { 0x2001, 0x3316 },
    { 0x2019, 0xab30 }, { 0x20f4, 0x805b }, { 0x2357, 0x0101 }, { 0x2357, 0x0103 }, { 0x2357, 0x010d }, { 0x2357, 0x010e },
    { 0x2357, 0x010f }, { 0x2357, 0x0122 }, { 0x2604, 0x0012 }, { 0x7392, 0xa822 },
};
static const u16 g_ids_8822b[][2] = {
    { 0x0bda, 0xb812 }, { 0x0bda, 0xb82c }, { 0x0bda, 0x2102 }, { 0x7392, 0xb822 }, { 0x7392, 0xc822 }, { 0x7392, 0xd822 },
    { 0x7392, 0xe822 }, { 0x7392, 0xf822 }, { 0x0bda, 0xb81a }, { 0x0b05, 0x1841 }, { 0x0b05, 0x184c }, { 0x0b05, 0x19aa },
    { 0x0b05, 0x1870 }, { 0x0b05, 0x1874 }, { 0x2001, 0x331e }, { 0x2001, 0x331c }, { 0x2001, 0x331f }, { 0x13b1, 0x0043 },
    { 0x13b1, 0x0045 }, { 0x2357, 0x012d }, { 0x2357, 0x0138 }, { 0x2357, 0x0115 }, { 0x2357, 0x012e }, { 0x2357, 0x0116 },
    { 0x2357, 0x0117 }, { 0x0846, 0x9055 }, { 0x0e66, 0x0025 }, { 0x04ca, 0x8602 }, { 0x20f4, 0x808a }, { 0x20f4, 0x805a },
    { 0x056e, 0x4011 }, { 0x2c4e, 0x0107 }, { 0x2c4e, 0x010a }, { 0x2001, 0x3322 },
};
static const u16 g_ids_8723d[][2] = {
    { 0x0bda, 0xd723 }, { 0x7392, 0xd611 },
};
#else
/* nbtwifi89, the program with the rtw89 driver: the TP-Link Archer TX10UB Nano and nothing else. The driver knows more adapters with this
 * chip; none of them is taken here. Never run with the adapter. */
static const u16 g_ids_8851b[][2] = {
    { 0x3625, 0x010b },
};
#endif
static int g_exact;   /* the controller named the adapter (NBTWIFI_ADAPTER): the USB library is asked for that one only */
/* which chip the adapter has (USBIO_8821A, USBIO_8812A, USBIO_8822B, USBIO_8723D, USBIO_8851B), -1: not one of ours */
static int listed(u32 v, u32 p)
{
    unsigned k;
#ifdef NBT_RTW89
    for (k = 0; k < sizeof(g_ids_8851b) / sizeof(*g_ids_8851b); ++k) if (v == g_ids_8851b[k][0] && p == g_ids_8851b[k][1]) return USBIO_8851B;
#else
    for (k = 0; k < sizeof(g_ids_8821a) / sizeof(*g_ids_8821a); ++k) if (v == g_ids_8821a[k][0] && p == g_ids_8821a[k][1]) return USBIO_8821A;
    for (k = 0; k < sizeof(g_ids_8812a) / sizeof(*g_ids_8812a); ++k) if (v == g_ids_8812a[k][0] && p == g_ids_8812a[k][1]) return USBIO_8812A;
    for (k = 0; k < sizeof(g_ids_8822b) / sizeof(*g_ids_8822b); ++k) if (v == g_ids_8822b[k][0] && p == g_ids_8822b[k][1]) return USBIO_8822B;
    for (k = 0; k < sizeof(g_ids_8723d) / sizeof(*g_ids_8723d); ++k) if (v == g_ids_8723d[k][0] && p == g_ids_8723d[k][1]) return USBIO_8723D;
#endif
    return -1;
}
static int hex4(const char *s, u32 *v)
{
    int i, c;
    for (*v = 0, i = 0; i < 4; ++i) { c = s[i]; c = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; if (c < 0) return 0; *v = *v << 4 | (u32)c; }
    return 1;
}
#define N_SEEN 8
static u32 g_seen[N_SEEN][2];   /* what else was shown before the adapter: only for the message when there is none */
static volatile unsigned g_n_seen;

/* Called in the USB library's thread. When the controller named the adapter, the library shows that one only, as it always did.
 * Without a name we ask for every USB device, so these two are called for the hub's other devices too (phones, sticks), perhaps
 * once for each interface: then only an adapter of the list is taken. Only the first is taken; nothing else changes anything. */
static void inserted(struct usbd_connection *c, usbd_instance *i)
{
    unsigned n = g_n_seen;
    (void)c;
    if (g_have) return;
    if ((!g_exact && listed(i->ident.vendor, i->ident.device) < 0) || i->ident.dclass == 0xe0) {   /* e0: the Bluetooth interfaces of an adapter that has both */
        if (n && g_seen[n - 1][0] == i->ident.vendor && g_seen[n - 1][1] == i->ident.device) return;   /* its next interface */
        if (n < N_SEEN) { g_seen[n][0] = i->ident.vendor; g_seen[n][1] = i->ident.device; g_n_seen = n + 1; }
        return;
    }
    g_inst = *i;
    __sync_synchronize();
    g_have = 1;
}
static void removed(struct usbd_connection *c, usbd_instance *i) { (void)c; if (g_have && i->devno == g_inst.devno && i->path == g_inst.path) g_gone = 1; }
static unsigned long long now_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (unsigned long long)t.tv_sec * 1000 + (unsigned)(t.tv_nsec / 1000000); }
static void done(struct usbd_urb *urb, struct usbd_pipe *pipe, void *arg)
{
    struct xfer *x = arg;
    (void)pipe;
    usbd_urb_status(urb, &x->status, &x->got);
    x->end = now_ms();   /* in the USB library's thread: the real end, whatever the main loop does */
    __sync_synchronize();
    x->done = 1;
    sem_post(x->sem);
}
static int wait_done(struct xfer *x, unsigned ms)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    t.tv_sec += (int)(ms / 1000);
    t.tv_nsec += (long)(ms % 1000) * 1000000;
    if (t.tv_nsec >= 1000000000) { t.tv_nsec -= 1000000000; ++t.tv_sec; }
    while (!x->done)
        if (sem_timedwait_monotonic(x->sem, &t)) break;
    return x->done;
}
static int queue_in(struct xfer *x)
{
    x->done = 0;
    usbd_setup_bulk(x->urb, URB_DIR_IN | URB_SHORT_XFER_OK, x->buf, IN_SIZE);
    return usbd_io(x->urb, g_in, done, x, FOREVER);
}
static int fail(const char *what, int rc) { printf("usb: %s: %s\n", what, rc > 0 ? strerror(rc) : "failed"); usbio_close(); return -1; }

int usbio_open(struct usbio_info *info)
{
    static usbd_ident ident = { USBD_ANY, USBD_ANY, USBD_ANY, USBD_ANY, USBD_ANY };
    static usbd_funcs funcs = { 3, inserted, removed, 0 };
    static usbd_connect_parm parm;
    struct usbd_desc_node *node, *ep_node;
    unsigned char *e;
    void *dd;
    const char *want = getenv("NBTWIFI_ADAPTER");   /* "2357:011e": what the controller found in the USB list */
    int i, rc, again;
    u32 v, p;
    memset(info, 0, sizeof(*info));
    g_exact = want && hex4(want, &v) && want[4] == ':' && hex4(want + 5, &p) && !want[9] && listed(v, p) >= 0;
    ident.vendor = g_exact ? v : USBD_ANY; ident.device = g_exact ? p : USBD_ANY;   /* not named: every device, inserted() picks ours */
    if (want && !g_exact) printf("usb: NBTWIFI_ADAPTER=%s is not an adapter of the list: looking at every device\n", want);
    sem_init(&g_rx_sem, 0, 0);
    sem_init(&g_tx_sem, 0, 0);
    sem_init(&g_txq_sem, 0, 0);
    parm.vusb = 0x0110; parm.vusbd = 0x0101; parm.ident = &ident; parm.funcs = &funcs; parm.connect_wait = 1;
    rc = usbd_connect(&parm, &g_conn);
    if (rc) { g_conn = 0; return fail("connect", rc); }
    for (i = 0; i < 30 && !g_have; ++i) usleep(100000);
    if (!g_have) {
        if (g_n_seen) { printf("usb: no adapter of the list among the devices shown:"); for (i = 0; i < (int)g_n_seen; ++i) printf(" %04x:%04x", g_seen[i][0], g_seen[i][1]); printf("\n"); }
        return fail("adapter not plugged in", -1);
    }
    info->vendor = g_exact ? v : g_inst.ident.vendor; info->device = g_exact ? p : g_inst.ident.device; info->chip = listed(info->vendor, info->device);
    printf("usb: adapter %04x:%04x (bus %u, address %u, configuration %x, interface %x, class %x)\n", info->vendor, info->device,
           g_inst.path, g_inst.devno, g_inst.config, g_inst.iface, g_inst.ident.dclass);
    rc = usbd_attach(g_conn, &g_inst, 0, &g_dev);
    if (rc) { g_dev = 0; return fail("attach", rc); }
    dd = usbd_parse_descriptors(g_dev, 0, USB_DESC_DEVICE, 0, &node);
    rc = dd ? usbd_open_pipe(g_dev, dd, &g_ctl) : -1;
    if (rc) return fail("control pipe", rc);
    g_ctl_urb = usbd_alloc_urb(0);
    g_ctl_buf = usbd_alloc(64);
    for (again = 0;; ++again) {
        if (!usbd_interface_descriptor(g_dev, (unsigned char)g_inst.config, (unsigned char)g_inst.iface, 0, &node))
            return fail("interface", -1);
        rc = 0;
        for (i = 0; !rc && (e = usbd_parse_descriptors(g_dev, node, USB_DESC_ENDPOINT, i, &ep_node)) != 0; ++i) {
            if ((e[3] & 3) != 2) continue;   /* bmAttributes: bulk */
            if (e[4] == 0 && (e[5] & 7) == 2) info->high_speed = 1;   /* 512-byte packets */
            if (e[2] & 0x80) { if (!g_in) { rc = usbd_open_pipe(g_dev, e, &g_in); info->in = e[2]; } }
            else if (g_n_out < USBIO_N_OUT) { rc = usbd_open_pipe(g_dev, e, &g_out[g_n_out]); if (!rc) g_out_ep[g_n_out++] = e[2]; }
        }
        if (!rc || again) break;
        printf("usb: bulk pipe: %s, selecting the interface first\n", strerror(rc));
        while (g_n_out) usbd_close_pipe(g_out[--g_n_out]);
        if (g_in) { usbd_close_pipe(g_in); g_in = 0; }
        usbd_select_interface(g_dev, (unsigned char)g_inst.iface, 0);
    }
    if (rc) return fail("bulk pipe", rc);
    info->n_out = g_n_out;
    memcpy(info->out, g_out_ep, USBIO_N_OUT);
    g_tx.urb = usbd_alloc_urb(0); g_tx.buf = usbd_alloc(OUT_SIZE); g_tx.sem = &g_tx_sem;
    if (!g_in || !g_n_out || !g_ctl_urb || !g_ctl_buf || !g_tx.urb || !g_tx.buf) return fail("pipes or memory", -1);
    for (i = 0; i < USBIO_TXQ; ++i) {
        g_txq[i].urb = usbd_alloc_urb(0); g_txq[i].buf = usbd_alloc(TXQ_SIZE); g_txq[i].sem = &g_txq_sem; g_txq[i].done = g_txq[i].counted = 1;
        if (!g_txq[i].urb || !g_txq[i].buf) return fail("memory", -1);
    }
    for (i = 0; i < N_IN; ++i) {
        g_rx[i].urb = usbd_alloc_urb(0); g_rx[i].buf = usbd_alloc(IN_SIZE); g_rx[i].sem = &g_rx_sem; g_rx[i].done = 1;
        if (!g_rx[i].urb || !g_rx[i].buf) return fail("memory", -1);
        rc = queue_in(&g_rx[i]);
        if (rc) return fail("read", rc);
    }
    return 0;
}
void usbio_close(void)
{
    int i;
    if (g_in) { usbd_abort_pipe(g_in); for (i = 0; i < N_IN; ++i) if (g_rx[i].urb && !g_rx[i].done) wait_done(&g_rx[i], 500); usbd_close_pipe(g_in); g_in = 0; }
    for (i = 0; i < USBIO_TXQ; ++i) if (g_txq[i].urb && !g_txq[i].done) { usbd_abort_pipe(g_out[g_txq[i].pipe]); wait_done(&g_txq[i], 500); }
    while (g_n_out) usbd_close_pipe(g_out[--g_n_out]);
    if (g_ctl) { usbd_close_pipe(g_ctl); g_ctl = 0; }
    if (g_dev) { usbd_detach(g_dev); g_dev = 0; }
    if (g_conn) { usbd_disconnect(g_conn); g_conn = 0; }   /* buffers go with the process */
}
int usbio_reg(int read, unsigned addr, void *buf, unsigned len)
{
    u32 st = 0, got = 0;
    int rc;
    if (g_gone || len > 64) return -1;
    if (read) memset(g_ctl_buf, 0, len); else memcpy(g_ctl_buf, buf, len);
    usbd_setup_vendor(g_ctl_urb, read ? URB_DIR_IN | URB_SHORT_XFER_OK : URB_DIR_OUT, 5, read ? 0xc0 : 0x40, (u16)addr, USBIO_INDEX(addr), g_ctl_buf, len);
    rc = usbd_io(g_ctl_urb, g_ctl, 0, 0, 1000);
    usbd_urb_status(g_ctl_urb, &st, &got);
    if (rc) return -rc;
    if (read) memcpy(buf, g_ctl_buf, len);
    return read ? (int)got : (int)len;
}
int usbio_out(unsigned char ep, const void *buf, unsigned len)
{
    int i, rc;
    for (i = 0; i < g_n_out && g_out_ep[i] != ep; ++i) ;
    if (g_gone || i == g_n_out || len > OUT_SIZE) return -1;
    memcpy(g_tx.buf, buf, len);
    g_tx.done = 0;
    usbd_setup_bulk(g_tx.urb, URB_DIR_OUT, g_tx.buf, len);
    rc = usbd_io(g_tx.urb, g_out[i], done, &g_tx, FOREVER);
    if (rc) { g_tx.done = 1; return -rc; }
    if (!wait_done(&g_tx, 1000)) { usbd_abort_pipe(g_out[i]); wait_done(&g_tx, 1000); return -110; }
    return g_tx.status & 0x0a000000u ? -(int)(g_tx.status >> 24) - 1000 : (int)len;
}
/* counts what ended, and frees an endpoint that moves nothing for a second (as the waiting usbio_out does) */
static void txq_check(void)
{
    unsigned long long now = now_ms();
    int i, p, busy[USBIO_N_OUT] = { 0 };
    for (i = 0; i < USBIO_TXQ; ++i) {
        struct xfer *x = &g_txq[i];
        if (!x->done) { ++busy[x->pipe]; continue; }
        if (x->counted) continue;
        __sync_synchronize();
        x->counted = 1; g_moved[x->pipe] = now; if (x->end - x->at > usbio_tx_longest) usbio_tx_longest = (unsigned)(x->end - x->at);
        if (now - x->at > usbio_tx_seen) usbio_tx_seen = (unsigned)(now - x->at);
        if (x->status & 0x0a000000u && !usbio_tx_bad++) printf("usb: write status %08x\n", x->status);
    }
    for (p = 0; p < g_n_out; ++p)
        if (busy[p] && now - g_moved[p] > 1000) {
            printf("usb: endpoint %02x moved nothing for 1 s, %d frames dropped\n", g_out_ep[p], busy[p]);
            usbd_abort_pipe(g_out[p]); g_moved[p] = now;
        }
}
int usbio_out_room(void)
{
    int i, n = 0;
    txq_check();
    for (i = 0; i < USBIO_TXQ; ++i) n += g_txq[i].done;
    return n;
}
int usbio_out_wait(int room, unsigned ms)
{
    unsigned long long end = now_ms() + ms;
    struct timespec t;
    int n;
    while ((n = usbio_out_room()) < room && !g_gone && now_ms() < end) {
        clock_gettime(CLOCK_MONOTONIC, &t);
        t.tv_nsec += 20000000; if (t.tv_nsec >= 1000000000) { t.tv_nsec -= 1000000000; ++t.tv_sec; }
        sem_timedwait_monotonic(&g_txq_sem, &t);
    }
    return n;
}
int usbio_out_queue(unsigned char ep, const void *buf, unsigned len)
{
    struct xfer *x = 0;
    int i, p, rc, busy = 0;
    for (p = 0; p < g_n_out && g_out_ep[p] != ep; ++p) ;
    if (g_gone || p == g_n_out || len > TXQ_SIZE) return -1;
    txq_check();
    for (i = 0; i < USBIO_TXQ; ++i) { if (g_txq[i].done) { if (!x) x = &g_txq[i]; } else if (g_txq[i].pipe == p) ++busy; }
    if (!x) { ++usbio_tx_full; return 1; }
    memcpy(x->buf, buf, len);
    x->pipe = p; x->status = 0; x->at = now_ms(); x->counted = 0; x->done = 0;
    if (!busy) g_moved[p] = now_ms();
    usbd_setup_bulk(x->urb, URB_DIR_OUT, x->buf, len);
    rc = usbd_io(x->urb, g_out[p], done, x, FOREVER);
    if (rc) { x->done = x->counted = 1; if (!usbio_tx_bad++) printf("usb: write: %s\n", strerror(rc)); return -1; }
    return 0;
}
int usbio_in(void *buf, unsigned len, unsigned timeout_ms)
{
    struct xfer *x = &g_rx[g_head];
    int n, rc;
    static unsigned bad;   /* one after the other: single damaged reads over hours are no reason to stop */
    if (g_gone) return -1;
    if (!wait_done(x, timeout_ms)) return 0;
    n = (int)(x->got < len ? x->got : len);
    memcpy(buf, x->buf, (unsigned)n);
    if (x->status & 0x0a000000u) {   /* ended with an error */
        if (!usbio_rx_bad++) printf("usb: read status %08x\n", x->status);
        ++bad;
        if (bad > 100) return -1;
        usleep(10000);
        n = 0;
    } else bad = 0;
    rc = queue_in(x);
    if (rc) { printf("usb: read: %s\n", strerror(rc)); return -1; }
    g_head = (g_head + 1) % N_IN;
    return n;
}
