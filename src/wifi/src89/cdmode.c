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
static struct usbd_urb *g_urb;
static unsigned char *g_buf;

static void inserted(struct usbd_connection *c, usbd_instance *i)
{
    (void)c;
    if (g_have || i->ident.vendor != CD_VENDOR || i->ident.device != CD_DEVICE) return;
    g_cd = *i;
    __sync_synchronize();
    g_have = 1;
}
static void removed(struct usbd_connection *c, usbd_instance *i) { (void)c; if (g_have && i->devno == g_cd.devno && i->path == g_cd.path) g_gone = 1; }

static int move(struct usbd_pipe *p, u32 flags, unsigned len, u32 *got)
{
    u32 st = 0;
    int rc;
    *got = 0;
    usbd_setup_bulk(g_urb, flags, g_buf, len);
    rc = usbd_io(g_urb, p, 0, 0, SHORT_MS);   /* waits for the end */
    usbd_urb_status(g_urb, &st, got);
    if (rc) { say("cd: %s: %s (status %08x)\n", flags & URB_DIR_IN ? "read" : "write", strerror(rc), st); if (!g_gone) usbd_abort_pipe(p); }
    return rc;
}
static void command(const char *what, unsigned tag, const unsigned char cdb[6])
{
    u32 got, t;
    int i;
    memset(g_buf, 0, 31);
    memcpy(g_buf, "USBC", 4);
    memcpy(g_buf + 4, &tag, 4);
    g_buf[14] = 6;   /* no data, LUN 0, a command of 6 bytes */
    memcpy(g_buf + 15, cdb, 6);
    if (move(g_out, URB_DIR_OUT, 31, &got)) return;
    for (i = 0; i < 2 && !g_gone; ++i) {   /* twice: the first answer may be the one the NBT's driver waits for */
        if (move(g_in, URB_DIR_IN | URB_SHORT_XFER_OK, 512, &got)) return;
        memcpy(&t, g_buf + 4, 4);
        if (got == 13 && !memcmp(g_buf, "USBS", 4) && t == tag) { say("cd: %s: answer %u\n", what, g_buf[12]); return; }
        say("cd: %s: %u bytes that are not its answer\n", what, got);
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
    g_urb = usbd_alloc_urb(0);
    g_buf = usbd_alloc(512);
    if (rc || !g_in || !g_out || !g_urb || !g_buf) say("cd: no way to send commands to it\n");
    else for (k = 0; k < 3 && !g_gone; ++k) {
        command("allow removal", 0x4e425430u + 2 * (unsigned)k, allow);
        if (!g_gone) command("eject", 0x4e425431u + 2 * (unsigned)k, eject);
        for (i = 0; i < 30 && !g_gone; ++i) usleep(100000);
    }
    say("cd: the disk is %s\n", g_gone ? "gone" : "still there");
    if (g_in) usbd_close_pipe(g_in);
    if (g_out) usbd_close_pipe(g_out);
    usbd_detach(g_dev);
    usbd_disconnect(conn);
    return !g_gone;
}
