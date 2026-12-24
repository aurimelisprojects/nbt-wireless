/* The real aabt.c with a make-believe Bluetooth service of the NBT and a make-believe clock: the renewal of Android Auto's registration.
 * A read with nothing to give ends when the alarm is due (its handler is called, then "Bad file descriptor" as in the car, or EINTR), or
 * gives the next thing the phone does; when nothing more can happen, aabt is stopped (TERM) and must give the NBT's IAP back.
 *   renew       the phone asks only after the service was registered anew twice: it is accepted then, and nothing is renewed after that
 *   eintr       the same, the alarm ends the read with EINTR
 *   off         NBTAA_RENEW=0: nothing is ever renewed
 *   busy        the NBT refuses the first deregistration (a request is there): the service is left as it is, no registration is sent
 *   fails       after the deregistration the NBT refuses Android Auto's registration for good: aabt ends by itself, the NBT's IAP is back
 *   asking      the phone asks every 5 s and the NBT rejects it first: nothing is renewed until 35 s after its last question
 *   limit       the phone never asks: 20 renewals, the first after 6 s, then 35 s apart, no more
 *   end         the program's time limit (30 s) comes between two renewals: one renewal, then the end at that time
 *   open        the phone was accepted and left, the NBT never reports the channel closed: nothing is renewed (it would get stuck, car 2026-12-20)
 *   after       the phone was accepted and left, the NBT reports the channel closed: renewed 35 s later (not 6), the phone asks and is accepted again
 *   gone        the car's Bluetooth forgot the registration: the deregistration finds nothing, the service is registered again
 *   meanwhile   the phone asks while the renewal waits for its answer: said in the log, and its next question is accepted
 *   other       another phone asks every 5 s (nobody answers it): nothing is renewed until 35 s after its last question
 *   again       the phone asks only after the 20th renewal, is accepted and leaves: the count starts anew, renewed and accepted again
 *   session     the phone is accepted, says on its channel that it joined the Wi-Fi and closes it: its session runs, nothing is renewed
 *   nowifi      the phone is accepted, but says it did not get on the Wi-Fi: renewed again 35 s later, it asks and is accepted again
 *   resumes     as session, 40 s later the phone asks again and the NBT rejects it first: renewed again from 35 s after that question
 * In the last three the channel's process of aabt really runs (a fork) and talks to a make-believe /dev/IAP1.
 * sim_renew <scenario> */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <setjmp.h>
#define NBT_IAP "00000000-DECA-FADE-DECA-DEAFDECACAFE"
#define AA "4de17a00-52cb-11e6-bdf4-0800200c9a66"
#define REQ "EVNT NAME=BSS_GAP_SERVICE_REQUEST address=\\'00:11:22:33:44:55\\' service=\\'IAP\\'"
#define REQ_OTHER "EVNT NAME=BSS_GAP_SERVICE_REQUEST address=\\'00:99:22:33:44:55\\' service=\\'IAP\\'"
#define CLOSED "EVNT NAME=BSS_GAP_SERVICE_DISCONNECTED device=\\'BtCtrl\\' instance=\\'IAP1\\'"
#define LEFT "EVNT NBTWA NAME=MonitorMsg msg='EVNT SGBluetoothGap_BSS_GAP NAME=BSS_GAP_DEVICE_LIST_CHANGED name_list={ \\'Phone One\\', \\'A\\' } " \
    "address_list={ \\'00:99:22:33:44:55\\', \\'00:11:22:33:44:55\\' } connection_list={ BSS_GAP_CONNECTION_SERVICE_CONNECTED, BSS_GAP_CONNECTION_NOT_IN_RANGE };';"

/* the scenario */
static int accept_ = 1, eintr, refuse_dereg, refuse_reg, forget, no_report, leaves, meanwhile, other, kid_mode, reask, accept_max = 99, ask_at[2] = { -1, -1 }, asks_left; static const char *env = "35", *secs = "86400";
/* the NBT: its service entry, the phone's channel, what waits to be read */
static int have, conn, closed_due, inject; static char type[8], reg[64], con[64], ans[900];
/* the clock, the alarm, the phone's next steps (0 = none) */
static unsigned now = 1000, alarm_at, req_at, leave_at;
/* what happened */
static int kid, kstep, mark_n = -1; static unsigned mark_t, mark_next; static void (*on18)(int);
static int renew_n, rereg_n, reg_aa, renew_open, stray, connects, accepts, reqs, ended, in14, s_err; static unsigned first_renew, last_renew, last_req, gap_min = ~0u, gap_max, end_at;
static jmp_buf out_; static void (*on14)(int), (*on15)(int);

