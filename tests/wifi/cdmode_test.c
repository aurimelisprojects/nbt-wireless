/* cdmode.c ("nbtwifi89 switch") without USB: a make-believe disk that becomes a Wi-Fi adapter when it is ejected as SCSI wants it, and the
 * NBT's own disk driver getting in between. The bytes of the two commands are checked as the USB and SCSI standards write them. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include "../../src/wifi/src89/cdmode.c"
#undef say
static enum { NORMAL, OTHER, SILENT, DEAF, SLOW, LEFT, STAYS, ABSENT, PHONE, BUSY, LATE } how;
static usbd_funcs *fn; static usbd_instance disk; static int bad, ejects, allows, wrong, reads, opened, closed, attached, connected, foreign, hung; static u32 tag; static unsigned char *mem;
/* as libusbdi does it: usbd_io only starts a transfer, its end comes later from another thread, and an urb or a buffer in use must not be touched */
struct usbd_urb { int used; u32 dir, len, got, status; unsigned char *b; usbd_done f; void *h; struct usbd_pipe *p; pthread_t t; int fail, never; }; static struct usbd_urb urbs[64]; static int n_urbs, pending;
static void *later(void *a) { struct usbd_urb *u = a; usleep(3000); if (u->fail) u->status = how == SLOW ? 0x04000000 : 0x02000005; u->used = 0; __sync_fetch_and_sub(&pending, 1); u->f(u, u->p, u->h); return 0; }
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
int usbd_detach(struct usbd_device *d) { (void)d; if (pending) ++hung; --attached; return 0; }   /* the real one never returns then */
void *usbd_interface_descriptor(struct usbd_device *d, u8 a, u8 b, u8 c, struct usbd_desc_node **n) { (void)d; (void)a; (void)b; (void)c; *n = 0; return ep; }
void *usbd_parse_descriptors(struct usbd_device *d, struct usbd_desc_node *n, u32 t, int i, struct usbd_desc_node **o) { (void)d; (void)n; (void)o; return t == USB_DESC_ENDPOINT && i < 3 ? ep[i] : 0; }
int usbd_open_pipe(struct usbd_device *d, void *e, struct usbd_pipe **p) { (void)d; ++opened; *p = e; return 0; }
int usbd_close_pipe(struct usbd_pipe *p) { (void)p; ++closed; return 0; }
struct usbd_urb *usbd_alloc_urb(struct usbd_urb *u) { (void)u; return &urbs[n_urbs++]; }
static void *mems[8]; static int n_mems;   /* the program ends with them; here they go before the next run */
void *usbd_alloc(u32 n) { return mems[n_mems++] = calloc(1, n); }
int usbd_abort_pipe(struct usbd_pipe *p) { (void)p; return 0; }
int usbd_setup_bulk(struct usbd_urb *u, u32 f, void *b, u32 n) { int i; for (i = 0; i < n_urbs; ++i) if (urbs[i].used && (u == &urbs[i] || b == urbs[i].b)) ++wrong; u->dir = f; u->len = n; u->b = b; return 0; }
int usbd_urb_status(struct usbd_urb *u, u32 *s, u32 *l) { *s = u->status; *l = u->got; return !u->status ? 0 : u->status >> 24 == 4 ? 260 : 5; }   /* as libusbdi: a time limit is not in the bits of the other errors */
int usbd_io(struct usbd_urb *u, struct usbd_pipe *p, usbd_done f, void *h, u32 ms)
{
    static const unsigned char allow[16] = { 0x1e }, eject[16] = { 0x1b, 0, 0, 0, 2 };
    unsigned char *e = (void *)p;
    int away = 0;
    if (!f || !ms || ms > 10000) ++wrong;   /* its end must be told, and not after for ever */
    if (u->used) ++wrong;
    mem = u->b; u->used = 1; u->f = f; u->h = h; u->p = p; u->got = u->status = 0; u->fail = u->never = 0;
    __sync_fetch_and_add(&pending, 1);
    if ((u->dir & 3) == URB_DIR_OUT) {
        if (e[2] != 0x02 || u->len != 31 || memcmp(mem, "USBC", 4) || memcmp(mem + 8, "\0\0\0\0\0\0\6", 7)) ++wrong;
        if (how == DEAF || how == SLOW) u->fail = 1;
        else {
            memcpy(&tag, mem + 4, 4); foreign = how == OTHER; u->got = 31;
            if (!memcmp(mem + 15, allow, 16)) ++allows;
            else if (!memcmp(mem + 15, eject, 16)) away = ++ejects > (how == LATE) && how != STAYS && allows >= ejects;
            else ++wrong;
        }
    } else {
        ++reads;
        if (e[2] != 0x81 || (u->dir & 3) != URB_DIR_IN || u->len != 512) ++wrong;
        if ((how == SILENT || how == LEFT) && ejects) { if (how == LEFT) u->never = 1; else u->fail = 1; away = 1; }   /* it is gone before it answers; LEFT: and the read never ends */
        else { u32 t = foreign ? 1 : tag; memset(mem, 0, 13); memcpy(mem, "USBS", 4); memcpy(mem + 4, &t, 4); foreign = 0; u->got = 13; }
    }
    if (!u->never) { pthread_create(&u->t, 0, later, u); pthread_detach(u->t); }
    if (away && !((how == SILENT || how == LEFT) && (u->dir & 3) == URB_DIR_OUT)) fn->removal(0, &disk);
    return 0;
}
static int run(int h) { while (n_mems) free(mems[--n_mems]); how = h; n_urbs = pending = hung = 0; memset(urbs, 0, sizeof urbs); memset(&g_cbw, 0, sizeof g_cbw); memset(&g_csw, 0, sizeof g_csw); ejects = allows = wrong = reads = opened = closed = 0; g_have = g_gone = 0; g_in = g_out = 0; g_dev = 0; return cdmode_switch(); }
static int tidy(void) { return !wrong && !hung && !pending && !connected && !attached && opened == closed; }
int main(void)
{
    disk.path = 0; disk.devno = 3; disk.config = 1; disk.ident.vendor = 0x0bda; disk.ident.device = 0x1a2b; disk.ident.dclass = 8;
    OK(run(NORMAL) == 0 && ejects == 1 && allows == 1 && tidy(), "the disk is ejected with one try");
    OK(run(OTHER) == 0 && ejects == 1 && tidy(), "an answer meant for the NBT's own disk driver comes first: read on");
    OK(run(SILENT) == 0 && ejects == 1 && tidy(), "the disk goes without an answer");
    OK(run(LEFT) == 0 && ejects == 1 && !wrong && !hung && attached == 1, "a read that never ends: we leave without usbd_detach, which would wait for ever"); attached = connected = 0;
    OK(run(LATE) == 0 && ejects == 2 && tidy(), "the first eject does nothing: the second does");
    OK(run(STAYS) == 1 && ejects == 3 && tidy(), "it never goes: three tries, exit code 1");
    OK(run(DEAF) == 1 && !ejects && tidy(), "it takes no commands: exit code 1");
    OK(run(SLOW) == 1 && !ejects && !reads && tidy(), "every command runs into its time limit: that is an error, no answer is read");
    OK(run(BUSY) == 1 && !ejects && tidy(), "the NBT does not let us at it: exit code 1");
    OK(run(ABSENT) == 1 && !opened && tidy(), "no such disk: exit code 1, nothing is touched");
    OK(run(PHONE) == 1 && !opened && tidy(), "another device: it is not touched");
    printf(bad ? "%d BAD\n" : "ALL GOOD\n", bad);
    return bad != 0;
}
