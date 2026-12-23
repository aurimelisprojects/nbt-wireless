/* The real btlink.c: "r" registers the iPhone's service exactly as Connectivity does, and "c" opens its channel also when the NBT lists the
 * iPhone's service by its number (the phone connected before the service was registered). The format of the answers is the car's.
 * sim_reg <answer to the registration: NONE|DEFAULT|INVALID_PARAM|silent>    or    sim_reg <name|number|NUMBER|absent> c */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static const char *sc; static char ans[900]; static int open_, asked, bad;
int s_open(const char *p, int f, ...) { (void)f; return strcmp(p, "/dev/scp_pss") ? -1 : 50; }
int s_write(int fd, const void *b, unsigned n)
{
    char m[500]; int id; const char *e = "NONE", *s;
    (void)fd; snprintf(m, sizeof m, "%.*s", (int)n, (const char *)b); ans[0] = 0;
    if (sscanf(m, "CALL NBTWL:%d", &id) != 1) return (int)n;
    if (strstr(m, "SppUuidRegister")) {
        ++asked; e = sc;
        if (!strstr(m, " BSS_GAP_SppUuidRegister name='IAP' uuidReg='' uuidCon='00000000-DECA-FADE-DECA-DEAFDECACAFE' type=DevA;")) { bad = 1; printf("WRONG %s\n", m); }
        if (!strcmp(sc, "silent")) return (int)n;
    } else if (strstr(m, "ServiceListGet")) {
        s = !strcmp(sc, "name") ? "'IAP'" : !strcmp(sc, "number") ? "'00000000-deca-fade-deca-deafdecacafe'" : !strcmp(sc, "NUMBER") ? "'00000000-DECA-FADE-DECA-DEAFDECACAFE'" : "'SDP'";
        snprintf(ans, sizeof ans, "RESP NBTWL:%d BSS_GAP_ServiceListGet service_list={ 'AVRCP', %s, 'DID' } connection_state_list={ BSS_GAP_CONNECTED, BSS_GAP_%s, BSS_GAP_NOT_CONNECTED } error=BSS_GAP_ERROR_NONE;", id, s, open_ ? "CONNECTED" : "NOT_CONNECTED");
        return (int)n;
    } else if (strstr(m, "ServiceDisconnect")) open_ = 0;
    else if (strstr(m, "ServiceConnect")) open_ = 1;
    snprintf(ans, sizeof ans, "RESP NBTWL:%d x error=BSS_GAP_ERROR_%s;", id, e); return (int)n;
}
int s_read(int fd, void *b, unsigned n) { (void)fd; (void)n; if (!ans[0]) return -1; strcpy(b, ans); return (int)strlen(ans); }
unsigned s_delay(unsigned x) { (void)x; return 0; }
static int s_err; int *s_errno(void) { return &s_err; }
int b_main(int, char **);
int main(int c, char **a)
{ char *v[] = { "btlink", "00:11:22:33:44:55", c > 2 ? a[2] : "r", 0 }; int r; sc = a[1]; r = b_main(3, v); if (c < 3 && asked != 1) bad = 1; return bad ? 99 : r; }
