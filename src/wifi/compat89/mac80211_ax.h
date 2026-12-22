/* The names of the Linux Wi-Fi stack the rtw89 sources use, with only the members they touch (compat/net/mac80211_min.h is the same for
 * rtw88: another kernel version, other calls). Written for this
 * project; numeric values that appear on the air come from IEEE 802.11, all others are our own. */
#ifndef NBT_MAC80211_AX_H
#define NBT_MAC80211_AX_H
#define ETH_ALEN 6
#define ETH_P_PAE 0x888e
static inline bool ether_addr_equal(const u8 *a, const u8 *b) { return !memcmp(a, b, 6); }
static inline void ether_addr_copy(u8 *d, const u8 *s) { memcpy(d, s, 6); }
static inline void eth_zero_addr(u8 *d) { memset(d, 0, 6); }
static inline void eth_broadcast_addr(u8 *d) { memset(d, 0xff, 6); }
static inline bool is_multicast_ether_addr(const u8 *a) { return a[0] & 1; }
static inline bool is_broadcast_ether_addr(const u8 *a) { return (a[0] & a[1] & a[2] & a[3] & a[4] & a[5]) == 0xff; }
static inline bool is_zero_ether_addr(const u8 *a) { return !(a[0] | a[1] | a[2] | a[3] | a[4] | a[5]); }
static inline bool is_valid_ether_addr(const u8 *a) { return !is_multicast_ether_addr(a) && !is_zero_ether_addr(a); }
static inline void eth_random_addr(u8 *a) { get_random_bytes(a, 6); a[0] = (u8)((a[0] & 0xfe) | 2); }

enum nl80211_band { NL80211_BAND_2GHZ, NL80211_BAND_5GHZ, NL80211_BAND_60GHZ, NL80211_BAND_6GHZ, NUM_NL80211_BANDS };
enum nl80211_iftype { NL80211_IFTYPE_UNSPECIFIED, NL80211_IFTYPE_ADHOC, NL80211_IFTYPE_STATION, NL80211_IFTYPE_AP,
    NL80211_IFTYPE_MESH_POINT, NL80211_IFTYPE_MONITOR, NL80211_IFTYPE_P2P_CLIENT, NL80211_IFTYPE_P2P_GO, NUM_NL80211_IFTYPES };
enum nl80211_chan_width { NL80211_CHAN_WIDTH_20_NOHT, NL80211_CHAN_WIDTH_20, NL80211_CHAN_WIDTH_40, NL80211_CHAN_WIDTH_80,
    NL80211_CHAN_WIDTH_80P80, NL80211_CHAN_WIDTH_160, NL80211_CHAN_WIDTH_5, NL80211_CHAN_WIDTH_10, NL80211_CHAN_WIDTH_320 };
enum { NL80211_CHAN_NO_HT };
enum nl80211_dfs_regions { NL80211_DFS_UNSET, NL80211_DFS_FCC, NL80211_DFS_ETSI, NL80211_DFS_JP };
enum nl80211_reg_initiator { NL80211_REGDOM_SET_BY_CORE, NL80211_REGDOM_SET_BY_USER, NL80211_REGDOM_SET_BY_DRIVER,
    NL80211_REGDOM_SET_BY_COUNTRY_IE };
enum nl80211_cqm_rssi_threshold_event { NL80211_CQM_RSSI_THRESHOLD_EVENT_LOW, NL80211_CQM_RSSI_THRESHOLD_EVENT_HIGH };
enum { NL80211_SAR_TYPE_POWER, NL80211_SCAN_FLAG_RANDOM_ADDR = 1, NL80211_SCAN_FLAG_RANDOM_SN = 2,
    NL80211_FEATURE_SCAN_RANDOM_MAC_ADDR = 4, NL80211_EXT_FEATURE_SET_SCAN_DWELL = 0,
    NL80211_EXT_FEATURE_SCAN_RANDOM_SN, NL80211_EXT_FEATURE_CAN_REPLACE_PTK0 };
enum ieee80211_ac_numbers { IEEE80211_AC_VO, IEEE80211_AC_VI, IEEE80211_AC_BE, IEEE80211_AC_BK };
enum ieee80211_smps_mode { IEEE80211_SMPS_AUTOMATIC, IEEE80211_SMPS_OFF, IEEE80211_SMPS_STATIC };
enum ieee80211_sta_rx_bandwidth { IEEE80211_STA_RX_BW_20, IEEE80211_STA_RX_BW_40, IEEE80211_STA_RX_BW_80, IEEE80211_STA_RX_BW_160,
    IEEE80211_STA_RX_BW_320 };
enum rate_info_bw { RATE_INFO_BW_20, RATE_INFO_BW_40, RATE_INFO_BW_80, RATE_INFO_BW_5, RATE_INFO_BW_10, RATE_INFO_BW_160,
    RATE_INFO_BW_HE_RU, RATE_INFO_BW_320, RATE_INFO_BW_EHT_RU };
enum { RATE_INFO_FLAGS_MCS = 1, RATE_INFO_FLAGS_VHT_MCS = 2, RATE_INFO_FLAGS_SHORT_GI = 4, RATE_INFO_FLAGS_HE_MCS = 8, RATE_INFO_FLAGS_EHT_MCS = 16 };
enum { RX_ENC_LEGACY, RX_ENC_HT, RX_ENC_VHT, RX_ENC_HE, RX_ENC_EHT };
enum { RX_FLAG_FAILED_FCS_CRC = 1, RX_FLAG_DECRYPTED = 2, RX_FLAG_MACTIME_START = 4, RX_FLAG_NO_SIGNAL_VAL = 8,
    RX_FLAG_NO_PSDU = 16, RX_FLAG_MMIC_STRIPPED = 32, RX_FLAG_IV_STRIPPED = 64, RX_FLAG_RADIOTAP_HE = 128, RX_FLAG_RADIOTAP_TLV_AT_END = 256 };
#define IEEE80211_NUM_ACS 4
#define IEEE80211_NUM_TIDS 16
#define IEEE80211_MAX_SSID_LEN 32
#define IEEE80211_MAX_DATA_LEN 2304
#define IEEE80211_SCTL_SEQ 0xfff0
#define IEEE80211_HT_MCS_MASK_LEN 10
enum { IEEE80211_CONF_IDLE = 1, IEEE80211_CONF_PS = 2, IEEE80211_CONF_CHANGE_CHANNEL = 4, IEEE80211_CONF_CHANGE_IDLE = 8, IEEE80211_CONF_MONITOR = 16 };
enum { IEEE80211_CHAN_DISABLED = 1, IEEE80211_CHAN_NO_IR = 2, IEEE80211_CHAN_RADAR = 4, IEEE80211_CHAN_NO_80MHZ = 8,
    IEEE80211_CHAN_NO_HT40MINUS = 16, IEEE80211_CHAN_PASSIVE_SCAN = 2, IEEE80211_CHAN_NO_IBSS = 2 };
enum { IEEE80211_VIF_BEACON_FILTER = 1, IEEE80211_VIF_SUPPORTS_CQM_RSSI = 2, IEEE80211_RC_BW_CHANGED = 1, IEEE80211_RC_NSS_CHANGED = 2,
    IEEE80211_RC_SUPP_RATES_CHANGED = 4, NL80211_STA_INFO_TX_BITRATE = 0 };
enum ieee80211_reconfig_type { IEEE80211_RECONFIG_TYPE_RESTART };
enum { IEEE80211_KEY_FLAG_GENERATE_MMIC = 2, IEEE80211_KEY_FLAG_SW_MGMT_TX = 4, IEEE80211_KEY_FLAG_GENERATE_IV = 8 };
enum { IEEE80211_KEY_FLAG_PAIRWISE = 1, IEEE80211_IFACE_ITER_NORMAL = 0 };
enum { IEEE80211_TX_CTL_AMPDU = 1, IEEE80211_TX_CTL_REQ_TX_STATUS = 2, IEEE80211_TX_STAT_ACK = 4,
    IEEE80211_TX_CTL_NO_ACK = 8, IEEE80211_TX_STAT_NOACK_TRANSMITTED = 16, IEEE80211_TX_CTL_NO_CCK_RATE = 32,
    IEEE80211_TX_CTL_SEND_AFTER_DTIM = 64, IEEE80211_TX_CTL_TX_OFFCHAN = 128, IEEE80211_TX_CTRL_PORT_CTRL_PROTO = 1 };
