/* cdmode.c ("nbtwifi89 switch") without USB: a make-believe disk that becomes a Wi-Fi adapter when it is ejected as SCSI wants it, and the
 * NBT's own disk driver getting in between. The bytes of the two commands are checked as the USB and SCSI standards write them. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../src/wifi/src89/cdmode.c"
#undef say
static enum { NORMAL, OTHER, SILENT, DEAF, STAYS, ABSENT, PHONE, BUSY, LATE } how;
static usbd_funcs *fn; static usbd_instance disk; static int bad, ejects, allows, wrong, reads, opened, closed, attached, connected, foreign; static u32 tag, dir, len, got; static unsigned char mem_[512], *mem = mem_;
static unsigned char ep[3][7] = { { 7, 5, 0x03, 3, 64, 0, 1 }, { 7, 5, 0x81, 2, 0, 2, 0 }, { 7, 5, 0x02, 2, 0, 2, 0 } };   /* an interrupt endpoint before the two bulk ones */
#define OK(x, ...) do { int r_ = (x); printf("%s ", r_ ? "  ok  " : "BAD   "); printf(__VA_ARGS__); printf("\n"); bad += !r_; } while (0)
int usbd_connect(usbd_connect_parm *p, struct usbd_connection **c)
{
    usbd_instance d = disk;
    ++connected; fn = p->funcs; *c = (void *)&fn;
    if (how == PHONE) { d.ident.vendor = 0x05ac; d.ident.device = 0x12a8; }
    if (how != ABSENT) fn->insertion(0, &d);
    return 0;
}
int usbd_disconnect(struct usbd_connection *c) { (void)c; --connected; return 0; }
int usbd_attach(struct usbd_connection *c, usbd_instance *i, u32 x, struct usbd_device **d) { (void)c; (void)i; (void)x; if (how == BUSY) return 16; ++attached; *d = (void *)&disk; return 0; }
int usbd_detach(struct usbd_device *d) { (void)d; --attached; return 0; }
void *usbd_interface_descriptor(struct usbd_device *d, u8 a, u8 b, u8 c, struct usbd_desc_node **n) { (void)d; (void)a; (void)b; (void)c; *n = 0; return ep; }
void *usbd_parse_descriptors(struct usbd_device *d, struct usbd_desc_node *n, u32 t, int i, struct usbd_desc_node **o) { (void)d; (void)n; (void)o; return t == USB_DESC_ENDPOINT && i < 3 ? ep[i] : 0; }
int usbd_open_pipe(struct usbd_device *d, void *e, struct usbd_pipe **p) { (void)d; ++opened; *p = e; return 0; }
int usbd_close_pipe(struct usbd_pipe *p) { (void)p; ++closed; return 0; }
struct usbd_urb *usbd_alloc_urb(struct usbd_urb *u) { (void)u; return (void *)&tag; }
void *usbd_alloc(u32 n) { return n <= 512 ? mem : 0; }
int usbd_abort_pipe(struct usbd_pipe *p) { (void)p; return 0; }
int usbd_setup_bulk(struct usbd_urb *u, u32 f, void *b, u32 n) { (void)u; dir = f; len = n; if (b != mem) ++wrong; return 0; }
int usbd_urb_status(struct usbd_urb *u, u32 *s, u32 *l) { (void)u; *s = 0; *l = got; return 0; }
int usbd_io(struct usbd_urb *u, struct usbd_pipe *p, usbd_done f, void *h, u32 ms)
{
    static const unsigned char allow[16] = { 0x1e }, eject[16] = { 0x1b, 0, 0, 0, 2 };
    unsigned char *e = (void *)p;
    (void)u; (void)h; got = 0;
    if (f || !ms || ms > 10000) ++wrong;   /* must wait, and not for ever */
    if ((dir & 3) == URB_DIR_OUT) {
        if (e[2] != 0x02 || len != 31 || memcmp(mem, "USBC", 4) || memcmp(mem + 8, "\0\0\0\0\0\0\6", 7)) ++wrong;
        if (how == DEAF) return 260;
        memcpy(&tag, mem + 4, 4); foreign = how == OTHER; got = 31;
        if (!memcmp(mem + 15, allow, 16)) ++allows;
        else if (!memcmp(mem + 15, eject, 16)) { if (++ejects > (how == LATE) && how != STAYS && allows >= ejects) { fn->removal(0, &disk); if (how == SILENT) return 0; } }
        else ++wrong;
        return 0;
    }
    ++reads;
    if (e[2] != 0x81 || (dir & 3) != URB_DIR_IN || len != 512) ++wrong;
    if (how == SILENT && ejects) return 260;   /* it is gone before it answers */
    memset(mem, 0, 13); memcpy(mem, "USBS", 4); { u32 t = foreign ? 1 : tag; memcpy(mem + 4, &t, 4); } foreign = 0; got = 13;
    return 0;
}
static int run(int h) { how = h; ejects = allows = wrong = reads = opened = closed = 0; g_have = g_gone = 0; g_in = g_out = 0; g_dev = 0; return cdmode_switch(); }
static int tidy(void) { return !wrong && !connected && !attached && opened == closed; }
int main(void)
{
    disk.path = 0; disk.devno = 3; disk.config = 1; disk.ident.vendor = 0x0bda; disk.ident.device = 0x1a2b; disk.ident.dclass = 8;
    OK(run(NORMAL) == 0 && ejects == 1 && allows == 1 && tidy(), "the disk is ejected with one try");
    OK(run(OTHER) == 0 && ejects == 1 && tidy(), "an answer meant for the NBT's own disk driver comes first: read on");
    OK(run(SILENT) == 0 && ejects == 1 && tidy(), "the disk goes without an answer");
    OK(run(LATE) == 0 && ejects == 2 && tidy(), "the first eject does nothing: the second does");
    OK(run(STAYS) == 1 && ejects == 3 && tidy(), "it never goes: three tries, exit code 1");
    OK(run(DEAF) == 1 && !ejects && tidy(), "it takes no commands: exit code 1");
    OK(run(BUSY) == 1 && !ejects && tidy(), "the NBT does not let us at it: exit code 1");
    OK(run(ABSENT) == 1 && !opened && tidy(), "no such disk: exit code 1, nothing is touched");
    OK(run(PHONE) == 1 && !opened && tidy(), "another device: it is not touched");
    printf(bad ? "%d BAD\n" : "ALL GOOD\n", bad);
    return bad != 0;
}
