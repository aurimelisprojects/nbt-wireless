/* "nbtwifi89 switch": the TX10UB Nano is plugged in as a disk with drivers for Windows (0bda:1a2b, the number Realtek gives every
 * adapter that does this) and becomes a Wi-Fi adapter with its own number when that disk is ejected. This ejects it, with the two
 * SCSI commands every system uses for it (ALLOW MEDIUM REMOVAL, then START STOP UNIT with "eject"), over USB's Bulk-Only Transport.
 * The NBT's own driver for disks (devb-umass) may be busy with it at the same time: both send commands then, so an answer can be the
 * other's, and everything is tried three times. Exit code 0: the disk is gone. */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "../usbdi.h"
#include "cdmode.h"
#define CD_VENDOR 0x0bda
#define CD_DEVICE 0x1a2b
#define SHORT_MS 3000u
#define say(...) (printf(__VA_ARGS__), fflush(stdout))   /* at once: the controller may have to end us */

static usbd_instance g_cd;
static volatile int g_have, g_gone;
static struct usbd_device *g_dev;
static struct usbd_pipe *g_in, *g_out;
/* usbd_io does not wait on a bulk pipe, with or without a function to call: every transfer has its own urb and buffer, and its end is
 * told by done(). usbd_detach waits for ever for a transfer that never ends (it did so in a car, v2026.12.22-rc2). */
struct xfer { struct usbd_urb *urb; unsigned char *buf; u32 status, got; int rc; volatile int busy; };
static struct xfer g_cbw, g_csw;

static void inserted(struct usbd_connection *c, usbd_instance *i)
{
    (void)c;
    if (g_have || i->ident.vendor != CD_VENDOR || i->ident.device != CD_DEVICE) return;
    g_cd = *i;
    __sync_synchronize();
    g_have = 1;
}
static void removed(struct usbd_connection *c, usbd_instance *i) { (void)c; if (g_have && i->devno == g_cd.devno && i->path == g_cd.path) g_gone = 1; }

