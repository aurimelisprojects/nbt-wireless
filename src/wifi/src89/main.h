/* What ap.c, carlink.c and testnet.c find under the name of rtw88's main.h when they are built for the rtw89 driver (nbtwifi89).
 * ap.c calls the driver through "rtw_ops": here that is ops89.c, which makes rtw89's calls of them. */
#ifndef NBT_MAIN89_H
#define NBT_MAIN89_H
#include "core.h"
#define rtw_dev rtw89_dev
#define rtw_ops nbt89_ops
#define rtw_ra_report rtw89_ra_report
struct nbt89_ops {
    void (*tx)(struct ieee80211_hw *, struct ieee80211_tx_control *, struct sk_buff *);
    int (*add_interface)(struct ieee80211_hw *, struct ieee80211_vif *);
    int (*conf_tx)(struct ieee80211_hw *, struct ieee80211_vif *, unsigned, u16, const struct ieee80211_tx_queue_params *);
    void (*bss_info_changed)(struct ieee80211_hw *, struct ieee80211_vif *, struct ieee80211_bss_conf *, u64);
    int (*start_ap)(struct ieee80211_hw *, struct ieee80211_vif *, struct ieee80211_bss_conf *);
    void (*stop_ap)(struct ieee80211_hw *, struct ieee80211_vif *, struct ieee80211_bss_conf *);
    int (*sta_add)(struct ieee80211_hw *, struct ieee80211_vif *, struct ieee80211_sta *);
    int (*sta_remove)(struct ieee80211_hw *, struct ieee80211_vif *, struct ieee80211_sta *);
    int (*set_key)(struct ieee80211_hw *, enum set_key_cmd, struct ieee80211_vif *, struct ieee80211_sta *, struct ieee80211_key_conf *);
};
extern const struct nbt89_ops nbt89_ops;
extern struct work_struct nbt89_beacon;
/* this chip is told of every block acknowledgement session; on: with the first number and the window */
void nbt89_ba_rx(struct rtw89_dev *d, struct ieee80211_sta *sta, unsigned tid, bool on, u16 ssn, u16 size);
void nbt89_ba_tx(struct rtw89_dev *d, struct ieee80211_sta *sta, bool on, u16 size);
const struct rtw89_ra_report *nbt89_rate(struct ieee80211_sta *sta);
#define BEACON_WORK(d) (&nbt89_beacon)
#define BA_RX(d, sta, tid, on, ssn, size) nbt89_ba_rx(d, sta, tid, on, ssn, size)
#define BA_TX(d, sta, on, size) nbt89_ba_tx(d, sta, on, size)
#define RATE_REPORT(sta) nbt89_rate(sta)
#endif
