/* usbio_qnx.c without USB: "longest" has to be the real time of a transfer, not a pause of the program; and which of the
 * devices on the bus is taken as the Wi-Fi adapter. The make-believe library shows devices as QNX does: through the two functions
 * the program gave to usbd_connect. */
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
static char said[8192];   /* what the program printed */
static int say(const char *f, ...) { va_list a; size_t n = strlen(said); va_start(a, f); vsnprintf(said + n, sizeof said - n, f, a); va_end(a); return fputs(said + n, stdout); }
#define printf say
#include "usbio_qnx.c"
#undef printf
static unsigned wait_us; static struct { struct usbd_urb *u; struct usbd_pipe *p; usbd_done f; void *a; } job; static volatile int have;
#include <pthread.h>
static usbd_funcs *fn; static usbd_ident asked; static usbd_instance bus[8], att, late; static int n_bus, n_att; static volatile unsigned long long late_at;
static usbd_instance dev(unsigned path, unsigned addr, unsigned v, unsigned p, unsigned cls, unsigned iface)
{ usbd_instance d; memset(&d, 0, sizeof d); d.path = path; d.devno = addr; d.generation = 1; d.config = 1; d.iface = iface; d.ident.vendor = v; d.ident.device = p; d.ident.dclass = d.ident.subclass = d.ident.protocol = cls; return d; }
static void plug(usbd_instance d) { fn->insertion(0, &d); } static void unplug(usbd_instance d) { fn->removal(0, &d); }
static void fresh(void) { unsetenv("NBTWIFI_ADAPTER"); g_exact = g_have = g_gone = 0; memset(&g_inst, 0, sizeof g_inst); g_n_seen = 0; said[0] = 0; n_att = n_bus = 0; }
static int count(const char *what) { int n = 0; const char *s = said; while ((s = strstr(s, what)) != 0) { ++n; ++s; } return n; }
static void *usb(void *x) { for (;;) { if (have) { usleep(wait_us); __sync_synchronize(); have = 0; job.f(job.u, job.p, job.a); } if (late_at && now_ms() >= late_at) { late_at = 0; plug(late); } usleep(200); } return 0; }
int sem_init(sem_t*s,int a,unsigned b){return 0;} int sem_post(sem_t*s){return 0;} int sem_timedwait_monotonic(sem_t*s,const struct timespec*t){usleep(1000);return 0;}
int usbd_connect(usbd_connect_parm*a,struct usbd_connection**b){int i;asked=*a->ident;fn=a->funcs;*b=(void*)&fn;for(i=0;i<n_bus;++i)if((asked.vendor==USBD_ANY||asked.vendor==bus[i].ident.vendor)&&(asked.device==USBD_ANY||asked.device==bus[i].ident.device))plug(bus[i]);return 0;} int usbd_disconnect(struct usbd_connection*a){return 0;}
int usbd_attach(struct usbd_connection*a,usbd_instance*b,u32 c,struct usbd_device**d){att=*b;++n_att;*d=(void*)&att;return 0;} int usbd_detach(struct usbd_device*a){return 0;}
void*usbd_parse_descriptors(struct usbd_device*a,struct usbd_desc_node*b,u32 c,int d,struct usbd_desc_node**e){return 0;}
int usbd_open_pipe(struct usbd_device*a,void*b,struct usbd_pipe**c){return 1;} int usbd_close_pipe(struct usbd_pipe*a){return 0;}
struct usbd_urb*usbd_alloc_urb(struct usbd_urb*a){return 0;} int usbd_free_urb(struct usbd_urb*a){return 0;} void*usbd_alloc(u32 a){return 0;} void usbd_free(void*a){}
int usbd_setup_vendor(struct usbd_urb*a,u32 b,u16 c,u16 d,u16 e,u16 f,void*g,u32 h){return 0;} int usbd_setup_bulk(struct usbd_urb*a,u32 b,void*c,u32 d){return 0;}
int usbd_abort_pipe(struct usbd_pipe*a){return 0;} int usbd_select_interface(struct usbd_device*a,u8 b,u8 c){return 0;} void*usbd_interface_descriptor(struct usbd_device*a,u8 b,u8 c,u8 d,struct usbd_desc_node**e){return 0;}
int usbd_io(struct usbd_urb*u,struct usbd_pipe*p,usbd_done f,void*h,u32 t){job.u=u;job.p=p;job.f=f;job.a=h;__sync_synchronize();have=1;return 0;} int usbd_urb_status(struct usbd_urb*a,u32*s,u32*l){*s=0;*l=0;return 0;}
/* the driver's list (rtw88/rtw8821au.c), written once more: a damaged list in the program is noticed */
static const unsigned ours[26][2] = {
    { 0x0bda, 0x0811 }, { 0x0bda, 0x0820 }, { 0x0bda, 0x0821 }, { 0x0bda, 0x8822 }, { 0x0bda, 0x0823 }, { 0x0bda, 0xa811 }, { 0x0411, 0x0242 }, { 0x0411, 0x029b }, { 0x04bb, 0x0953 },
    { 0x056e, 0x4007 }, { 0x056e, 0x400e }, { 0x056e, 0x400f }, { 0x0846, 0x9052 }, { 0x0e66, 0x0023 }, { 0x2001, 0x3314 }, { 0x2001, 0x3318 }, { 0x2019, 0xab32 }, { 0x20f4, 0x804b },
    { 0x2357, 0x011e }, { 0x2357, 0x011f }, { 0x2357, 0x0120 }, { 0x3823, 0x6249 }, { 0x7392, 0xa811 }, { 0x7392, 0xa812 }, { 0x7392, 0xa813 }, { 0x7392, 0xb611 } };