/* HT and VHT capability bits (IEEE 802.11) */
enum { IEEE80211_HT_CAP_LDPC_CODING = 1, IEEE80211_HT_CAP_SUP_WIDTH_20_40 = 2, IEEE80211_HT_CAP_SGI_20 = 0x20,
    IEEE80211_HT_CAP_SGI_40 = 0x40, IEEE80211_HT_CAP_TX_STBC = 0x80, IEEE80211_HT_CAP_RX_STBC = 0x300,
    IEEE80211_HT_CAP_RX_STBC_SHIFT = 8, IEEE80211_HT_CAP_MAX_AMSDU = 0x800, IEEE80211_HT_CAP_DSSSCCK40 = 0x1000,
    IEEE80211_HT_MAX_AMPDU_64K = 3, IEEE80211_HT_MPDU_DENSITY_2 = 4, IEEE80211_HT_MPDU_DENSITY_16 = 7, IEEE80211_HT_MCS_TX_DEFINED = 1 };
#define IEEE80211_VHT_CAP_MAX_MPDU_LENGTH_11454 2
#define IEEE80211_VHT_CAP_RXLDPC 0x10
#define IEEE80211_VHT_CAP_SHORT_GI_80 0x20
#define IEEE80211_VHT_CAP_TXSTBC 0x80
#define IEEE80211_VHT_CAP_RXSTBC_1 0x100
#define IEEE80211_VHT_CAP_RXSTBC_MASK 0x700
#define IEEE80211_VHT_CAP_SU_BEAMFORMER_CAPABLE 0x800
#define IEEE80211_VHT_CAP_SU_BEAMFORMEE_CAPABLE 0x1000
#define IEEE80211_VHT_CAP_BEAMFORMEE_STS_SHIFT 13
#define IEEE80211_VHT_CAP_SOUNDING_DIMENSIONS_SHIFT 16
#define IEEE80211_VHT_CAP_SOUNDING_DIMENSIONS_MASK (7 << 16)
#define IEEE80211_VHT_CAP_MU_BEAMFORMER_CAPABLE 0x80000
#define IEEE80211_VHT_CAP_MU_BEAMFORMEE_CAPABLE 0x100000
#define IEEE80211_VHT_CAP_HTC_VHT 0x400000
#define IEEE80211_VHT_CAP_MAX_A_MPDU_LENGTH_EXPONENT_MASK 0x3800000
enum { IEEE80211_VHT_MCS_SUPPORT_0_7, IEEE80211_VHT_MCS_SUPPORT_0_8, IEEE80211_VHT_MCS_SUPPORT_0_9,
    IEEE80211_VHT_MCS_NOT_SUPPORTED };
#define WLAN_CIPHER_SUITE_WEP40 0x000fac01
#define WLAN_CIPHER_SUITE_TKIP 0x000fac02
#define WLAN_CIPHER_SUITE_CCMP 0x000fac04
#define WLAN_CIPHER_SUITE_WEP104 0x000fac05
#define WLAN_CIPHER_SUITE_AES_CMAC 0x000fac06
#define WLAN_CIPHER_SUITE_GCMP 0x000fac08
#define WLAN_CIPHER_SUITE_GCMP_256 0x000fac09
#define WLAN_CIPHER_SUITE_CCMP_256 0x000fac0a
#define WLAN_CIPHER_SUITE_BIP_GMAC_128 0x000fac0b
#define WLAN_CIPHER_SUITE_BIP_GMAC_256 0x000fac0c
#define WLAN_CIPHER_SUITE_BIP_CMAC_256 0x000fac0d

