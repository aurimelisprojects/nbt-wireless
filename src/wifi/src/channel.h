/* Which channel the access point really uses. */
#ifndef CHANNEL_H
#define CHANNEL_H
/* asked: the channel the controller gave. An adapter that has no radio for that channel's band (the driver's list of bands, as
 * rtw_register_hw() filled it from the chip) gets channel 6 instead of a 5 GHz one, channel 36 instead of a 2.4 GHz one. Whatever
 * else is asked stays: a channel the band does not have fails later, as it always did. */
static inline int channel_for(const struct wiphy *w, int asked)
{
    bool five = asked > 14;
    if (w->bands[five ? NL80211_BAND_5GHZ : NL80211_BAND_2GHZ]) return asked;
    if (w->bands[five ? NL80211_BAND_2GHZ : NL80211_BAND_5GHZ]) return five ? 6 : 36;
    return asked;
}
#endif