/* ... and the list of rtw88/rtw8812au.c: the other chip */
static const unsigned ours12[34][2] = {
    { 0x0bda, 0x8812 }, { 0x0bda, 0x881a }, { 0x0bda, 0x881b }, { 0x0bda, 0x881c }, { 0x0409, 0x0408 }, { 0x0411, 0x025d }, { 0x04bb, 0x0952 }, { 0x050d, 0x1106 }, { 0x050d, 0x1109 },
    { 0x0586, 0x3426 }, { 0x0789, 0x016e }, { 0x07b8, 0x8812 }, { 0x0846, 0x9051 }, { 0x0b05, 0x17d2 }, { 0x0df6, 0x0074 }, { 0x0e66, 0x0022 }, { 0x1058, 0x0632 }, { 0x13b1, 0x003f },
    { 0x148f, 0x9097 }, { 0x1740, 0x0100 }, { 0x2001, 0x330e }, { 0x2001, 0x3313 }, { 0x2001, 0x3315 }, { 0x2001, 0x3316 }, { 0x2019, 0xab30 }, { 0x20f4, 0x805b }, { 0x2357, 0x0101 },
    { 0x2357, 0x0103 }, { 0x2357, 0x010d }, { 0x2357, 0x010e }, { 0x2357, 0x010f }, { 0x2357, 0x0122 }, { 0x2604, 0x0012 }, { 0x7392, 0xa822 } };
/* ... of rtw88/rtw8822bu.c and of rtw88/rtw8723du.c */
static const unsigned ours22[34][2] = {
    { 0x0bda, 0xb812 }, { 0x0bda, 0xb82c }, { 0x0bda, 0x2102 }, { 0x7392, 0xb822 }, { 0x7392, 0xc822 }, { 0x7392, 0xd822 }, { 0x7392, 0xe822 }, { 0x7392, 0xf822 }, { 0x0bda, 0xb81a },
    { 0x0b05, 0x1841 }, { 0x0b05, 0x184c }, { 0x0b05, 0x19aa }, { 0x0b05, 0x1870 }, { 0x0b05, 0x1874 }, { 0x2001, 0x331e }, { 0x2001, 0x331c }, { 0x2001, 0x331f }, { 0x13b1, 0x0043 },
    { 0x13b1, 0x0045 }, { 0x2357, 0x012d }, { 0x2357, 0x0138 }, { 0x2357, 0x0115 }, { 0x2357, 0x012e }, { 0x2357, 0x0116 }, { 0x2357, 0x0117 }, { 0x0846, 0x9055 }, { 0x0e66, 0x0025 },
    { 0x04ca, 0x8602 }, { 0x20f4, 0x808a }, { 0x20f4, 0x805a }, { 0x056e, 0x4011 }, { 0x2c4e, 0x0107 }, { 0x2c4e, 0x010a }, { 0x2001, 0x3322 } };