/* more numbers of IEEE 802.11 (11n, 11ac, 11ax, 11be) */
#define IEEE80211_EHT_MAC_CAP0_MAX_MPDU_LEN_7991 1
#define IEEE80211_EHT_MAC_CAP0_MAX_MPDU_LEN_MASK 0xc0
#define IEEE80211_EHT_MCS_NSS_RX 0x0f
#define IEEE80211_EHT_MCS_NSS_TX 0xf0
#define IEEE80211_EHT_PHY_CAP0_320MHZ_IN_6GHZ 0x02
#define IEEE80211_EHT_PHY_CAP0_BEAMFORMEE_SS_80MHZ_MASK 0x80
#define IEEE80211_EHT_PHY_CAP0_NDP_4_EHT_LFT_32_GI 0x08
#define IEEE80211_EHT_PHY_CAP0_SU_BEAMFORMEE 0x40
#define IEEE80211_EHT_PHY_CAP1_BEAMFORMEE_SS_160MHZ_MASK 0x1c
#define IEEE80211_EHT_PHY_CAP1_BEAMFORMEE_SS_320MHZ_MASK 0xe0
#define IEEE80211_EHT_PHY_CAP1_BEAMFORMEE_SS_80MHZ_MASK 0x03
#define IEEE80211_EHT_PHY_CAP3_CODEBOOK_4_2_SU_FDBK 0x08
#define IEEE80211_EHT_PHY_CAP3_CODEBOOK_7_5_MU_FDBK 0x10
#define IEEE80211_EHT_PHY_CAP3_TRIG_MU_BF_PART_BW_FDBK 0x40
#define IEEE80211_EHT_PHY_CAP3_TRIG_SU_BF_FDBK 0x20
#define IEEE80211_EHT_PHY_CAP4_MAX_NC_MASK 0xf0
#define IEEE80211_EHT_PHY_CAP4_POWER_BOOST_FACT_SUPP 0x04
#define IEEE80211_EHT_PHY_CAP5_COMMON_NOMINAL_PKT_PAD_20US 3
#define IEEE80211_EHT_PHY_CAP5_COMMON_NOMINAL_PKT_PAD_MASK 0x30
#define IEEE80211_EHT_PHY_CAP5_PPE_THRESHOLD_PRESENT 0x08
#define IEEE80211_EHT_PPE_THRES_INFO_HEADER_SIZE 9
#define IEEE80211_EHT_PPE_THRES_INFO_PPET_SIZE 3
#define IEEE80211_EHT_PPE_THRES_RU_INDEX_BITMASK_MASK 0x1f0
#define IEEE80211_EML_CAP_EMLSR_PADDING_DELAY_256US 4
#define IEEE80211_EML_CAP_EMLSR_TRANSITION_DELAY_256US 5
#define IEEE80211_FCTL_ORDER 0x8000
#define IEEE80211_FCTL_PM 0x1000
#define IEEE80211_FCTL_PROTECTED 0x4000
#define IEEE80211_FCTL_TODS 0x0100
#define IEEE80211_FTYPE_DATA 0x0008
#define IEEE80211_FTYPE_MGMT 0x0000
#define IEEE80211_HE_6GHZ_CAP_MAX_AMPDU_LEN_EXP 0x0038
#define IEEE80211_HE_6GHZ_CAP_MAX_MPDU_LEN 0x00c0
#define IEEE80211_HE_6GHZ_CAP_MIN_MPDU_START 0x0007
#define IEEE80211_HE_MAC_CAP0_HTC_HE 0x01
#define IEEE80211_HE_MAC_CAP1_TF_MAC_PAD_DUR_16US 0x08
#define IEEE80211_HE_MAC_CAP2_ALL_ACK 0x02
#define IEEE80211_HE_MAC_CAP2_BSR 0x08
#define IEEE80211_HE_MAC_CAP3_MAX_AMPDU_LEN_EXP_EXT_2 0x10
#define IEEE80211_HE_MAC_CAP3_OMI_CONTROL 0x02
#define IEEE80211_HE_MAC_CAP4_AMSDU_IN_AMPDU 0x40
#define IEEE80211_HE_MAC_CAP4_OPS 0x20
#define IEEE80211_HE_MAC_CAP5_HT_VHT_TRIG_FRAME_RX 0x80
#define IEEE80211_HE_MCS_NOT_SUPPORTED 3
#define IEEE80211_HE_MCS_SUPPORT_0_11 2
#define IEEE80211_HE_OPERATION_ER_SU_DISABLE 0x00010000
#define IEEE80211_HE_PHY_CAP0_CHANNEL_WIDTH_SET_160MHZ_IN_5G 0x08
#define IEEE80211_HE_PHY_CAP0_CHANNEL_WIDTH_SET_40MHZ_80MHZ_IN_5G 0x04
#define IEEE80211_HE_PHY_CAP0_CHANNEL_WIDTH_SET_40MHZ_IN_2G 0x02
#define IEEE80211_HE_PHY_CAP0_CHANNEL_WIDTH_SET_80PLUS80_MHZ_IN_5G 0x10
#define IEEE80211_HE_PHY_CAP0_CHANNEL_WIDTH_SET_MASK_ALL 0x1e
#define IEEE80211_HE_PHY_CAP1_DEVICE_CLASS_A 0x10
#define IEEE80211_HE_PHY_CAP1_HE_LTF_AND_GI_FOR_HE_PPDUS_0_8US 0x40
#define IEEE80211_HE_PHY_CAP1_LDPC_CODING_IN_PAYLOAD 0x20
#define IEEE80211_HE_PHY_CAP2_NDP_4x_LTF_AND_3_2US 0x02
#define IEEE80211_HE_PHY_CAP2_DOPPLER_TX 0x10
#define IEEE80211_HE_PHY_CAP2_STBC_RX_UNDER_80MHZ 0x08
#define IEEE80211_HE_PHY_CAP2_STBC_TX_UNDER_80MHZ 0x04
#define IEEE80211_HE_PHY_CAP3_DCM_MAX_CONST_RX_16_QAM 0x18
#define IEEE80211_HE_PHY_CAP3_DCM_MAX_CONST_TX_16_QAM 0x03
#define IEEE80211_HE_PHY_CAP3_DCM_MAX_TX_NSS_2 0x04
#define IEEE80211_HE_PHY_CAP3_RX_PARTIAL_BW_SU_IN_20MHZ_MU 0x40
#define IEEE80211_HE_PHY_CAP3_SU_BEAMFORMER 0x80
#define IEEE80211_HE_PHY_CAP4_BEAMFORMEE_MAX_STS_ABOVE_80MHZ_4 0x60
#define IEEE80211_HE_PHY_CAP4_BEAMFORMEE_MAX_STS_UNDER_80MHZ_4 0x0c
#define IEEE80211_HE_PHY_CAP4_MU_BEAMFORMER 0x02
#define IEEE80211_HE_PHY_CAP4_SU_BEAMFORMEE 0x01
#define IEEE80211_HE_PHY_CAP5_BEAMFORMEE_NUM_SND_DIM_UNDER_80MHZ_MASK 0x07
#define IEEE80211_HE_PHY_CAP5_NG16_MU_FEEDBACK 0x80
#define IEEE80211_HE_PHY_CAP5_NG16_SU_FEEDBACK 0x40
#define IEEE80211_HE_PHY_CAP6_CODEBOOK_SIZE_42_SU 0x01
#define IEEE80211_HE_PHY_CAP6_CODEBOOK_SIZE_75_MU 0x02
#define IEEE80211_HE_PHY_CAP6_PARTIAL_BW_EXT_RANGE 0x20
#define IEEE80211_HE_PHY_CAP6_PPE_THRESHOLD_PRESENT 0x80
#define IEEE80211_HE_PHY_CAP6_TRIG_SU_BEAMFORMING_FB 0x04
#define IEEE80211_HE_PHY_CAP7_HE_SU_MU_PPDU_4XLTF_AND_08_US_GI 0x04
#define IEEE80211_HE_PHY_CAP7_MAX_NC_1 0x08
#define IEEE80211_HE_PHY_CAP7_POWER_BOOST_FACTOR_SUPP 0x02
#define IEEE80211_HE_PHY_CAP8_20MHZ_IN_160MHZ_HE_PPDU 0x04
#define IEEE80211_HE_PHY_CAP8_80MHZ_IN_160MHZ_HE_PPDU 0x08
#define IEEE80211_HE_PHY_CAP8_DCM_MAX_RU_996 0x80
#define IEEE80211_HE_PHY_CAP8_HE_ER_SU_1XLTF_AND_08_US_GI 0x10
#define IEEE80211_HE_PHY_CAP8_HE_ER_SU_PPDU_4XLTF_AND_08_US_GI 0x01
#define IEEE80211_HE_PHY_CAP9_LONGER_THAN_16_SIGB_OFDM_SYM 0x01
#define IEEE80211_HE_PHY_CAP9_NOMINAL_PKT_PADDING_16US 0x2
#define IEEE80211_HE_PHY_CAP9_NOMINAL_PKT_PADDING_MASK 0xc0
#define IEEE80211_HE_PHY_CAP9_RX_1024_QAM_LESS_THAN_242_TONE_RU 0x08
#define IEEE80211_HE_PHY_CAP9_RX_FULL_BW_SU_USING_MU_WITH_COMP_SIGB 0x10
#define IEEE80211_HE_PHY_CAP9_RX_FULL_BW_SU_USING_MU_WITH_NON_COMP_SIGB 0x20
#define IEEE80211_HE_PHY_CAP9_TX_1024_QAM_LESS_THAN_242_TONE_RU 0x04
#define IEEE80211_HT_CTL_LEN 4
#define IEEE80211_HT_MPDU_DENSITY_NONE 0
#define IEEE80211_MLD_MAX_NUM_LINKS 15
#define IEEE80211_P2P_OPPPS_CTWINDOW_MASK 0x7F
#define IEEE80211_P2P_OPPPS_ENABLE_BIT BIT(7)
#define IEEE80211_PPE_THRES_INFO_PPET_SIZE (3)
#define IEEE80211_PPE_THRES_NSS_MASK (7)
#define IEEE80211_PPE_THRES_RU_INDEX_BITMASK_MASK 0x78
#define IEEE80211_QOS_CTL_EOSP 0x0010
#define IEEE80211_QOS_CTL_LEN 2
#define IEEE80211_QOS_CTL_TAG1D_MASK 0x0007
#define IEEE80211_RADIOTAP_EHT 34
#define IEEE80211_RADIOTAP_EHT_DATA0_GI 0x00000180
#define IEEE80211_RADIOTAP_EHT_KNOWN_GI 0x00000004
#define IEEE80211_RADIOTAP_EHT_USER_INFO_CODING 0x00080000
#define IEEE80211_RADIOTAP_EHT_USER_INFO_CODING_KNOWN 0x00000004
#define IEEE80211_RADIOTAP_EHT_USER_INFO_MCS 0x00f00000
#define IEEE80211_RADIOTAP_EHT_USER_INFO_MCS_KNOWN 0x00000002
#define IEEE80211_RADIOTAP_EHT_USER_INFO_NSS_KNOWN_O 0x00000010
#define IEEE80211_RADIOTAP_EHT_USER_INFO_NSS_O 0x0f000000
#define IEEE80211_RADIOTAP_EHT_USIG 33
#define IEEE80211_RADIOTAP_EHT_USIG_COMMON_BW 0x00038000
#define IEEE80211_RADIOTAP_EHT_USIG_COMMON_BW_160MHZ 3
#define IEEE80211_RADIOTAP_EHT_USIG_COMMON_BW_20MHZ 0
#define IEEE80211_RADIOTAP_EHT_USIG_COMMON_BW_320MHZ_1 4
#define IEEE80211_RADIOTAP_EHT_USIG_COMMON_BW_40MHZ 1
#define IEEE80211_RADIOTAP_EHT_USIG_COMMON_BW_80MHZ 2
#define IEEE80211_RADIOTAP_EHT_USIG_COMMON_BW_KNOWN 0x00000002
#define IEEE80211_RADIOTAP_HE_DATA1_BW_RU_ALLOC_KNOWN 0x4000
#define IEEE80211_RADIOTAP_HE_DATA1_CODING_KNOWN 0x0080
#define IEEE80211_RADIOTAP_HE_DATA1_DATA_MCS_KNOWN 0x0020
#define IEEE80211_RADIOTAP_HE_DATA1_STBC_KNOWN 0x0200
#define IEEE80211_RADIOTAP_HE_DATA2_GI_KNOWN 0x0002
#define IEEE80211_RADIOTAP_MCS_HAVE_FEC 0x10
#define IEEE80211_RADIOTAP_MCS_HAVE_STBC 0x20
#define IEEE80211_RADIOTAP_VHT_KNOWN_STBC 0x0001
#define IEEE80211_STYPE_ACTION 0x00D0
#define IEEE80211_STYPE_DATA 0x0000
#define IEEE80211_STYPE_QOS_DATA 0x0080
#define IEEE80211_TPE_CAT_6GHZ_DEFAULT 0
#define IEEE80211_TRIGGER_TYPE_BASIC 0x0
#define IEEE80211_TRIGGER_TYPE_MASK 0xf
#define IEEE80211_TRIGGER_TYPE_MU_BAR 0x2
#define IEEE80211_TRIGGER_ULBW_160_80P80MHZ 0x3
#define IEEE80211_TRIGGER_ULBW_MASK 0xc0000
#define IEEE80211_VHT_CAP_SHORT_GI_160 0x40
#define IEEE80211_VHT_CAP_SUPP_CHAN_WIDTH_160MHZ 0x00000004
#define IEEE80211_VHT_EXT_NSS_BW_CAPABLE (1 << 13)
#define IEEE80211_VHT_MAX_AMPDU_1024K 7
#define IEEE80211_WMM_IE_STA_QOSINFO_SP_ALL 0x00
#define WLAN_ACTION_SA_QUERY_RESPONSE 1
#define WLAN_CATEGORY_SA_QUERY 8
#define WLAN_EID_EXT_CAPABILITY 127
#define WLAN_EID_VENDOR_SPECIFIC 221
#define WLAN_EXT_CAPA10_OBSS_NARROW_BW_RU_TOLERANCE_SUPPORT BIT(7)
#define WLAN_EXT_CAPA1_EXT_CHANNEL_SWITCHING BIT(2)
#define WLAN_EXT_CAPA3_MULTI_BSSID_SUPPORT BIT(6)
#define WLAN_EXT_CAPA8_OPMODE_NOTIF BIT(6)
#define WLAN_OUI_TYPE_WFA_P2P 9
#define WLAN_OUI_WFA 0x506f9a

