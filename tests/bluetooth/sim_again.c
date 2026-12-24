/* The real btlink.c, "k": a silent Android phone off the car's Bluetooth once and back, with a make-believe clock. The formats are the car's.
 *   self     it comes back by itself 3 s later: the car does not call it
 *   called   it comes only when the car calls its hands-free service, the second time
 *   never    it does not come back: two calls, no more, exit 1, within the 60 s of btlink's own time limit
 *   refused  the NBT refuses to disconnect it: nothing else is done
 *   absent   it is not connected: nothing is sent to it
 *   silent   no answer from the Bluetooth service: exit 3
 * Another phone stays connected all the time and is never touched. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define ME "00:11:22:33:44:55"
static const char *sc; static char ans[900]; static int on = 1, offs, calls, bad, s_err; static unsigned now = 1000, back_at;
int s_open(const char *p, int f, ...) { (void)f; return strcmp(p, "/dev/scp_pss") ? -1 : 50; }
static int is(const char *x) { return !strcmp(sc, x); }
int s_write(int fd, const void *b, unsigned n)
{
    char m[500], w[300]; int id; const char *e = "NONE";
    (void)fd; snprintf(m, sizeof m, "%.*s", (int)n, (const char *)b); ans[0] = 0;
    if (sscanf(m, "CALL NBTWL:%d", &id) != 1) return (int)n;
    if (back_at && now >= back_at) { on = 1; back_at = 0; }
    if (strstr(m, "RadioStatusGet")) {
        snprintf(ans, sizeof ans, "RESP NBTWL:%d BSS_GAP_RadioStatusGet address_list={ '00:99:22:33:44:55'%s } error=BSS_GAP_ERROR_NONE;", id, on ? ", '" ME "'" : ""); return (int)n;
    }
    if (strstr(m, "BSS_GAP_DeviceDisconnect address='" ME "';")) { ++offs; if (is("silent")) return (int)n; if (is("refused")) e = "DEFAULT"; else { on = 0; if (is("self")) back_at = now + 3000; } }
    else {
        snprintf(w, sizeof w, "CALL NBTWL:%d BSS_GAP_ServiceConnect device='PhoneCtrl' instance='Bluephone' address='" ME "' service='HFPGW';", id);
        if (strcmp(m, w)) { bad = 1; printf("WRONG %s\n", m); } else if (on || !offs) bad = 1; else if (++calls == 2 && is("called")) back_at = now + 2000;
    }
    snprintf(ans, sizeof ans, "RESP NBTWL:%d x error=BSS_GAP_ERROR_%s;", id, e); return (int)n;
}
int s_read(int fd, void *b, unsigned n) { (void)fd; (void)n; if (!ans[0]) return -1; strcpy(b, ans); ans[0] = 0; return (int)strlen(b); }
unsigned s_delay(unsigned x) { now += x; return 0; } int *s_errno(void) { return &s_err; }
struct ts; int s_clock(int a, struct ts *t) { (void)a; ((int *)t)[0] = (int)(now / 1000); ((int *)t)[1] = (int)(now % 1000 * 1000000); return 0; }
int b_main(int, char **);
int main(int c, char **a)
{
    char *v[] = { "btlink", ME, "k", 0 }; int r, ok; sc = c > 1 ? a[1] : ""; if (is("absent")) on = 0;
    r = b_main(3, v);
    ok = !bad && now < 51000 && (is("self") ? !r && on && offs == 1 && !calls : is("called") ? !r && on && offs == 1 && calls == 2 : is("never") ? r == 1 && offs == 1 && calls == 2 :
        is("refused") ? r == 1 && offs == 1 && !calls : is("absent") ? r == 1 && !offs && !calls : is("silent") ? r == 3 && offs == 1 && !calls : 0);
    printf("%s %s: exit %d, off %d, called %d, %u s\n", ok ? "  ok " : "BAD ", sc, r, offs, calls, now / 1000); return !ok;
}
