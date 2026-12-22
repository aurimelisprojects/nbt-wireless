/* channel.h: which channel the access point uses when the controller asks for one in a band the adapter does not have.
 * The bands are filled as the driver's rtw_set_supported_band() fills them from the chip's "band". */
#include "main.h"
#include "channel.h"

static struct ieee80211_supported_band b2, b5;
static int bad;
static struct wiphy *radio(u8 band)
{
    static struct wiphy w;
    memset(&w, 0, sizeof w);
    if (band & RTW_BAND_2G) w.bands[NL80211_BAND_2GHZ] = &b2;
    if (band & RTW_BAND_5G) w.bands[NL80211_BAND_5GHZ] = &b5;
    return &w;
}
static void is(u8 band, const char *what, int asked, int want)
{
    int ch = channel_for(radio(band), asked);
    printf("%s %s, channel %d asked: %d\n", ch == want ? "  ok  " : "BAD   ", what, asked, ch); bad |= ch != want;
}
int main(void)
{
    static const int five[] = { 36, 40, 44, 48, 52, 100, 149, 165 }, two[] = { 1, 6, 11, 13, 14 };
    unsigned i;
    for (i = 0; i < ARRAY_SIZE(five); ++i) {
        is(RTW_BAND_2G | RTW_BAND_5G, "an adapter with both bands", five[i], five[i]);
        is(RTW_BAND_2G, "an adapter with 2.4 GHz only (RTL8723D)", five[i], 6);
        is(RTW_BAND_5G, "an adapter with 5 GHz only (no chip of the driver is one)", five[i], five[i]);
    }
    for (i = 0; i < ARRAY_SIZE(two); ++i) {
        is(RTW_BAND_2G | RTW_BAND_5G, "an adapter with both bands", two[i], two[i]);
        is(RTW_BAND_2G, "an adapter with 2.4 GHz only", two[i], two[i]);
        is(RTW_BAND_5G, "an adapter with 5 GHz only", two[i], 36);
    }
    is(RTW_BAND_2G | RTW_BAND_5G, "both bands, a channel that does not exist (it fails later, as before)", 37, 37);
    is(RTW_BAND_2G, "2.4 GHz only, no number at all (it fails later, as before)", 0, 0);
    is(0, "no band at all", 36, 36);
    is(0, "no band at all", 6, 6);
    printf(bad ? "ERRORS\n" : "ALL GOOD\n"); return bad;
}
