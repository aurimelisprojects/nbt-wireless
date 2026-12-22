/* Between ap.c, which was written for the rtw88 driver, and rtw89: what mac80211 would do in Linux around the same calls. */
#include "main.h"
#include "debug.h"

_Static_assert(sizeof(struct rtw89_vif) + sizeof(struct rtw89_vif_link) <= sizeof(((struct ieee80211_vif *)0)->drv_priv), "vif size");
_Static_assert(sizeof(struct rtw89_sta) + sizeof(struct rtw89_sta_link) <= sizeof(((struct ieee80211_sta *)0)->drv_priv), "sta size");
_Static_assert(sizeof(struct rtw89_txq) <= sizeof(((struct ieee80211_txq *)0)->drv_priv), "txq size");
_Static_assert(sizeof(struct ieee80211_rx_status) <= sizeof(((struct sk_buff *)0)->cb), "rx status size");

#define OPS(hw) (((struct rtw89_dev *)(hw)->priv)->ops)
#define N_STA 4   /* ap.c: MAX_STA; its aid is 1 to 4 */
static struct ieee80211_vif *g_vif;
static struct ieee80211_txq g_txq[N_STA][ARRAY_SIZE(((struct ieee80211_sta *)0)->txq)];
static u8 g_rx_ba[N_STA], g_tx_ba[N_STA];   /* open sessions, one bit for each TID */

static void beacon(struct work_struct *w)
{
    struct rtw89_dev *d;
    if (!g_vif) return;
    d = vif_to_rtwvif(g_vif)->rtwdev;
    d->ops->link_info_changed(d->hw, g_vif, &g_vif->bss_conf, BSS_CHANGED_BEACON);
}
struct work_struct nbt89_beacon = { .func = beacon };

static void tx(struct ieee80211_hw *hw, struct ieee80211_tx_control *c, struct sk_buff *skb) { OPS(hw)->tx(hw, c, skb); }
static int add_interface(struct ieee80211_hw *hw, struct ieee80211_vif *vif)
{
    unsigned want = FIF_PROBE_REQ;
    struct ieee80211_bss_conf *b = &vif->bss_conf;
    int r;
    memcpy(b->addr, vif->addr, 6);
    b->vif = vif; b->link_id = 0; b->chanreq.oper = hw->conf.chandef;
    vif->link_conf[0] = b;
    r = OPS(hw)->add_interface(hw, vif);
    if (r) return r;
    g_vif = vif;
    OPS(hw)->configure_filter(hw, FIF_PROBE_REQ, &want, 0);   /* phones that look for us */
    return 0;
}
static int conf_tx(struct ieee80211_hw *hw, struct ieee80211_vif *v, unsigned link, u16 ac, const struct ieee80211_tx_queue_params *p) { return OPS(hw)->conf_tx(hw, v, link, ac, p); }
static void changed(struct ieee80211_hw *hw, struct ieee80211_vif *v, struct ieee80211_bss_conf *b, u64 what) { OPS(hw)->link_info_changed(hw, v, b, what); }
static int start_ap(struct ieee80211_hw *hw, struct ieee80211_vif *v, struct ieee80211_bss_conf *b) { return OPS(hw)->start_ap(hw, v, b); }
static void stop_ap(struct ieee80211_hw *hw, struct ieee80211_vif *v, struct ieee80211_bss_conf *b)
{
    compat_cancel(&nbt89_beacon);
    g_vif = NULL;
    OPS(hw)->stop_ap(hw, v, b);
    OPS(hw)->remove_interface(hw, v);
}