enum nl80211_he_gi { NL80211_RATE_INFO_HE_GI_0_8, NL80211_RATE_INFO_HE_GI_1_6, NL80211_RATE_INFO_HE_GI_3_2 };
enum nl80211_eht_gi { NL80211_RATE_INFO_EHT_GI_0_8, NL80211_RATE_INFO_EHT_GI_1_6, NL80211_RATE_INFO_EHT_GI_3_2 };
enum nl80211_he_ru_alloc { NL80211_RATE_INFO_HE_RU_ALLOC_26, NL80211_RATE_INFO_HE_RU_ALLOC_52, NL80211_RATE_INFO_HE_RU_ALLOC_106,
    NL80211_RATE_INFO_HE_RU_ALLOC_242, NL80211_RATE_INFO_HE_RU_ALLOC_484, NL80211_RATE_INFO_HE_RU_ALLOC_996, NL80211_RATE_INFO_HE_RU_ALLOC_2x996 };
enum { NL80211_TID_CONFIG_ATTR_AMPDU_CTRL = 1, NL80211_TID_CONFIG_ATTR_AMSDU_CTRL };
enum nl80211_tid_config { NL80211_TID_CONFIG_ENABLE, NL80211_TID_CONFIG_DISABLE };
enum ieee80211_ap_reg_power { IEEE80211_REG_UNSET_AP, IEEE80211_REG_LPI_AP, IEEE80211_REG_SP_AP, IEEE80211_REG_VLP_AP };
enum ieee80211_roc_type { IEEE80211_ROC_TYPE_NORMAL, IEEE80211_ROC_TYPE_MGMT_TX };
enum ieee80211_sta_state { IEEE80211_STA_NOTEXIST, IEEE80211_STA_NONE, IEEE80211_STA_AUTH, IEEE80211_STA_ASSOC, IEEE80211_STA_AUTHORIZED };
enum ieee80211_chanctx_switch_mode { CHANCTX_SWMODE_REASSIGN_VIF, CHANCTX_SWMODE_SWAP_CONTEXTS };
enum { IEEE80211_CHANCTX_CHANGE_WIDTH = 1, IEEE80211_CHANCTX_CHANGE_PUNCTURING = 2 };
enum ieee80211_key_len { WLAN_KEY_LEN_WEP40 = 5, WLAN_KEY_LEN_WEP104 = 13, WLAN_KEY_LEN_CCMP = 16, WLAN_KEY_LEN_CCMP_256 = 32,
    WLAN_KEY_LEN_TKIP = 32, WLAN_KEY_LEN_AES_CMAC = 16, WLAN_KEY_LEN_GCMP = 16, WLAN_KEY_LEN_GCMP_256 = 32 };
#define IEEE80211_P2P_ATTR_ABSENCE_NOTICE 12
#define IEEE80211_P2P_NOA_DESC_MAX 4

/* frames */
struct ieee80211_hdr { __le16 frame_control, duration_id; u8 addr1[6], addr2[6], addr3[6]; __le16 seq_ctrl; u8 addr4[6]; } __packed __aligned(2);
struct ieee80211_hdr_3addr { __le16 frame_control, duration_id; u8 addr1[6], addr2[6], addr3[6]; __le16 seq_ctrl; } __packed __aligned(2);
struct ieee80211_mgmt {
    __le16 frame_control, duration; u8 da[6], sa[6], bssid[6]; __le16 seq_ctrl;
    union {
        struct { __le64 timestamp; __le16 beacon_int, capab_info; u8 variable[]; } __packed beacon;
        struct { __le64 timestamp; __le16 beacon_int, capab_info; u8 variable[]; } __packed probe_resp;
        struct { u8 category; union { struct { u8 action; } __packed sa_query; } u; } __packed action;
    } u;
} __packed __aligned(2);
static inline bool ieee80211_is_mgmt(__le16 fc) { return (fc & 0x0c) == 0; }
static inline bool ieee80211_is_ctl(__le16 fc) { return (fc & 0x0c) == 4; }
static inline bool ieee80211_is_data(__le16 fc) { return (fc & 0x0c) == 8; }
static inline bool ieee80211_is_data_qos(__le16 fc) { return (fc & 0x8c) == 0x88; }
static inline bool ieee80211_is_beacon(__le16 fc) { return (fc & 0xfc) == 0x80; }
static inline bool ieee80211_is_probe_resp(__le16 fc) { return (fc & 0xfc) == 0x50; }
static inline bool ieee80211_is_nullfunc(__le16 fc) { return (fc & 0xfc) == 0x48; }
static inline bool ieee80211_is_any_nullfunc(__le16 fc) { return (fc & 0x7c) == 0x48; }
static inline bool ieee80211_has_tods(__le16 fc) { return fc & 0x100; }
static inline bool ieee80211_has_fromds(__le16 fc) { return fc & 0x200; }
static inline bool ieee80211_has_protected(__le16 fc) { return fc & 0x4000; }
struct ieee80211_trigger { __le16 frame_control, duration; u8 ra[6], ta[6]; __le64 common_info; u8 variable[]; } __packed __aligned(2);
static inline bool ieee80211_has_a4(__le16 fc) { return (fc & 0x300) == 0x300; }
static inline bool ieee80211_has_pm(__le16 fc) { return fc & 0x1000; }
static inline bool ieee80211_is_assoc_req(__le16 fc) { return (fc & 0xfc) == 0; }
static inline bool ieee80211_is_pspoll(__le16 fc) { return (fc & 0xfc) == 0xa4; }
static inline bool ieee80211_is_trigger(__le16 fc) { return (fc & 0xfc) == 0x24; }
static inline bool ieee80211_is_qos_nullfunc(__le16 fc) { return (fc & 0xfc) == 0xc8; }
static inline bool ieee80211_is_action(__le16 fc) { return (fc & 0xfc) == 0xd0; }
static inline unsigned ieee80211_hdrlen(__le16 fc)
{ return ieee80211_is_ctl(fc) ? 16 : 24 + (ieee80211_is_data(fc) ? ((fc & 0x300) == 0x300 ? 6 : 0) + ((fc & 0x80) ? 2 : 0) : 0); }
static inline u8 ieee80211_get_tid(struct ieee80211_hdr *h) { return ((u8 *)h)[ieee80211_hdrlen(h->frame_control) - 2] & 15; }
static inline u8 *ieee80211_get_SA(struct ieee80211_hdr *h) { return h->addr2; }
static inline u8 *ieee80211_get_DA(struct ieee80211_hdr *h) { return (h->frame_control & 0x100) ? h->addr3 : h->addr1; }