static void done(struct usbd_urb *urb, struct usbd_pipe *pipe, void *arg)
{
    struct xfer *x = arg;
    (void)pipe;
    x->rc = usbd_urb_status(urb, &x->status, &x->got);   /* 0, or an errno: it also tells a time limit (04000000) */
    __sync_synchronize();
    x->busy = 0;
}
static int ended(struct xfer *x, int ms) { for (; x->busy && ms > 0; ms -= 5) usleep(5000); return !x->busy; }
static int start(struct xfer *x, struct usbd_pipe *p, u32 flags, unsigned len)
{
    int rc;
    x->status = x->got = 0; x->rc = 0;
    x->busy = 1;
    usbd_setup_bulk(x->urb, flags, x->buf, len);
    rc = usbd_io(x->urb, p, done, x, SHORT_MS);
    if (rc) { x->busy = 0; say("cd: %s: %s\n", flags & URB_DIR_IN ? "read" : "write", strerror(rc)); }
    return rc;
}
/* 0: ended well. A transfer that does not end is broken off, so that none is left behind */
static int finish(struct xfer *x, struct usbd_pipe *p, const char *what)
{
    int i;
    for (i = 0; i < (int)SHORT_MS + 500 && x->busy && !g_gone; i += 5) usleep(5000);
    if (g_gone) ended(x, 500);   /* the NBT ends it itself when the disk goes */
    if (x->busy) { usbd_abort_pipe(p); ended(x, 500); }
    if (x->busy) { say("cd: %s: does not end\n", what); return 1; }
    if (x->rc) { say("cd: %s: %s (status %08x)\n", what, strerror(x->rc), x->status); return 1; }
    return 0;
}
static void command(const char *what, unsigned tag, const unsigned char cdb[6])
{
    unsigned char *b = g_cbw.buf;
    u32 t;
    int i;
    if (g_cbw.busy || g_csw.busy) return;
    memset(b, 0, 31);
    memcpy(b, "USBC", 4);
    memcpy(b + 4, &tag, 4);
    b[14] = 6;   /* no data, LUN 0, a command of 6 bytes */
    memcpy(b + 15, cdb, 6);
    if (start(&g_cbw, g_out, URB_DIR_OUT, 31) || finish(&g_cbw, g_out, what)) return;
    for (i = 0; i < 2 && !g_gone; ++i) {   /* twice: the first answer may be the one the NBT's driver waits for */
        if (start(&g_csw, g_in, URB_DIR_IN | URB_SHORT_XFER_OK, 512) || finish(&g_csw, g_in, "its answer")) return;
        b = g_csw.buf;
        memcpy(&t, b + 4, 4);
        if (g_csw.got == 13 && !memcmp(b, "USBS", 4) && t == tag) { say("cd: %s: answer %u\n", what, b[12]); return; }
        say("cd: %s: %u bytes that are not its answer\n", what, g_csw.got);
    }
}
int cdmode_switch(void)
{
    static const unsigned char allow[6] = { 0x1e, 0, 0, 0, 0, 0 }, eject[6] = { 0x1b, 0, 0, 0, 2, 0 };
    static usbd_ident ident = { CD_VENDOR, CD_DEVICE, USBD_ANY, USBD_ANY, USBD_ANY };
    static usbd_funcs funcs = { 3, inserted, removed, 0 };
    static usbd_connect_parm parm;
    struct usbd_connection *conn = 0;
    struct usbd_desc_node *node, *ep_node;
    unsigned char *e;
    int i, k, rc;

    parm.vusb = 0x0110; parm.vusbd = 0x0101; parm.ident = &ident; parm.funcs = &funcs; parm.connect_wait = 1;
    rc = usbd_connect(&parm, &conn);
    if (rc) { say("cd: connect: %s\n", strerror(rc)); return 1; }
    for (i = 0; i < 30 && !g_have; ++i) usleep(100000);
    if (!g_have) { say("cd: no %04x:%04x\n", CD_VENDOR, CD_DEVICE); usbd_disconnect(conn); return 1; }
    say("cd: %04x:%04x (bus %u, address %u, interface %x, class %x)\n", CD_VENDOR, CD_DEVICE, g_cd.path, g_cd.devno, g_cd.iface, g_cd.ident.dclass);
    rc = usbd_attach(conn, &g_cd, 0, &g_dev);
    if (rc) { say("cd: attach: %s\n", strerror(rc)); usbd_disconnect(conn); return 1; }
    if (usbd_interface_descriptor(g_dev, (unsigned char)g_cd.config, (unsigned char)g_cd.iface, 0, &node))
        for (i = 0; (e = usbd_parse_descriptors(g_dev, node, USB_DESC_ENDPOINT, i, &ep_node)) != 0; ++i) {
            if ((e[3] & 3) != 2) continue;   /* bulk */
            if (e[2] & 0x80) { if (!g_in) rc = usbd_open_pipe(g_dev, e, &g_in); }
            else if (!g_out) rc = usbd_open_pipe(g_dev, e, &g_out);
            if (rc) { say("cd: endpoint %02x: %s\n", e[2], strerror(rc)); break; }
        }
    g_cbw.urb = usbd_alloc_urb(0); g_cbw.buf = usbd_alloc(512);
    g_csw.urb = usbd_alloc_urb(0); g_csw.buf = usbd_alloc(512);
    if (rc || !g_in || !g_out || !g_cbw.urb || !g_cbw.buf || !g_csw.urb || !g_csw.buf) say("cd: no way to send commands to it\n");
    else for (k = 0; k < 3 && !g_gone; ++k) {
        command("allow removal", 0x4e425430u + 2 * (unsigned)k, allow);
        if (!g_gone) command("eject", 0x4e425431u + 2 * (unsigned)k, eject);
        for (i = 0; i < 30 && !g_gone; ++i) usleep(100000);
    }
    say("cd: the disk is %s\n", g_gone ? "gone" : "still there");
    if (g_cbw.busy || g_csw.busy) { say("cd: a transfer is left: the NBT cleans up after us\n"); return !g_gone; }   /* usbd_detach would never return */
    if (g_in) usbd_close_pipe(g_in);
    if (g_out) usbd_close_pipe(g_out);
    usbd_detach(g_dev);
    usbd_disconnect(conn);
    say("cd: let go of it\n");
    return !g_gone;
}
