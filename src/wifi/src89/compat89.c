/* Runtime half of ../compat89/ that needs neither the USB nor the access point. */
#include "core.h"
#include "acpi.h"
#include "debug.h"

void compat_wiphy_work(struct work_struct *w) { struct wiphy_work *y = container_of(w, struct wiphy_work, work); y->func(y->wiphy, y); }
u32 compat_crc32(u32 crc, const void *p, size_t n)   /* as crc32_le(): nothing is turned over before or after */
{
    const u8 *b = p; int i;
    for (; n; --n) for (crc ^= *b++, i = 0; i < 8; ++i) crc = crc >> 1 ^ (crc & 1 ? 0xedb88320u : 0);
    return crc;
}
int compat_firmware(const struct firmware **out, const char *name)
{
    const char *dir = getenv("NBTWIFI_FW"), *base = strrchr(name, '/');
    char path[512];
    struct firmware *fw;
    size_t room = 1 << 18, n;
    u8 *b, *more;
    FILE *h;
    *out = NULL;
    snprintf(path, sizeof(path), "%s/%s", dir ? dir : ".", base ? base + 1 : name);
    h = fopen(path, "rb");
    if (!h) { compat_log("err", "no firmware file %s", path); return -ENOENT; }
    fw = calloc(1, sizeof(*fw)); b = malloc(room);
    for (n = 0; fw && b;) {
        size_t k = fread(b + n, 1, room - n, h);
        if (!k) break;
        n += k;
        if (n == room) { more = malloc(room * 2); if (more) memcpy(more, b, n); free(b); b = more; room *= 2; }
    }
    fclose(h);
    if (!fw || !b || !n) { compat_log("err", "firmware file %s: %s", path, !fw || !b ? "no memory" : "empty"); free(b); free(fw); return -ENOMEM; }
    fw->size = n; fw->data = b;
    *out = fw;
    return 0;
}

struct ieee80211_hw *ieee80211_alloc_hw(size_t priv, const struct ieee80211_ops *ops)
{
    struct ieee80211_hw *hw = calloc(1, sizeof(*hw));
    (void)ops;   /* the driver keeps them itself: rtwdev->ops */
    if (!hw) return NULL;
    hw->wiphy = calloc(1, sizeof(*hw->wiphy)); hw->priv = calloc(1, priv);
    if (!hw->wiphy || !hw->priv) { free(hw->wiphy); free(hw->priv); free(hw); return NULL; }
    hw->wiphy->priv = hw; hw->wiphy->rts_threshold = 0xffffffff;
    return hw;
}
void ieee80211_free_hw(struct ieee80211_hw *hw) { free(hw->wiphy); free(hw->priv); free(hw); }

/* a PC's ACPI tables could change the transmit power: there are none here, and the driver goes on with its own values */
int rtw89_acpi_evaluate_dsm(struct rtw89_dev *d, enum rtw89_acpi_dsm_func f, struct rtw89_acpi_dsm_result *r) { return -ENOENT; }
int rtw89_acpi_evaluate_rtag(struct rtw89_dev *d, struct rtw89_acpi_rtag_result *r) { return -ENOENT; }
int rtw89_acpi_evaluate_sar(struct rtw89_dev *d, struct rtw89_sar_cfg_acpi *c) { return -ENOENT; }
int rtw89_acpi_evaluate_dynamic_sar_indicator(struct rtw89_dev *d, struct rtw89_sar_cfg_acpi *c, bool *changed) { *changed = false; return -ENOENT; }
enum rtw89_acpi_sar_subband rtw89_acpi_sar_get_subband(struct rtw89_dev *d, u32 freq) { return RTW89_ACPI_SAR_2GHZ_SUBBAND; }
enum rtw89_band rtw89_acpi_sar_subband_to_band(struct rtw89_dev *d, enum rtw89_acpi_sar_subband s) { return RTW89_BAND_2G; }

/* the driver's debug messages: as in nbtwifi.c, off unless NBTWIFI_DEBUG is set, and their number is limited */
#define DBG_MAX 1500
unsigned int rtw89_debug_mask;
void rtw89_debug(struct rtw89_dev *d, enum rtw89_debug_mask mask, const char *fmt, ...)
{
    static unsigned lines;
    char b[400];
    va_list a;
    if (!(rtw89_debug_mask & mask) || lines > DBG_MAX) return;
    if (lines++ == DBG_MAX) { compat_log("debug", "%u debug lines written: the rest is left out", DBG_MAX); return; }
    va_start(a, fmt); vsnprintf(b, sizeof(b), fmt, a); va_end(a);
    compat_log("debug", "%s", b);
}

/* the compiler asks for this one, and the car's C library has only the one without a sign */
long long __divdi3(long long a, long long b)
{
    unsigned long long q = (a < 0 ? 0ull - (unsigned long long)a : (unsigned long long)a) / (b < 0 ? 0ull - (unsigned long long)b : (unsigned long long)b);
    return (a < 0) != (b < 0) ? (long long)(0ull - q) : (long long)q;
}
/* mac_be.c has it, for the Wi-Fi 7 chips; coex.c names it but calls it for those only */
int rtw89_mac_cfg_gnt_v2(struct rtw89_dev *d, const struct rtw89_mac_ax_coex_gnt *g) { compat_log("err", "not for this chip"); return -EOPNOTSUPP; }