/* reports for a packet sniffer: the driver makes them only for its monitor mode, which this program never uses */
struct ieee80211_radiotap_he { __le16 data1, data2, data3, data4, data5, data6; };
struct ieee80211_radiotap_tlv { __le16 type, len; u8 data[]; } __packed;
struct ieee80211_radiotap_eht_usig { __le32 common, value, mask; } __packed;
struct ieee80211_radiotap_eht { __le32 known, data[9], user_info[]; } __packed;

/* channels and capabilities */
struct ieee80211_he_cap_elem { u8 mac_cap_info[6], phy_cap_info[11]; } __packed;
struct ieee80211_he_mcs_nss_supp { __le16 rx_mcs_80, tx_mcs_80, rx_mcs_160, tx_mcs_160, rx_mcs_80p80, tx_mcs_80p80; } __packed;
struct ieee80211_sta_he_cap { bool has_he; struct ieee80211_he_cap_elem he_cap_elem; struct ieee80211_he_mcs_nss_supp he_mcs_nss_supp; u8 ppe_thres[25]; };
struct ieee80211_eht_cap_elem_fixed { u8 mac_cap_info[2], phy_cap_info[9]; } __packed;
struct ieee80211_eht_mcs_nss_supp_20mhz_only { union { struct { u8 rx_tx_mcs7_max_nss, rx_tx_mcs9_max_nss, rx_tx_mcs11_max_nss, rx_tx_mcs13_max_nss; }; u8 rx_tx_max_nss[4]; }; };
struct ieee80211_eht_mcs_nss_supp_bw { union { struct { u8 rx_tx_mcs9_max_nss, rx_tx_mcs11_max_nss, rx_tx_mcs13_max_nss; }; u8 rx_tx_max_nss[3]; }; };
struct ieee80211_eht_mcs_nss_supp { union { struct ieee80211_eht_mcs_nss_supp_20mhz_only only_20mhz; struct { struct ieee80211_eht_mcs_nss_supp_bw _80, _160, _320; } bw; }; };
struct ieee80211_sta_eht_cap { bool has_eht; struct ieee80211_eht_cap_elem_fixed eht_cap_elem; struct ieee80211_eht_mcs_nss_supp eht_mcs_nss_supp; u8 eht_ppe_thres[32]; };
struct ieee80211_he_6ghz_capa { __le16 capa; } __packed;
struct ieee80211_sband_iftype_data { u16 types_mask; struct ieee80211_sta_he_cap he_cap; struct ieee80211_he_6ghz_capa he_6ghz_capa; struct ieee80211_sta_eht_cap eht_cap; };
struct ieee80211_he_mu_edca_param_ac_rec { u8 aifsn, ecw_min_max, mu_edca_timer; } __packed;
struct ieee80211_p2p_noa_desc { u8 count; __le32 duration, interval, start_time; } __packed;
struct ieee80211_p2p_noa_attr { u8 index, oppps_ctwindow; struct ieee80211_p2p_noa_desc desc[IEEE80211_P2P_NOA_DESC_MAX]; } __packed;
struct ieee80211_channel { enum nl80211_band band; u32 center_freq; u16 hw_value; u32 flags; int max_power, max_reg_power; };
struct ieee80211_rate { u16 bitrate, hw_value, hw_value_short; u32 flags; };
struct ieee80211_mcs_info { u8 rx_mask[10]; __le16 rx_highest; u8 tx_params; u8 reserved[3]; } __packed;
struct ieee80211_sta_ht_cap { u16 cap; bool ht_supported; u8 ampdu_factor, ampdu_density; struct ieee80211_mcs_info mcs; };
struct ieee80211_vht_mcs_info { __le16 rx_mcs_map, rx_highest, tx_mcs_map, tx_highest; } __packed;
struct ieee80211_sta_vht_cap { bool vht_supported; u32 cap; struct ieee80211_vht_mcs_info vht_mcs; };
struct ieee80211_supported_band { struct ieee80211_channel *channels; struct ieee80211_rate *bitrates; enum nl80211_band band;
    int n_channels, n_bitrates; struct ieee80211_sta_ht_cap ht_cap; struct ieee80211_sta_vht_cap vht_cap;
    const struct ieee80211_sband_iftype_data *iftype_data; int n_iftype_data; };
struct cfg80211_chan_def { struct ieee80211_channel *chan; enum nl80211_chan_width width; u32 center_freq1, center_freq2; u16 punctured; };
/* pci.h of rtw89 is only read for its register names; nothing here is PCI */
typedef u32 dma_addr_t;
/* only a station looks at the networks around it, and this side is always the access point */
struct element { u8 id, datalen; u8 data[]; };
struct cfg80211_bss_ies { int len; u8 data[]; };
struct cfg80211_bss { const struct cfg80211_bss_ies *ies; };
#define cfg80211_find_elem(id, d, n) ((const struct element *)NULL)
#define cfg80211_bss_iter(w, c, fn, data) ((void)(fn))
struct cfg80211_ssid { u8 ssid[32]; u8 ssid_len; };
struct cfg80211_match_set { struct cfg80211_ssid ssid; };
struct cfg80211_sched_scan_plan { u32 interval, iterations; };
struct cfg80211_scan_info { bool aborted; };
struct cfg80211_scan_request { struct cfg80211_ssid *ssids; int n_ssids; u32 n_channels; const u8 *ie; size_t ie_len; u16 duration;
    bool duration_mandatory; u32 flags; u8 mac_addr[6], mac_addr_mask[6], bssid[6]; bool no_cck; struct cfg80211_scan_6ghz_params *scan_6ghz_params; u32 n_6ghz_params;
    struct ieee80211_channel *channels[64]; };
struct cfg80211_scan_6ghz_params { u32 short_ssid, channel_idx; u8 bssid[6]; bool unsolicited_probe, short_ssid_valid, psc_no_listen; s8 psd_20; };
struct cfg80211_sched_scan_request { struct cfg80211_ssid *ssids; int n_ssids; u32 n_channels, flags; const u8 *ie; size_t ie_len;
    struct cfg80211_match_set *match_sets; int n_match_sets; struct cfg80211_sched_scan_plan *scan_plans; int n_scan_plans; struct ieee80211_channel *channels[]; };