static const unsigned ours23[2][2] = {
    { 0x0bda, 0xd723 }, { 0x7392, 0xd611 } };
static const struct { const unsigned (*ids)[2]; int n, chip; const char *name; } chips[4] = {
    { ours, 26, USBIO_8821A, "RTL8821AU" }, { ours12, 34, USBIO_8812A, "RTL8812AU" }, { ours22, 34, USBIO_8822B, "RTL8822BU" }, { ours23, 2, USBIO_8723D, "RTL8723DU" } };
static const struct { unsigned v, p; const char *what; } others[] = {
    { 0x05ac, 0x12a8, "an iPhone" }, { 0x18d1, 0x2d00, "an Android phone in Android Auto" }, { 0x0781, 0x5581, "a USB stick" }, { 0x2357, 0x012f, "TP-Link, the number after an Archer T3U's 012e (in no list)" },
    { 0x0bda, 0x8153, "a wired network adapter by Realtek" }, { 0x2357, 0x0811, "TP-Link with a product number of Realtek" }, { 0x0bda, 0x011e, "Realtek with a product number of TP-Link" },
    { 0x12357, 0x011e, "a longer number that ends as an adapter's" }, { 0, 0, "no numbers" }, { USBD_ANY, USBD_ANY, "a device that tells no numbers" } };