static void set(const char *t, const char *r, const char *c) { have = 1; strcpy(type, t); strcpy(reg, r); strcpy(con, c); }
static void field(const char *m, const char *n, char *o) { const char *p = strstr(m, n); *o = 0; if (p) { p += strlen(n); while (*p && *p != '\'') *o++ = *p++; *o = 0; } }
int s_open(const char *p, int f, ...) { (void)f; return !strcmp(p, "/dev/scp_pss") ? 50 : kid_mode && !strcmp(p, "/dev/IAP1") ? 51 : -1; }
int s_write(int fd, const void *b, unsigned n)
{
    char m[700], r[64], c[64]; int id, ours = !ended && !in14; const char *e = "BSS_GAP_ERROR_NONE";
    if (fd == 51) return (int)n;   /* the channel's process to the phone */
    snprintf(m, sizeof m, "%.*s", (int)n, (const char *)b); ans[0] = 0;
    if (sscanf(m, "CALL NBTWA:%d", &id) != 1) return (int)n;
    if (strstr(m, "SppUuidDeregister name='IAP'")) {
        if (ours && reg_aa && forget) { forget = 0; have = 0; }
        if (ours && have && !strcmp(reg, AA)) {   /* a renewal: Android Auto's registration taken out while aabt runs on */
            if (renew_n++) { unsigned d = now - last_renew; if (d < gap_min) gap_min = d; if (d > gap_max) gap_max = d; } else first_renew = now;
            last_renew = now; if (conn) renew_open = 1; if (mark_n >= 0 && !mark_next) mark_next = now;
            if (meanwhile) { meanwhile = 0; inject = 1; req_at = now + 5000; }
        }
        if (!have) e = "BSS_GAP_ERROR_INVALID_PARAM"; else if (ours && reg_aa && refuse_dereg > 0) { --refuse_dereg; e = "BSS_GAP_ERROR_DEFAULT"; } else have = 0;
    } else if (strstr(m, "SppUuidRegister name='IAP'")) {
        int b_ = strstr(m, "type=DevB;") != 0, a_ = strstr(m, "type=DevA;") != 0; field(m, "uuidReg='", r); field(m, "uuidCon='", c);
        if (have && ours) ++stray;   /* a registration while the entry is there */
        if (have || (refuse_reg && reg_aa && strstr(m, AA))) e = "BSS_GAP_ERROR_DEFAULT";
        else if (a_ == b_ || (b_ && (strlen(r) != 36 || *c)) || (a_ && ((*r && strlen(r) != 36) || strlen(c) != 36))) e = "BSS_GAP_ERROR_INVALID_PARAM";
        else { set(b_ ? "DevB" : "DevA", r, c);
            if (!strcmp(r, AA) && reg_aa++) { int i; ++rereg_n; for (i = 0; i < 2; ++i) if (ask_at[i] == rereg_n) { req_at = now + 500; asks_left = 1; } } }
    } else if (strstr(m, "ServiceConnect")) { ++connects; if (accept_ && accepts < accept_max) { ++accepts; conn = 1; kid = kid_mode; if (leaves) { --leaves; leave_at = now + 5000; } if (reask) { reask = 0; req_at = now + 40000; } } else e = "BSS_GAP_ERROR_DEFAULT"; }
    else if (strstr(m, "ServiceDisconnect")) { if (conn && !no_report) closed_due = 1; }
    snprintf(ans, sizeof ans, "RESP NBTWA:%d x error=%s;", id, e); return (int)n;
}
static int give(void *b, const char *s) { strcpy(b, s); return (int)strlen(s); }
int s_read(int fd, void *b, unsigned n)
{
    unsigned ev; (void)n;
    if (fd == 51) {   /* the phone on its channel: WifiInfoRequest, WifiStartResponse 0, WifiConnectStatus 0 (joined) or 1, then it closes */
        static const unsigned char q[3][6] = { { 0, 0, 0, 2 }, { 0, 2, 0, 7, 0x18, 0 }, { 0, 2, 0, 6, 8, 0 } }; int k = kstep++, l = k ? 6 : 4;
        if (k > 2) return 0;
        memcpy(b, q[k], (size_t)l); if (k == 2 && kid_mode == 2) ((unsigned char *)b)[5] = 1; return l;
    }
    if (inject) { inject = 0; ++reqs; return give(b, REQ); }   /* before the answer the call waits for */
    if (ans[0]) { n = (unsigned)give(b, ans); ans[0] = 0; return (int)n; }
    if (kid && on18) { kid = 0; on18(18); s_err = 4; return -1; }   /* the channel's process ended: SIGCHLD, as a signal ends the read */
    if (closed_due) { closed_due = 0; conn = 0; return give(b, CLOSED); }
    ev = req_at && (!leave_at || req_at <= leave_at) ? req_at : leave_at;
    if (alarm_at && alarm_at - now <= 3600000 && (!ev || alarm_at <= ev)) {   /* a later one is the program's time limit of a day */
        void (*h)(int) = on14; now = alarm_at; alarm_at = 0;
        if (h) { in14 = 1; h(14); in14 = 0; }
        s_err = eintr ? 4 : 9; return -1;
    }
    if (ev) {
        if (now < ev) now = ev;
        if (ev == leave_at) { leave_at = 0; return give(b, LEFT); }
        if (accepts && mark_n < 0 && kid_mode == 1) { mark_n = renew_n; mark_t = now; }
        ++reqs; last_req = now; req_at = asks_left > 1 ? now + 5000 : 0; if (asks_left) --asks_left; return give(b, other ? REQ_OTHER : REQ);
    }
    if (ended++) { puts("STUCK"); exit(98); }
    if (on15) on15(15);
    puts("STUCK"); exit(98);
}
void (*s_signal(int s, void (*f)(int)))(int) { void (*o)(int) = 0; if (s == 14) { o = on14; on14 = f; } else if (s == 15) { o = on15; on15 = f; } else if (s == 18) { o = on18; on18 = f; } return o; }
unsigned s_alarm(unsigned x) { unsigned r = alarm_at > now ? (alarm_at - now + 999) / 1000 : alarm_at ? 1 : 0; alarm_at = x ? now + x * 1000 : 0; return r; }
unsigned s_delay(unsigned x) { now += x; return 0; }
int *s_errno(void) { return &s_err; } void s_exit(int c) { end_at = now; longjmp(out_, c + 1); }
struct ts; int s_clock(int a, struct ts *t) { (void)a; ((int *)t)[0] = (int)(now / 1000); ((int *)t)[1] = (int)(now % 1000 * 1000000); return 0; }
char *s_getenv(const char *x) { return !strcmp(x, "NBTWIFI_PASS") ? "made-up-password" : !strcmp(x, "NBTAA_RENEW") ? (char *)env : 0; }
int b_main(int, char **);
int main(int c, char **a)
{
    char *v[] = { "aabt", 0, "00:11:22:33:44:55", "NBT", "66:77:88:99:aa:bb", 0 }; const char *s = c > 1 ? a[1] : ""; int r, ok, back, self;
    set("DevA", "", NBT_IAP);
    if (!strcmp(s, "renew")) ask_at[0] = 2;
    else if (!strcmp(s, "eintr")) { ask_at[0] = 2; eintr = 1; }
    else if (!strcmp(s, "off")) env = "0";
    else if (!strcmp(s, "busy")) { refuse_dereg = 1; ask_at[0] = 1; }
    else if (!strcmp(s, "fails")) refuse_reg = 1;
    else if (!strcmp(s, "asking")) { accept_ = 0; req_at = 6000; asks_left = 6; }
    else if (!strcmp(s, "limit")) ;
    else if (!strcmp(s, "end")) secs = "30";
    else if (!strcmp(s, "open")) { ask_at[0] = 1; leaves = 1; no_report = 1; }
    else if (!strcmp(s, "after")) { ask_at[0] = 1; ask_at[1] = 2; leaves = 1; }
    else if (!strcmp(s, "gone")) { forget = 1; ask_at[0] = 1; }
    else if (!strcmp(s, "meanwhile")) meanwhile = 1;
    else if (!strcmp(s, "other")) { other = 1; req_at = 6000; asks_left = 6; }
    else if (!strcmp(s, "again")) { ask_at[0] = 20; ask_at[1] = 21; leaves = 1; }
    else if (!strcmp(s, "session")) { ask_at[0] = 1; kid_mode = 1; }
    else if (!strcmp(s, "nowifi")) { ask_at[0] = 1; ask_at[1] = 2; kid_mode = 2; }
    else if (!strcmp(s, "resumes")) { ask_at[0] = 1; kid_mode = 1; reask = 1; accept_max = 1; }
    else { puts("BAD  no such scenario"); return 2; }
    v[1] = (char *)secs;
    if (!(r = setjmp(out_))) b_main(5, v);
    back = have && !strcmp(type, "DevA") && !*reg && !strcmp(con, NBT_IAP); self = !ended;   /* self: aabt ended without being stopped */
#define ONCE (renew_n == 2 && rereg_n == 2 && accepts == 1 && connects == 1 && !self && EARLY)
#define EARLY (first_renew >= 7000 && first_renew < 9000)   /* 6 s after the start at 1000 */
    ok = back && r == 1 && !renew_open && (
        !strcmp(s, "renew") || !strcmp(s, "eintr") ? ONCE && gap_min >= 35000 && gap_max < 37000 :
        !strcmp(s, "off") ? !renew_n && reg_aa == 1 && !self :
        !strcmp(s, "busy") ? renew_n == 2 && EARLY && gap_min >= 35000 && rereg_n == 1 && reg_aa == 2 && !stray && accepts == 1 && !self :
        !strcmp(s, "fails") ? renew_n == 1 && !rereg_n && self :
        !strcmp(s, "asking") ? reqs == 6 && connects == 6 && !accepts && renew_n == 20 && first_renew >= last_req + 35000 && first_renew < last_req + 37000 && !self :
        !strcmp(s, "limit") ? renew_n == 20 && rereg_n == 20 && EARLY && gap_min >= 35000 && gap_max < 37000 && !self :
        !strcmp(s, "end") ? renew_n == 1 && EARLY && self && end_at >= 30000 && end_at < 33000 :
        !strcmp(s, "open") ? renew_n == 1 && accepts == 1 && !self :
        !strcmp(s, "after") ? renew_n == 2 && gap_min >= 35000 && rereg_n == 2 && accepts == 2 && !self :
        !strcmp(s, "gone") ? !renew_n && rereg_n == 1 && reg_aa == 2 && accepts == 1 && !self :
        !strcmp(s, "other") ? reqs == 6 && !connects && renew_n == 20 && first_renew >= last_req + 35000 && first_renew < last_req + 37000 && !self :
        !strcmp(s, "again") ? renew_n == 21 && rereg_n == 21 && accepts == 2 && !self :
        !strcmp(s, "session") ? renew_n == 1 && accepts == 1 && !self :
        !strcmp(s, "nowifi") ? renew_n == 22 && gap_min >= 35000 && accepts == 2 && !self :
        !strcmp(s, "resumes") ? mark_n == 1 && renew_n == 21 && accepts == 1 && connects == 2 && mark_next >= mark_t + 35000 && mark_next < mark_t + 37000 && !self :
        /* meanwhile */ renew_n == 1 && reqs == 2 && accepts == 1 && connects == 1 && !self);
    printf("%s %s: %d renewals (%d registered anew), first after %u s, %u-%u s apart, %d of %d questions accepted, IAP %s uuidCon='%s', %s at %u s\n",
        ok ? "  ok " : "BAD ", s, renew_n, rereg_n, first_renew / 1000, renew_n > 1 ? gap_min / 1000 : 0, gap_max / 1000, accepts, reqs, have ? type : "none", con,
        self ? "ended by itself" : "stopped", end_at / 1000);
    return !ok;
}