struct survey_info { struct ieee80211_channel *channel; u32 filled; s8 noise; };
enum { SURVEY_INFO_NOISE_DBM = 1 };
struct ieee80211_scan_ies { const u8 *ies[NUM_NL80211_BANDS]; size_t len[NUM_NL80211_BANDS]; const u8 *common_ies; size_t common_ie_len; };
struct ieee80211_scan_request { struct ieee80211_scan_ies ies; struct cfg80211_scan_request req; };
struct cfg80211_bitrate_mask { struct { u32 legacy; u8 ht_mcs[10]; u16 vht_mcs[8], he_mcs[8]; enum nl80211_he_gi he_gi; u8 he_ltf; } control[NUM_NL80211_BANDS]; };
struct cfg80211_sar_freq_ranges { u32 start_freq, end_freq; };
struct cfg80211_sar_capa { int type; u32 num_freq_ranges; const struct cfg80211_sar_freq_ranges *freq_ranges; };
struct cfg80211_sar_sub_specs { s32 power; u32 freq_range_index; };
struct cfg80211_sar_specs { int type; u32 num_sub_specs; struct cfg80211_sar_sub_specs sub_specs[]; };
struct rate_info { u8 flags, bw, mcs, nss, he_gi, he_dcm, he_ru_alloc, eht_gi; u16 legacy; };
struct station_info { struct rate_info txrate; u64 filled; };
struct regulatory_request { enum nl80211_reg_initiator initiator; char alpha2[2]; enum nl80211_dfs_regions dfs_region; };
struct ieee80211_regdomain { char alpha2[3]; };
struct wiphy_iftype_ext_capab { enum nl80211_iftype iftype; const u8 *extended_capabilities, *extended_capabilities_mask; u8 extended_capabilities_len; u16 eml_capabilities, mld_capa_and_ops; };
struct wiphy_wowlan_support { int d; };
struct ieee80211_iface_limit { u16 max, types; };
struct ieee80211_iface_combination { const struct ieee80211_iface_limit *limits; u32 num_different_channels; u16 max_interfaces;
    u8 n_limits; bool beacon_int_infra_match; };
struct wiphy { struct ieee80211_supported_band *bands[NUM_NL80211_BANDS]; u32 interface_modes, flags, features, regulatory_flags, rts_threshold;
    u32 available_antennas_tx, available_antennas_rx; int max_scan_ssids; u16 max_scan_ie_len; const struct wiphy_wowlan_support *wowlan;
    const struct cfg80211_sar_capa *sar_capa; const struct ieee80211_iface_combination *iface_combinations; int n_iface_combinations;
    int max_sched_scan_ssids, max_match_sets; u32 max_sched_scan_ie_len; struct device dev; char name[8]; u8 perm_addr[6];
    struct { u64 vif, peer; } tid_config_support; u16 max_remain_on_channel_duration; const struct wiphy_iftype_ext_capab *iftype_ext_capab; unsigned num_iftype_ext_capab;
    const struct ieee80211_regdomain *regd; void (*reg_notifier)(struct wiphy *, struct regulatory_request *); void *priv; };
enum { REGULATORY_STRICT_REG = 1, REGULATORY_COUNTRY_IE_IGNORE = 2 };
#define wiphy_name(w) ((w)->name)
#define wiphy_dev(w) (&(w)->dev)
#define wiphy_ext_feature_set(w, f) ((void)(w))
enum { WIPHY_FLAG_SUPPORTS_TDLS = 1, WIPHY_FLAG_TDLS_EXTERNAL_SETUP = 2, WIPHY_FLAG_AP_UAPSD = 4, WIPHY_FLAG_HAS_CHANNEL_SWITCH = 8,
    WIPHY_FLAG_SUPPORTS_EXT_KEK_KCK = 16, WIPHY_FLAG_SPLIT_SCAN_6GHZ = 32, WIPHY_FLAG_DISABLE_WEXT = 64, WIPHY_FLAG_SUPPORTS_MLO = 128 };
enum { WIPHY_WOWLAN_MAGIC_PKT = 1, WIPHY_WOWLAN_DISCONNECT = 2 };

/* interface, station, keys */
struct ieee80211_conf { u32 flags; struct cfg80211_chan_def chandef; };
struct ieee80211_vif; struct ieee80211_bss_conf; struct ieee80211_sta; struct ieee80211_tx_control; struct ieee80211_key_conf;
struct ieee80211_tx_queue_params; struct ieee80211_hw;
enum set_key_cmd { SET_KEY, DISABLE_KEY };
enum ieee80211_ampdu_mlme_action { IEEE80211_AMPDU_RX_START, IEEE80211_AMPDU_RX_STOP, IEEE80211_AMPDU_TX_START,
    IEEE80211_AMPDU_TX_STOP_CONT, IEEE80211_AMPDU_TX_STOP_FLUSH, IEEE80211_AMPDU_TX_STOP_FLUSH_CONT, IEEE80211_AMPDU_TX_OPERATIONAL };
enum { IEEE80211_AMPDU_TX_START_IMMEDIATE = 1 };
struct ieee80211_ampdu_params { enum ieee80211_ampdu_mlme_action action; struct ieee80211_sta *sta; u16 tid, ssn, buf_size; bool amsdu; u16 timeout; };
/* typed: the calls our program makes; void *: calls only the kernel would make */
struct ieee80211_ops {
    int (*start)(struct ieee80211_hw *); void (*stop)(struct ieee80211_hw *, bool);
    void (*tx)(struct ieee80211_hw *, struct ieee80211_tx_control *, struct sk_buff *);
    int (*config)(struct ieee80211_hw *, int radio, u32);
    int (*add_interface)(struct ieee80211_hw *, struct ieee80211_vif *);
    void (*remove_interface)(struct ieee80211_hw *, struct ieee80211_vif *);
    void (*configure_filter)(struct ieee80211_hw *, unsigned, unsigned *, u64);
    void (*vif_cfg_changed)(struct ieee80211_hw *, struct ieee80211_vif *, u64);
    void (*link_info_changed)(struct ieee80211_hw *, struct ieee80211_vif *, struct ieee80211_bss_conf *, u64);
    int (*start_ap)(struct ieee80211_hw *, struct ieee80211_vif *, struct ieee80211_bss_conf *);
    void (*stop_ap)(struct ieee80211_hw *, struct ieee80211_vif *, struct ieee80211_bss_conf *);
    int (*conf_tx)(struct ieee80211_hw *, struct ieee80211_vif *, unsigned, u16, const struct ieee80211_tx_queue_params *);
    int (*sta_state)(struct ieee80211_hw *, struct ieee80211_vif *, struct ieee80211_sta *, enum ieee80211_sta_state, enum ieee80211_sta_state);
    int (*set_key)(struct ieee80211_hw *, enum set_key_cmd, struct ieee80211_vif *, struct ieee80211_sta *, struct ieee80211_key_conf *);
    int (*ampdu_action)(struct ieee80211_hw *, struct ieee80211_vif *, struct ieee80211_ampdu_params *);
    int (*set_tim)(struct ieee80211_hw *, struct ieee80211_sta *, bool);
    void *add_chanctx, *remove_chanctx, *change_chanctx, *assign_vif_chanctx, *unassign_vif_chanctx, *switch_vif_chanctx, *wake_tx_queue,
        *change_interface, *get_survey, *sw_scan_start, *sw_scan_complete, *set_rts_threshold, *sta_statistics, *flush, *set_bitrate_mask,
        *set_antenna, *get_antenna, *reconfig_complete, *hw_scan, *cancel_hw_scan, *channel_switch_beacon, *remain_on_channel,
        *cancel_remain_on_channel, *link_sta_rc_update, *set_sar_specs, *set_tid_config, *can_activate_links, *change_vif_links,
        *change_sta_links, *rfkill_poll;
};
#define ieee80211_emulate_add_chanctx NULL
#define ieee80211_emulate_remove_chanctx NULL
#define ieee80211_emulate_change_chanctx NULL
#define ieee80211_emulate_switch_vif_chanctx NULL
enum { BSS_CHANGED_ASSOC = 1, BSS_CHANGED_BSSID = 2, BSS_CHANGED_BEACON_INT = 4, BSS_CHANGED_BEACON = 8, BSS_CHANGED_BEACON_ENABLED = 16,
    BSS_CHANGED_CQM = 32, BSS_CHANGED_MU_GROUPS = 64, BSS_CHANGED_ERP_SLOT = 128, BSS_CHANGED_PS = 256,
    BSS_CHANGED_ARP_FILTER = 512, BSS_CHANGED_HE_BSS_COLOR = 1024, BSS_CHANGED_P2P_PS = 2048, BSS_CHANGED_TPE = 4096 };