static int is_ours(unsigned v, unsigned p) { int c, i, n = 0; for (c = 0; c < 4; ++c) for (i = 0; i < chips[c].n; ++i) n += chips[c].ids[i][0] == v && chips[c].ids[i][1] == p; return n; }   /* in how many lists */
int main(void)
{
    static unsigned char b[16][TXQ_SIZE], f[100], big[OUT_SIZE + 1], out[OUT_SIZE]; int i, k, c, n, r, bad = 0; pthread_t t; struct usbio_info info; usbd_instance a, phone, stick; unsigned long long t0;
    pthread_create(&t, 0, usb, 0);
    g_n_out = 1; g_out_ep[0] = 5; for (i = 0; i < 16; ++i) { g_txq[i].buf = b[i]; g_txq[i].sem = &g_txq_sem; g_txq[i].done = g_txq[i].counted = 1; }
#define OK(x, ...) do { int r_ = (x); printf("%s ", r_ ? "  ok  " : "BAD   "); printf(__VA_ARGS__); printf("\n"); bad |= !r_; } while (0)
    wait_us = 1000; usbio_out_queue(5, f, 100); usleep(900000); usbio_out_room();
    OK(usbio_tx_longest < 100, "the frame went out in ~1 ms, the program looked after 900 ms: the USB time is %u ms", usbio_tx_longest);
    OK(usbio_tx_seen >= 850 && usbio_tx_seen < 1200, "the pause of the program is shown separately: %u ms", usbio_tx_seen);
    wait_us = 300000; usbio_out_queue(5, f, 100); for (i = 0; i < 450; ++i) { usleep(1000); usbio_out_room(); }
    OK(usbio_tx_longest >= 280 && usbio_tx_longest < 450, "a USB that is really slow (300 ms) is seen: %u ms", usbio_tx_longest); OK(!usbio_tx_bad && usbio_out_room() == 16, "the queue is empty, no errors");
    /* the RTL8822B's firmware goes in blocks of 4096 bytes, one more when that makes a multiple of 512, behind a 48-byte header */
    wait_us = 1000; g_tx.buf = out; g_tx.sem = &g_tx_sem; for (i = 0; i < 4145; ++i) big[i] = (unsigned char)(i * 7);
    OK(usbio_out(5, big, 4096 + 1 + 48) == 4096 + 1 + 48 && !memcmp(out, big, 4145), "a block of the RTL8822B's firmware (4145 bytes) goes out whole in one waiting write");
    OK(usbio_out(5, big, OUT_SIZE + 1) == -1, "more than a waiting write holds (%d bytes) is refused, not cut", OUT_SIZE);

    /* ---- which device is the adapter */
    a = dev(0, 2, 0x2357, 0x011e, 0xff, 0); phone = dev(0, 1, 0x05ac, 0x12a8, 0xff, 0); stick = dev(1, 2, 0x0781, 0x5581, 8, 0);
    fresh(); bus[0] = phone; bus[1] = dev(0, 1, 0x05ac, 0x12a8, 6, 1); bus[2] = stick; bus[3] = a; bus[4] = dev(0, 5, 0x7392, 0xa811, 0xff, 0); n_bus = 5;
    t0 = now_ms(); r = usbio_open(&info); t0 = now_ms() - t0;   /* the make-believe has no descriptors: it ends after the attach */
    OK(asked.vendor == USBD_ANY && asked.device == USBD_ANY && asked.dclass == USBD_ANY && asked.subclass == USBD_ANY && asked.protocol == USBD_ANY, "the program asks for every USB device");
    OK(r == -1 && n_att == 1 && !memcmp(&att, &a, sizeof a) && t0 < 500, "an iPhone, a stick, the adapter, a second adapter: the adapter is attached, as it was shown, at once (%d attach, %04x:%04x at address %u)", n_att, att.ident.vendor, att.ident.device, att.devno);
    OK(count("usb: adapter ") == 1 && count("usb: adapter 2357:011e (bus 0, address 2, configuration 1, interface 0, class ff)\n") == 1, "its USB ID is printed once");
    plug(dev(0, 6, 0x18d1, 0x2d00, 0xff, 0)); plug(dev(0, 7, 0x0bda, 0x0811, 0xff, 0)); plug(a);
    OK(!memcmp(&g_inst, &a, sizeof a) && !g_gone, "what is plugged in later changes nothing, another adapter neither");
    unplug(phone); unplug(stick); unplug(dev(1, 2, 0x2357, 0x011e, 0xff, 0)); unplug(dev(0, 3, 0x2357, 0x011e, 0xff, 0)); unplug(dev(0, 7, 0x0bda, 0x0811, 0xff, 0));
    OK(!g_gone, "the iPhone, the stick (the same address on another bus) and the other adapter are pulled out: ours is not gone");
    unplug(a); OK(g_gone, "ours is pulled out: gone");
    fresh(); unplug(dev(0, 0, 0x05ac, 0x12a8, 0xff, 0)); OK(!g_gone, "a device pulled out before the adapter was found is not ours");
    for (i = n = 0; i < 26; ++i) { usbd_instance d = dev(1, 4, ours[i][0], ours[i][1], 0xff, 0); fresh(); plug(dev(1, 3, 0x05ac, 0x12a8, 0xff, 0)); plug(d); if (g_have && !memcmp(&g_inst, &d, sizeof d)) ++n; else printf("       not taken: %04x:%04x\n", ours[i][0], ours[i][1]); }
    OK(n == 26 && sizeof(g_ids_8821a) / sizeof(*g_ids_8821a) == 26, "each adapter of the driver's list is taken: %d of 26, the program's list has %d", n, (int)(sizeof(g_ids_8821a) / sizeof(*g_ids_8821a)));
    for (i = 0; i < (int)(sizeof others / sizeof *others); ++i) { fresh(); plug(dev(0, 3, others[i].v, others[i].p, 0xff, 0)); OK(!g_have, "not taken: %04x:%04x, %s", others[i].v, others[i].p, others[i].what); }
    for (i = n = r = 0; i < 26; ++i) for (k = 0; k < 26; ++k) if (!is_ours(ours[i][0], ours[k][1])) { fresh(); plug(dev(0, 3, ours[i][0], ours[k][1], 0xff, 0)); ++n; r += g_have; }
    OK(n > 500 && !r, "not taken: a vendor of the list with another vendor's product, %d pairs (%d taken)", n, r);
    fresh(); plug(dev(0, 3, 0x0bda, 0x0823, 0xe0, 0)); plug(dev(0, 3, 0x0bda, 0x0823, 0xe0, 1)); plug(dev(0, 3, 0x0bda, 0x0823, 0xff, 2));
    OK(g_have && g_inst.iface == 2 && g_inst.ident.device == 0x0823, "an adapter with Bluetooth too, shown once for each interface: the Wi-Fi interface is taken (%u)", g_inst.iface);
    fresh(); late = a; late_at = now_ms() + 400; t0 = now_ms(); r = usbio_open(&info); t0 = now_ms() - t0;
    OK(r == -1 && n_att == 1 && !memcmp(&att, &a, sizeof a) && t0 >= 350 && t0 < 1000, "plugged in 0.4 s after the start: found then (%u ms)", (unsigned)t0);
    fresh(); bus[0] = phone; bus[1] = stick; bus[2] = dev(0, 4, 0x2357, 0x012f, 0xff, 0); n_bus = 3; t0 = now_ms(); r = usbio_open(&info); t0 = now_ms() - t0;
    OK(r == -1 && !n_att && !g_have && t0 >= 2900 && t0 < 4500, "an iPhone, a stick and a TP-Link adapter of no list: nothing is attached, the program gives up after 3 s (%u ms)", (unsigned)t0);
    OK(count("usb: adapter not plugged in") == 1 && !count("usb: adapter 2") && count("devices shown: 05ac:12a8 0781:5581 2357:012f\n") == 1, "it says so, and what it saw instead");
    /* ---- the controller names the adapter: the library is asked for that one only, as before there was a list */
    fresh(); setenv("NBTWIFI_ADAPTER", "2357:011e", 1); bus[0] = phone; bus[1] = stick; bus[2] = dev(0, 5, 0x7392, 0xa811, 0xff, 0); bus[3] = a; n_bus = 4; r = usbio_open(&info);
    OK(asked.vendor == 0x2357 && asked.device == 0x011e && asked.dclass == USBD_ANY && asked.subclass == USBD_ANY && asked.protocol == USBD_ANY, "named 2357:011e: the program asks for 2357:011e only (%x:%x)", asked.vendor, asked.device);
    OK(r == -1 && n_att == 1 && !memcmp(&att, &a, sizeof a) && !g_n_seen && count("usb: adapter 2357:011e (") == 1, "... and attaches it; the other adapter beside it is not looked at");
    fresh(); g_exact = 1; a.ident.vendor = a.ident.device = a.ident.dclass = USBD_ANY; plug(a);
    OK(g_have, "... also when the library, asked for one adapter, tells no numbers of it"); a = dev(0, 2, 0x2357, 0x011e, 0xff, 0);
    for (i = n = 0; i < 26; ++i) { char id[16]; usbd_instance d = dev(1, 4, ours[i][0], ours[i][1], 0xff, 0); snprintf(id, sizeof id, "%04x:%04x", ours[i][0], ours[i][1]);
        fresh(); setenv("NBTWIFI_ADAPTER", id, 1); bus[0] = phone; bus[1] = d; bus[2] = (i == 18 ? dev(0, 5, 0x7392, 0xa811, 0xff, 0) : a); n_bus = 3; usbio_open(&info);
        if (asked.vendor == ours[i][0] && asked.device == ours[i][1] && n_att == 1 && !memcmp(&att, &d, sizeof d)) ++n; else printf("       named and not taken: %s\n", id); }
    OK(n == 26, "each adapter of the list, named: asked for alone and attached, %d of 26", n);
    /* ---- the other chips: the USB ID says which driver is used */
    for (k = 0; k < 2; ++k) for (c = 0; c < 4; ++c) {   /* k = 0: not named, 1: named by the controller */
        for (i = n = 0; i < chips[c].n; ++i) { const unsigned *o = chips[c].ids[i]; char id[16]; usbd_instance d = dev(1, 4, o[0], o[1], 0xff, 0); snprintf(id, sizeof id, "%04x:%04x", o[0], o[1]);
            fresh(); if (k) setenv("NBTWIFI_ADAPTER", id, 1); bus[0] = phone; bus[1] = stick; bus[2] = d; n_bus = 3; info.chip = -1; usbio_open(&info);
            if (n_att == 1 && !memcmp(&att, &d, sizeof d) && info.vendor == o[0] && info.device == o[1] && info.chip == chips[c].chip && (!k || (asked.vendor == o[0] && asked.device == o[1]))) ++n;
            else printf("       wrong: %s, chip %d\n", id, info.chip); }
        OK(n == chips[c].n, "%s: the %d adapters with the %s get its driver (%d)", k ? "named" : "not named", chips[c].n, chips[c].name, n); }
    OK(sizeof(g_ids_8821a) / sizeof(*g_ids_8821a) == 26 && sizeof(g_ids_8812a) / sizeof(*g_ids_8812a) == 34 && sizeof(g_ids_8822b) / sizeof(*g_ids_8822b) == 34 && sizeof(g_ids_8723d) / sizeof(*g_ids_8723d) == 2,
       "the program's four lists have 26, 34, 34 and 2 adapters");
    fresh(); g_exact = 0; for (c = n = r = 0; c < 4; ++c) for (i = 0; i < chips[c].n; ++i) { ++r; n += is_ours(chips[c].ids[i][0], chips[c].ids[i][1]) == 1 && listed(chips[c].ids[i][0], chips[c].ids[i][1]) == chips[c].chip; }
    OK(n == r && r == 96, "no USB ID is in two lists (%d of %d are in one)", n, r);
    /* the RTL8723DU has Bluetooth in the same chip: interfaces of class e0 beside the Wi-Fi one, as with 0bda:0823 above */
    for (k = 0; k < 2; ++k) { fresh(); if (k) setenv("NBTWIFI_ADAPTER", "0bda:d723", 1);
        bus[0] = phone; bus[1] = dev(0, 3, 0x0bda, 0xd723, 0xe0, 0); bus[2] = dev(0, 3, 0x0bda, 0xd723, 0xe0, 1); bus[3] = dev(0, 3, 0x0bda, 0xd723, 0xff, 2); n_bus = 4; info.chip = -1; usbio_open(&info);
        OK(n_att == 1 && att.iface == 2 && att.ident.dclass == 0xff && info.chip == USBIO_8723D, "%s: an RTL8723DU, shown once for each interface: its Wi-Fi interface is attached (%u), not a Bluetooth one", k ? "named" : "not named", att.iface); }
    { static const char *no[] = { "2357:012f", "05ac:12a8", "2357:0811", "2357:011E", "2357:011e ", "2357011e", "2357:011", "", "0x2357:0x011e" };
      for (i = 0; i < (int)(sizeof no / sizeof *no); ++i) { fresh(); setenv("NBTWIFI_ADAPTER", no[i], 1); bus[0] = phone; bus[1] = a; n_bus = 2; r = usbio_open(&info);
        OK(asked.vendor == USBD_ANY && asked.device == USBD_ANY && n_att == 1 && !memcmp(&att, &a, sizeof a) && count("is not an adapter of the list") == 1, "named \"%s\", which is not in the list: said so, every device is looked at and the adapter found", no[i]); } }
    printf(bad ? "ERRORS\n" : "ALL GOOD\n"); return bad;
}