static int state(struct ieee80211_hw *hw, struct ieee80211_vif *v, struct ieee80211_sta *s, enum ieee80211_sta_state from, enum ieee80211_sta_state to)
{ return OPS(hw)->sta_state(hw, v, s, from, to); }
static int sta_add(struct ieee80211_hw *hw, struct ieee80211_vif *v, struct ieee80211_sta *s)
{
    unsigned i, k = s->aid - 1u;
    int r;
    if (k >= N_STA) return -EINVAL;
    memcpy(s->deflink.addr, s->addr, 6);
    s->deflink.sta = s; s->deflink.link_id = 0; s->deflink.smps_mode = IEEE80211_SMPS_OFF;
    s->link[0] = &s->deflink;
    memset(g_txq[k], 0, sizeof(g_txq[k]));
    for (i = 0; i < ARRAY_SIZE(s->txq); ++i) { s->txq[i] = &g_txq[k][i]; s->txq[i]->vif = v; s->txq[i]->sta = s; s->txq[i]->tid = (u8)i; }
    g_rx_ba[k] = g_tx_ba[k] = 0;
    r = state(hw, v, s, IEEE80211_STA_NOTEXIST, IEEE80211_STA_NONE);
    if (r) return r;
    r = state(hw, v, s, IEEE80211_STA_NONE, IEEE80211_STA_AUTH);
    if (!r) r = state(hw, v, s, IEEE80211_STA_AUTH, IEEE80211_STA_ASSOC);
    if (r) { state(hw, v, s, IEEE80211_STA_AUTH, IEEE80211_STA_NONE); state(hw, v, s, IEEE80211_STA_NONE, IEEE80211_STA_NOTEXIST); }
    return r;
}
static int sta_remove(struct ieee80211_hw *hw, struct ieee80211_vif *v, struct ieee80211_sta *s)
{
    unsigned t;
    for (t = 0; t < 8; ++t) nbt89_ba_rx(hw->priv, s, t, false, 0, 0);
    nbt89_ba_tx(hw->priv, s, false, 0);
    state(hw, v, s, IEEE80211_STA_ASSOC, IEEE80211_STA_AUTH);
    state(hw, v, s, IEEE80211_STA_AUTH, IEEE80211_STA_NONE);
    return state(hw, v, s, IEEE80211_STA_NONE, IEEE80211_STA_NOTEXIST);
}
static int set_key(struct ieee80211_hw *hw, enum set_key_cmd c, struct ieee80211_vif *v, struct ieee80211_sta *s, struct ieee80211_key_conf *k)
{
    k->icv_len = k->iv_len = 8;   /* CCMP */
    k->link_id = -1;
    return OPS(hw)->set_key(hw, c, v, s, k);
}

static void ampdu(struct rtw89_dev *d, struct ieee80211_sta *s, enum ieee80211_ampdu_mlme_action a, unsigned tid, u16 ssn, u16 size)
{
    struct ieee80211_ampdu_params p = { .action = a, .sta = s, .tid = (u16)tid, .ssn = ssn, .buf_size = size };
    if (g_vif) d->ops->ampdu_action(d->hw, g_vif, &p);
}
void nbt89_ba_rx(struct rtw89_dev *d, struct ieee80211_sta *s, unsigned tid, bool on, u16 ssn, u16 size)
{
    u8 *m = &g_rx_ba[s->aid - 1u], bit = (u8)(1u << tid);
    if (*m & bit) ampdu(d, s, IEEE80211_AMPDU_RX_STOP, tid, 0, 0);   /* also before a new one takes its place */
    *m &= (u8)~bit;
    if (on) { ampdu(d, s, IEEE80211_AMPDU_RX_START, tid, ssn, size); *m |= bit; }
}
void nbt89_ba_tx(struct rtw89_dev *d, struct ieee80211_sta *s, bool on, u16 size)
{
    u8 *m = &g_tx_ba[s->aid - 1u];
    if (on == !!*m) return;
    ampdu(d, s, on ? IEEE80211_AMPDU_TX_OPERATIONAL : IEEE80211_AMPDU_TX_STOP_FLUSH, 0, 0, size && size < 64 ? size : 64);
    *m = on;
}
const struct rtw89_ra_report *nbt89_rate(struct ieee80211_sta *s)
{
    static const struct rtw89_ra_report none;
    struct rtw89_sta_link *l = sta_to_rtwsta(s)->links[0];
    return l ? &l->ra_report : &none;
}
const struct nbt89_ops nbt89_ops = { tx, add_interface, conf_tx, changed, start_ap, stop_ap, sta_add, sta_remove, set_key };