enum { FIF_ALLMULTI = 1, FIF_OTHER_BSS = 2, FIF_FCSFAIL = 4, FIF_BCN_PRBRESP_PROMISC = 8, FIF_PROBE_REQ = 16 };

struct ieee80211_hw { struct ieee80211_conf conf; struct wiphy *wiphy; void *priv; u16 queues; int extra_tx_headroom, sta_data_size,
    vif_data_size, txq_data_size, chanctx_data_size; u8 uapsd_max_sp_len, radiotap_mcs_details; u16 radiotap_vht_details, max_rx_aggregation_subframes, max_tx_aggregation_subframes; };
#define ieee80211_hw_set(hw, f) ((void)(hw))
#define ieee80211_hw_check(hw, f) 0
#define SET_IEEE80211_DEV(hw, d) ((void)(hw))
#define SET_IEEE80211_PERM_ADDR(hw, a) memcpy((hw)->wiphy->perm_addr, a, 6)
struct ieee80211_mu_group_data { u8 membership[8], position[16]; };
struct ieee80211_parsed_tpe_eirp { bool valid; s8 power[5]; u8 count; };
struct ieee80211_parsed_tpe_psd { bool valid; s8 power[16]; u8 count, n; };
struct ieee80211_parsed_tpe { struct ieee80211_parsed_tpe_eirp max_local[2], max_reg_client[2]; struct ieee80211_parsed_tpe_psd psd_local[2], psd_reg_client[2]; };
struct ieee80211_chan_req { struct cfg80211_chan_def oper; };
struct ieee80211_bss_conf { const u8 *bssid; u8 addr[6], transmitter_bssid[6], bssid_index, link_id, dtim_period; u16 beacon_int;
    bool use_short_slot, he_support, eht_support, nontransmitted, csa_active, enable_beacon, mu_mimo_owner;
    struct { u8 color; bool enabled; } he_bss_color; struct { u32 params; __le16 nss_set; } he_oper; struct ieee80211_mu_group_data mu_group;
    struct ieee80211_chan_req chanreq; struct ieee80211_p2p_noa_attr p2p_noa_attr; struct ieee80211_parsed_tpe tpe; enum ieee80211_ap_reg_power power_type;
    u32 basic_rates; s32 cqm_rssi_thold; u32 cqm_rssi_hyst; struct ieee80211_vif *vif; };
struct ieee80211_vif_cfg { bool assoc, ps; u16 aid; u8 ssid[32], ap_addr[6]; size_t ssid_len; __be32 arp_addr_list[4]; };
struct ieee80211_txq { struct ieee80211_vif *vif; struct ieee80211_sta *sta; u8 tid, ac; u8 drv_priv[64] __aligned(8); };
struct ieee80211_vif { enum nl80211_iftype type; struct ieee80211_bss_conf bss_conf; struct ieee80211_bss_conf *link_conf[IEEE80211_MLD_MAX_NUM_LINKS]; u16 valid_links, active_links;
    struct ieee80211_vif_cfg cfg; u8 addr[6]; bool p2p; u32 driver_flags; struct ieee80211_txq *txq; u8 drv_priv[8192] __aligned(8); };
struct ieee80211_link_sta { struct ieee80211_sta *sta; u8 addr[6], link_id; u32 supp_rates[NUM_NL80211_BANDS]; struct ieee80211_sta_ht_cap ht_cap; struct ieee80211_sta_vht_cap vht_cap;
    struct ieee80211_sta_he_cap he_cap; struct ieee80211_sta_eht_cap eht_cap;
    enum ieee80211_sta_rx_bandwidth bandwidth; u8 rx_nss; int smps_mode; struct { u16 max_amsdu_len, max_rc_amsdu_len; } agg; };
struct ieee80211_sta { u8 addr[6]; u16 aid; bool wme, tdls, mlo; u8 max_sp, max_amsdu_subframes; struct ieee80211_link_sta deflink; struct ieee80211_link_sta *link[IEEE80211_MLD_MAX_NUM_LINKS]; u16 valid_links;
    struct ieee80211_txq *txq[17]; u8 drv_priv[8192] __aligned(8); };
struct ieee80211_key_conf { void *d; atomic64_t tx_pn; u32 cipher; u8 icv_len, iv_len, hw_key_idx; s8 keyidx, link_id; u32 flags; u8 keylen; u8 key[32]; };
struct ieee80211_tx_queue_params { u16 txop, cw_min, cw_max; u8 aifs; bool acm, uapsd, mu_edca; struct ieee80211_he_mu_edca_param_ac_rec mu_edca_param_rec; };
struct ieee80211_chanctx_conf { struct cfg80211_chan_def def, min_def; u8 rx_chains_static, rx_chains_dynamic; u8 drv_priv[64] __aligned(8); };
struct ieee80211_vif_chanctx_switch { struct ieee80211_vif *vif; struct ieee80211_bss_conf *link_conf; struct ieee80211_chanctx_conf *old_ctx, *new_ctx; };
struct cfg80211_tid_cfg { u64 mask; u16 tids; enum nl80211_tid_config ampdu, amsdu; };
struct cfg80211_tid_config { u32 n_tid_conf; struct cfg80211_tid_cfg tid_conf[]; };
struct ieee80211_tx_control { struct ieee80211_sta *sta; };
struct ieee80211_tx_info {
    u32 flags; u8 band, hw_queue;
    struct { struct ieee80211_vif *vif; struct ieee80211_key_conf *hw_key; u32 flags; bool use_rts, short_preamble, use_cts_prot; } control;
    union { struct { void *status_driver_data[2]; } status; void *driver_data[2]; };
};
#define IEEE80211_SKB_CB(s) ((struct ieee80211_tx_info *)(void *)(s)->cb)
_Static_assert(sizeof(struct ieee80211_tx_info) <= 64, "tx info");
struct ieee80211_rx_status { u64 mactime, boottime_ns; u32 flag; u16 freq; u8 enc_flags, encoding, bw, rate_idx, nss, he_gi, he_ru; struct { u8 gi, ru; } eht; bool link_valid; u8 link_id; s8 signal; u8 chains; s8 chain_signal[4];
    u8 band; u32 ampdu_reference; };
#define IEEE80211_SKB_RXCB(s) ((struct ieee80211_rx_status *)(void *)(s)->cb)
enum { RX_ENC_FLAG_SHORT_GI = 1, RX_ENC_FLAG_LDPC = 2, RX_ENC_FLAG_STBC_MASK = 4 };

static inline int ieee80211_channel_to_frequency(int c, enum nl80211_band b)
{ return b == NL80211_BAND_6GHZ ? (c == 2 ? 5935 : 5950 + 5 * c) : b == NL80211_BAND_2GHZ ? (c == 14 ? 2484 : 2407 + 5 * c) : 5000 + 5 * c; }
static inline bool cfg80211_ssid_eq(struct cfg80211_ssid *a, struct cfg80211_ssid *b)
{ return a->ssid_len == b->ssid_len && !memcmp(a->ssid, b->ssid, a->ssid_len); }
static inline int cfg80211_get_ies_channel_number(const u8 *ie, size_t n, enum nl80211_band b)
{ size_t i; (void)b; for (i = 0; i + 2 < n; i += 2u + ie[i + 1]) { if (ie[i] == 3) return ie[i + 2]; if (ie[i] == 61) return ie[i + 2]; } return -1; }
static inline void ieee80211_tx_info_clear_status(struct ieee80211_tx_info *i) { memset(&i->status, 0, sizeof(i->status)); }
#define ieee80211_vif_is_mld(v) 0
static inline bool ieee80211_vif_is_mesh(struct ieee80211_vif *v) { return v->type == NL80211_IFTYPE_MESH_POINT; }

/* what the rest of our program provides */
struct sk_buff *ieee80211_beacon_get_tim(struct ieee80211_hw *, struct ieee80211_vif *, u16 *tim, u16 *len, u32 link);
struct sk_buff *ieee80211_proberesp_get(struct ieee80211_hw *, struct ieee80211_vif *);
struct sk_buff *ieee80211_pspoll_get(struct ieee80211_hw *, struct ieee80211_vif *);
struct sk_buff *ieee80211_nullfunc_get(struct ieee80211_hw *, struct ieee80211_vif *, int link, bool qos);
struct sk_buff *ieee80211_probereq_get(struct ieee80211_hw *, const u8 *addr, const u8 *ssid, size_t n, size_t extra);
struct ieee80211_sta *ieee80211_find_sta(struct ieee80211_vif *, const u8 *addr);
struct ieee80211_sta *ieee80211_find_sta_by_ifaddr(struct ieee80211_hw *, const u8 *addr, const u8 *local);
void ieee80211_iterate_stations_atomic(struct ieee80211_hw *, void (*)(void *, struct ieee80211_sta *), void *);
void ieee80211_iterate_active_interfaces_atomic(struct ieee80211_hw *, u32, void (*)(void *, u8 *, struct ieee80211_vif *), void *);
void ieee80211_tx_status_irqsafe(struct ieee80211_hw *, struct sk_buff *);
void ieee80211_rx_irqsafe(struct ieee80211_hw *, struct sk_buff *);
static inline void ieee80211_rx_napi(struct ieee80211_hw *h, void *s, struct sk_buff *b, void *n) { (void)s; (void)n; ieee80211_rx_irqsafe(h, b); }
static inline void ieee80211_free_txskb(struct ieee80211_hw *h, struct sk_buff *s) { (void)h; compat_free_skb(s); }
static inline struct sk_buff *ieee80211_tx_dequeue(struct ieee80211_hw *h, struct ieee80211_txq *q) { (void)h; (void)q; return NULL; }
static inline void ieee80211_txq_get_depth(struct ieee80211_txq *q, unsigned long *f, unsigned long *b) { (void)q; *f = 0; if (b) *b = 0; }
static inline int ieee80211_start_tx_ba_session(struct ieee80211_sta *s, u16 tid, u16 t) { (void)s; (void)tid; (void)t; return -EINVAL; }
#define ieee80211_vif_type_p2p(v) ((v)->type)
static inline void ieee80211_stop_tx_ba_cb_irqsafe(struct ieee80211_vif *v, const u8 *a, u16 t) { (void)v; (void)a; (void)t; }
static inline void ieee80211_connection_loss(struct ieee80211_vif *v) { (void)v; }
static inline void ieee80211_cqm_rssi_notify(struct ieee80211_vif *v, enum nl80211_cqm_rssi_threshold_event e, s32 l, gfp_t g) { (void)v; (void)e; (void)l; (void)g; }
extern bool nbt89_restart;   /* nbtwifi89.c ends then */
static inline void ieee80211_restart_hw(struct ieee80211_hw *h) { (void)h; nbt89_restart = true; compat_log("err", "chip asks for a restart\n"); }
static inline void ieee80211_scan_completed(struct ieee80211_hw *h, struct cfg80211_scan_info *i) { (void)h; (void)i; }
static inline void ieee80211_stop_queues(struct ieee80211_hw *h) { (void)h; }
static inline void ieee80211_wake_queues(struct ieee80211_hw *h) { (void)h; }
static inline void ieee80211_request_smps(struct ieee80211_vif *v, u32 l, enum ieee80211_smps_mode m) { (void)v; (void)l; (void)m; }
static inline int ieee80211_register_hw(struct ieee80211_hw *h) { (void)h; return 0; }
static inline void ieee80211_unregister_hw(struct ieee80211_hw *h) { (void)h; }
static inline u32 cfg80211_calculate_bitrate(struct rate_info *r) { (void)r; return 0; }
static inline struct ieee80211_hw *wiphy_to_ieee80211_hw(struct wiphy *w) { return w->priv; }
static inline int regulatory_hint(struct wiphy *w, const char *a) { (void)w; (void)a; return 0; }
#define ieee80211_iter_keys_rcu(h, v, f, d) do { (void)(h); (void)(v); (void)(f); (void)(d); } while (0)
#define ieee80211_iter_keys(h, v, f, d) ieee80211_iter_keys_rcu(h, v, f, d)
#define ieee80211_queue_work(h, w) ((void)(h), compat_queue(w, 0))
#define ieee80211_queue_delayed_work(h, w, d) ((void)(h), compat_queue(&(w)->work, d))

/* ---- calls that rtw88 does not have. We are an access point on one channel: no links (MLO), no scans, no other channel for a while */
struct ieee80211_hw *ieee80211_alloc_hw(size_t priv, const struct ieee80211_ops *ops);
void ieee80211_free_hw(struct ieee80211_hw *);
#define ieee80211_tu_to_usec(t) ((unsigned long)(t) * 1024)
static inline bool cfg80211_channel_is_psc(struct ieee80211_channel *c) { return c->band == NL80211_BAND_6GHZ && ((c->center_freq - 5950) / 5) % 16 == 5; }
static inline void cfg80211_chandef_create(struct cfg80211_chan_def *d, struct ieee80211_channel *c, int type)
{ (void)type; memset(d, 0, sizeof(*d)); d->chan = c; d->width = NL80211_CHAN_WIDTH_20_NOHT; d->center_freq1 = c->center_freq; }
static inline u16 ieee80211_vif_usable_links(const struct ieee80211_vif *v) { return v->valid_links; }
static inline int ieee80211_set_active_links(struct ieee80211_vif *v, u16 l) { (void)v; (void)l; return -EOPNOTSUPP; }
static inline void ieee80211_stop_tx_ba_session(struct ieee80211_sta *s, u16 tid) { (void)s; (void)tid; }
/* the queues of mac80211: ap.c sends every frame at once and keeps those of sleeping stations itself */
static inline struct sk_buff *ieee80211_tx_dequeue_ni(struct ieee80211_hw *h, struct ieee80211_txq *q) { (void)h; (void)q; return NULL; }
static inline struct ieee80211_txq *ieee80211_next_txq(struct ieee80211_hw *h, u8 ac) { (void)h; (void)ac; return NULL; }
static inline void ieee80211_return_txq(struct ieee80211_hw *h, struct ieee80211_txq *q, bool force) { (void)h; (void)q; (void)force; }
static inline void ieee80211_schedule_txq(struct ieee80211_hw *h, struct ieee80211_txq *q) { (void)h; (void)q; }
static inline void ieee80211_txq_schedule_start(struct ieee80211_hw *h, u8 ac) { (void)h; (void)ac; }
static inline void ieee80211_txq_schedule_end(struct ieee80211_hw *h, u8 ac) { (void)h; (void)ac; }
static inline void ieee80211_purge_tx_queue(struct ieee80211_hw *h, struct sk_buff_head *q) { (void)h; skb_queue_purge(q); }
/* a station that sleeps or wakes: ap.c sees it in the frames themselves */
static inline int ieee80211_sta_ps_transition(struct ieee80211_sta *s, bool on) { (void)s; (void)on; return 0; }
static inline void ieee80211_sta_pspoll(struct ieee80211_sta *s) { (void)s; }
static inline void ieee80211_sta_uapsd_trigger(struct ieee80211_sta *s, u8 tid) { (void)s; (void)tid; }
static inline void ieee80211_ready_on_channel(struct ieee80211_hw *h) { (void)h; }
static inline void ieee80211_remain_on_channel_expired(struct ieee80211_hw *h) { (void)h; }
static inline bool ieee80211_beacon_cntdwn_is_complete(struct ieee80211_vif *v, unsigned link) { (void)v; (void)link; return true; }
static inline void ieee80211_csa_finish(struct ieee80211_vif *v, unsigned link) { (void)v; (void)link; }
static inline void wiphy_rfkill_start_polling(struct wiphy *w) { (void)w; }
static inline void wiphy_rfkill_stop_polling(struct wiphy *w) { (void)w; }
static inline void wiphy_rfkill_set_hw_state(struct wiphy *w, bool b) { (void)w; (void)b; }
#define _ieee80211_set_sband_iftype_data(b, d, n) ((b)->iftype_data = (d), (b)->n_iftype_data = (n))
#endif
