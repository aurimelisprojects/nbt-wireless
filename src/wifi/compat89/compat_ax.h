/* What rtw89 needs from the Linux kernel beside ../compat/compat.h (which rtw88 uses as well). Written for this project; contains no
 * kernel code. Still one thread: a place that waits for the chip's answer reads the USB itself, see compat_wait(). */
#ifndef NBT_COMPAT_AX_H
#define NBT_COMPAT_AX_H
#include "../compat/compat.h"

/* ---- compiler */
#if !defined(_SSIZE_T) && !defined(__ssize_t_defined)   /* the car's headers here have none; the tests' computer has it */
typedef int compat_ssize_t;
#define ssize_t compat_ssize_t
#endif
#define __counted_by(x)
#define __acquires(x)
#define __releases(x)
#define __acquire(x) do { } while (0)
#define __release(x) do { } while (0)
#define __bitwise
#define __struct_group_(...) __VA_ARGS__
#define __always_inline inline
#define __cold
#define __ro_after_init
#define struct_group(name, ...) union { struct { __VA_ARGS__ }; struct { __VA_ARGS__ } name; }
#define struct_group_attr(name, attrs, ...) union { struct { __VA_ARGS__ } attrs; struct { __VA_ARGS__ } attrs name; }
#define struct_size_t(t, m, n) (sizeof(t) + sizeof(((t *)0)->m[0]) * (n))
#define flex_array_size(p, m, n) (sizeof((p)->m[0]) * (n))
#define BUILD_BUG_ON_ZERO(e) ((int)(sizeof(struct { int : (-!!(e)); })))
/* rtw89 also asks about things clang does not call constant */
#undef BUILD_BUG_ON
#define BUILD_BUG_ON(c) ((void)sizeof(char[1 - 2 * !!(c)]))
#define BUILD_BUG_ON_MSG(c, m) BUILD_BUG_ON(c)
#define BUILD_BUG() do { } while (0)
#define __stringify_1(x) #x
#define __stringify(x) __stringify_1(x)
#define container_of_const container_of
#define PTR_IF(c, p) ((c) ? (p) : NULL)
#define sizeof_field(t, m) sizeof(((t *)0)->m)
#define DECLARE_FLEX_ARRAY(t, n) t n[0]
#define MAX_ERRNO 4095
#define IS_ERR(p) ((uintptr_t)(p) >= (uintptr_t)-MAX_ERRNO)
#define IS_ERR_OR_NULL(p) (!(p) || IS_ERR(p))
#define PTR_ERR(p) ((long)(intptr_t)(p))
#define ERR_PTR(e) ((void *)(intptr_t)(e))
#ifndef EPERM
#define EPERM 1
#endif
#ifndef ESRCH
#define ESRCH 3
#endif
#ifndef EAGAIN
#define EAGAIN 11
#endif
#ifndef EFAULT
#define EFAULT 14
#endif
#ifndef ENODATA
#define ENODATA 61
#endif
#ifndef ENOLINK
#define ENOLINK 67
#endif
#ifndef EKEYREJECTED
#define EKEYREJECTED 129
#endif

/* ---- numbers */
typedef u64 __be64;
#define S16_MAX 32767
#define S16_MIN (-32768)
#define S32_MAX 2147483647
#define S32_MIN (-S32_MAX - 1)
#define U64_MAX (~0ULL)
#define be16_to_cpu(x) ((u16)__builtin_bswap16((u16)(x)))
#define be32_to_cpu(x) ((u32)__builtin_bswap32((u32)(x)))
#define cpu_to_be32(x) ((u32)__builtin_bswap32((u32)(x)))
#define htons(x) cpu_to_be16(x)
#define ntohs(x) be16_to_cpu(x)
#define __cpu_to_le32 cpu_to_le32
#define le64_to_cpup(p) (*(const u64 *)(p))
#define round_down(x, y) ((x) & ~((__typeof__(x))((y) - 1)))
#define roundup(x, y) ((((x) + ((y) - 1)) / (y)) * (y))
#define ALIGN_DOWN(x, a) ((x) & ~((__typeof__(x))(a) - 1))
#define DIV_ROUND_DOWN_ULL(a, b) ((unsigned long long)(a) / (b))
#define DIV_ROUND_UP_ULL(a, b) (((unsigned long long)(a) + (b) - 1) / (b))
#define roundup_u64(x, y) ((((u64)(x) + (y) - 1) / (y)) * (y))
#define umin(a, b) ((unsigned)(a) < (unsigned)(b) ? (unsigned)(a) : (unsigned)(b))
#define typecheck(t, x) 1
#define DIV_ROUND_CLOSEST(x, d) (((x) > 0) == ((d) > 0) ? ((x) + (d) / 2) / (d) : ((x) - (d) / 2) / (d))
#define mult_frac(x, n, d) ((x) / (d) * (n) + (x) % (d) * (n) / (d))
#define div64_u64(a, b) ((u64)(a) / (u64)(b))
#define div_s64(a, b) ((s64)(a) / (b))
#define div_u64_rem(a, b, r) (*(r) = (u32)((u64)(a) % (b)), (u64)(a) / (b))
#define min_not_zero(x, y) ({ __typeof__(x) x3_ = (x); __typeof__(y) y3_ = (y); x3_ == 0 ? y3_ : y3_ == 0 ? x3_ : x3_ < y3_ ? x3_ : y3_; })
#define in_range(v, start, len) ((v) >= (start) && (v) < (start) + (len))
#define FIELD_PREP_CONST(m, v) (((unsigned long long)(v) << COMPAT_SHIFT(m)) & (m))
#define FIELD_MAX(m) ((m) >> COMPAT_SHIFT(m))
#define FIELD_FIT(m, v) (!(((unsigned long long)(v) << COMPAT_SHIFT(m)) & ~(unsigned long long)(m)))
#define be32_get_bits(v, m) u32_get_bits(be32_to_cpu(v), m)
#define le64_encode_bits(v, m) ((__le64)u64_encode_bits(v, m))
#define u64_get_bits(v, m) (((u64)(v) & (m)) >> COMPAT_SHIFT(m))
#define le32_and(a) (a)
#define get_unaligned_be16(p) ((u16)(((const u8 *)(p))[0] << 8 | ((const u8 *)(p))[1]))
#define put_unaligned_le16(v, p) do { u16 v_ = (u16)(v); memcpy(p, &v_, 2); } while (0)
#define put_unaligned_le32(v, p) do { u32 v_ = (v); memcpy(p, &v_, 4); } while (0)
#define get_random_u8() ((u8)rand())
#define get_random_u32() ((u32)rand())
#define hweight64(x) __builtin_popcountll(x)
#define fls64(x) ((x) ? 64 - __builtin_clzll(x) : 0)
#define __ffs64(x) ((unsigned)__builtin_ctzll(x))
#define crc32_le(c, p, n) compat_crc32(c, p, n)
u32 compat_crc32(u32 crc, const void *p, size_t n);

#define BITS_TO_BYTES(n) DIV_ROUND_UP(n, 8)

/* ---- bit maps */
#define __test_and_set_bit test_and_set_bit
#define __test_and_clear_bit test_and_clear_bit
#define __assign_bit(n, p, v) do { if (v) set_bit(n, p); else clear_bit(n, p); } while (0)
#define assign_bit __assign_bit
#define find_last_bit(p, n) ({ unsigned long i_ = (n); while (i_ && !test_bit((int)i_ - 1, p)) --i_; i_ ? i_ - 1 : (n); })
static inline bool bitmap_empty(const unsigned long *p, unsigned n) { return find_first_bit(p, n) >= n; }
static inline bool bitmap_full(const unsigned long *p, unsigned n) { return find_first_zero_bit(p, n) >= n; }
static inline unsigned bitmap_weight(const unsigned long *p, unsigned n) { unsigned i, k = 0; for (i = 0; i < n; ++i) k += test_bit((int)i, p); return k; }
static inline void bitmap_fill(unsigned long *p, unsigned n) { unsigned i; for (i = 0; i < n; ++i) set_bit((int)i, p); }
static inline void bitmap_copy(unsigned long *d, const unsigned long *s, unsigned n) { memcpy(d, s, BITS_TO_LONGS(n) * sizeof(long)); }
static inline bool bitmap_andnot(unsigned long *d, const unsigned long *a, const unsigned long *b, unsigned n)
{ unsigned i; unsigned long any = 0; for (i = 0; i < BITS_TO_LONGS(n); ++i) any |= d[i] = a[i] & ~b[i]; return any; }
static inline void bitmap_or(unsigned long *d, const unsigned long *a, const unsigned long *b, unsigned n) { unsigned i; for (i = 0; i < BITS_TO_LONGS(n); ++i) d[i] = a[i] | b[i]; }

/* ---- time */
#define USEC_PER_MSEC 1000L
#define NSEC_PER_USEC 1000L
#define NSEC_PER_MSEC 1000000L
#define time_before(a, b) time_after(b, a)
#define time_after_eq(a, b) ((long)((a) - (b)) >= 0)
#define time_before_eq(a, b) time_after_eq(b, a)
#define time_is_after_jiffies(a) time_before(jiffies, a)
#define secs_to_jiffies(x) ((unsigned long)(x) * HZ)
#define usecs_to_jiffies(x) ((unsigned long)DIV_ROUND_UP(x, 1000))
#define ktime_get() ((ktime_t)compat_ms() * 1000000)
#define ktime_get_boottime_ns() ((u64)compat_ms() * 1000000)
#define ktime_get_ns ktime_get_boottime_ns
#define ktime_get_seconds() ((s64)(compat_ms() / 1000))
#define ktime_sub(a, b) ((a) - (b))
#define ktime_us_delta(a, b) (((a) - (b)) / 1000)
#define ktime_ms_delta(a, b) (((a) - (b)) / 1000000)

/* ---- memory */
#define kvfree(p) free((void *)(p))
#define kvmalloc(n, f) malloc(n)
#define kvzalloc(n, f) calloc(1, n)
#define kzfree(p) free((void *)(p))
#define kfree_sensitive(p) free((void *)(p))
#define kfree_rcu(p, m) free((void *)(p))
#define krealloc(p, n, f) realloc((void *)(p), n)
#define devm_kmemdup(d, p, n, f) kmemdup(p, n, f)
#define devm_kzalloc(d, n, f) calloc(1, n)
#define devm_kcalloc(d, c, n, f) calloc(c, n)
#define devm_kfree(d, p) free((void *)(p))
/* the first byte that is not c, NULL: all are */
static inline void *memchr_inv(const void *p, int c, size_t n) { const u8 *b = p; for (; n; --n, ++b) if (*b != (u8)c) return (void *)b; return NULL; }
/* snprintf that tells what it wrote, not what it would have liked to */
static inline int compat_scnprintf(char *b, size_t n, const char *f, ...)
{ va_list a; int k; if (!n || n > 0x7fffffff) return 0; va_start(a, f); k = vsnprintf(b, n, f, a); va_end(a); return k < 0 ? 0 : k < (int)n ? k : (int)n - 1; }
#define scnprintf compat_scnprintf
#define __GFP_ZERO 0u
#define GFP_DMA32 0u
static inline void *memdup_array(const void *p, size_t c, size_t n) { return kmemdup(p, c * n, 0); }
#define kmemdup_array(p, c, n, f) memdup_array(p, c, n)
#define DEFINE_FREE(...) struct compat_export_dummy
#define __free(x) __attribute__((cleanup(compat_free_##x)))
static inline void compat_free_kfree(void *p) { free(*(void **)p); }
#define strscpy(d, s, ...) ((void)snprintf(d, sizeof(d), "%s", s))

/* ---- locks: one thread */
typedef struct { s64 v; } atomic64_t;
#define atomic64_read(a) ((a)->v)
#define atomic64_set(a, x) ((a)->v = (x))
#define atomic64_inc_return(a) (++(a)->v)
#define atomic_add(n, a) ((a)->v += (n))
#define atomic_sub(n, a) ((a)->v -= (n))
#define atomic_cmpxchg(a, o, n) ({ int c_ = (a)->v; if (c_ == (o)) (a)->v = (n); c_; })
#define atomic_dec_and_test(a) (--(a)->v == 0)
#define atomic_xchg(a, n) ({ int c_ = (a)->v; (a)->v = (n); c_; })
#define guard(x) compat_guard
static inline void compat_guard(void) { }
#define scoped_guard(x, ...) if (1)
typedef struct { int v; } refcount_t;
#define refcount_set(r, n) ((r)->v = (n))
#define refcount_read(r) ((r)->v)
#define refcount_inc(r) (++(r)->v)
#define refcount_inc_not_zero(r) ((r)->v ? ++(r)->v : 0)
#define refcount_dec_and_test(r) (--(r)->v == 0)
struct rcu_head { int d; };
#define RCU_INIT_POINTER(p, v) ((p) = (v))
#define rcu_assign_pointer(p, v) ((p) = (v))
#define rcu_dereference_check(p, c) (p)
#define rcu_replace_pointer(p, v, c) ({ __typeof__(p) o_ = (p); (p) = (v); o_; })
#define rcu_read_lock_held() 1
#define rcu_read_lock_any_held() 1
#define synchronize_rcu() do { } while (0)
#define synchronize_net() do { } while (0)
#define lockdep_is_held(l) 1
#define lockdep_assert(c) do { } while (0)
#define lockdep_assert_once(c) do { } while (0)
#define lockdep_assert_not_held(l) ((void)(l))
#define lockdep_assert_wiphy(w) ((void)(w))
#define lockdep_wiphy_is_held(w) 1
#define spin_lock_irq(l) ((void)(l))
#define spin_unlock_irq(l) ((void)(l))
#define disable_irq_nosync(x) ((void)(x))
#define smp_mb() __sync_synchronize()
#define smp_wmb() __sync_synchronize()

/* The answer comes over USB, and nobody else reads it: compat_wait() does, for at most ms (0: runs the queued work instead, once, for
 * something that is waited for without a limit). What is left of the time, at least 1; 0: it did not come. */
unsigned long compat_wait(struct completion *c, unsigned long ms);
#undef wait_for_completion_timeout
#undef wait_for_completion
#define wait_for_completion_timeout(c, t) compat_wait(c, t)
#define wait_for_completion(c) ((void)compat_wait(c, 0))
#define completion_done(c) ((c)->done != 0)

/* ---- lists */
#define LIST_HEAD(n) struct list_head n = { &(n), &(n) }
#define LIST_POISON1 NULL
#define list_is_last(e, h) ((e)->next == (h))
#define list_is_first(e, h) ((e)->prev == (h))
#define list_last_entry(h, t, m) list_entry((h)->prev, t, m)
#define list_prev_entry(p, m) list_entry((p)->m.prev, __typeof__(*(p)), m)
#define list_next_entry_circular(p, h, m) ((p)->m.next == (h) ? list_first_entry(h, __typeof__(*(p)), m) : list_next_entry(p, m))
#define list_entry_is_head(p, h, m) (&(p)->m == (h))
#define list_for_each_entry_rcu(p, h, m, ...) list_for_each_entry(p, h, m)
#define list_for_each_entry_continue(p, h, m) for (p = list_next_entry(p, m); &p->m != (h); p = list_next_entry(p, m))
#define list_add_tail_rcu list_add_tail
#define list_add_rcu list_add
#define list_del_rcu list_del
#define list_for_each_safe(p, n, h) for (p = (h)->next, n = p->next; p != (h); p = n, n = p->next)
#define list_count_nodes(h) ({ size_t n_ = 0; struct list_head *e_; for (e_ = (h)->next; e_ != (h); e_ = e_->next) ++n_; n_; })
static inline void list_move_tail(struct list_head *n, struct list_head *h) { list_del(n); list_add_tail(n, h); }
static inline void list_move(struct list_head *n, struct list_head *h) { list_del(n); list_add(n, h); }
static inline void list_splice_init(struct list_head *l, struct list_head *h)
{ if (list_empty(l)) return; l->next->prev = h; l->prev->next = h->next; h->next->prev = l->prev; h->next = l->next; INIT_LIST_HEAD(l); }
static inline void list_splice_tail(struct list_head *l, struct list_head *h)
{ if (list_empty(l)) return; l->next->prev = h->prev; h->prev->next = l->next; l->prev->next = h; h->prev = l->prev; }
static inline void list_splice_tail_init(struct list_head *l, struct list_head *h) { list_splice_tail(l, h); INIT_LIST_HEAD(l); }

/* ---- work that belongs to a wiphy */
struct wiphy; struct wiphy_work;
typedef void (*wiphy_work_func_t)(struct wiphy *, struct wiphy_work *);
struct wiphy_work { struct work_struct work; wiphy_work_func_t func; struct wiphy *wiphy; };
struct wiphy_delayed_work { struct wiphy_work work; };
void compat_wiphy_work(struct work_struct *w);
static inline void wiphy_work_init(struct wiphy_work *w, wiphy_work_func_t f) { INIT_WORK(&w->work, compat_wiphy_work); w->func = f; }
static inline void wiphy_work_queue(struct wiphy *y, struct wiphy_work *w) { w->wiphy = y; compat_queue(&w->work, 0); }
static inline void wiphy_work_cancel(struct wiphy *y, struct wiphy_work *w) { (void)y; compat_cancel(&w->work); }
static inline void wiphy_work_flush(struct wiphy *y, struct wiphy_work *w)
{ if (!w->work.pending) return; compat_cancel(&w->work); w->func(y, w); }
#define wiphy_delayed_work_init(w, f) wiphy_work_init(&(w)->work, f)
/* a work that is already queued gets the new time, as cfg80211 does */
static inline void wiphy_delayed_work_queue(struct wiphy *y, struct wiphy_delayed_work *w, unsigned long d)
{ w->work.wiphy = y; compat_cancel(&w->work.work); compat_queue(&w->work.work, d); }
#define wiphy_delayed_work_cancel(y, w) wiphy_work_cancel(y, &(w)->work)
#define wiphy_delayed_work_flush(y, w) wiphy_work_flush(y, &(w)->work)
#define wiphy_delayed_work_pending(y, w) ((w)->work.work.pending)
#define wiphy_lock(w) ((void)(w))
#define wiphy_unlock(w) ((void)(w))
#define delayed_work_pending(w) ((w)->work.pending)
#define work_pending(w) ((w)->pending)
#define mod_delayed_work(q, w, d) ((void)(q), compat_cancel(&(w)->work), compat_queue(&(w)->work, d))
#define cancel_work(w) compat_cancel(w)
#define flush_delayed_work(w) ((void)(w))
#define WQ_MEM_RECLAIM 0
#define WQ_FREEZABLE 0
#define WQ_PERCPU 0
#define alloc_ordered_workqueue(n, f, ...) alloc_workqueue(n, 0, 0)

/* ---- packets */
#define skb_reset_mac_header(s) ((void)(s))
#define skb_get(s) (s)
/* room behind the frame: ours have a fixed size, so it is there or it is not */
static inline int pskb_expand_head(struct sk_buff *s, int head, int tail, gfp_t f) { (void)f; return !head && skb_tailroom(s) >= (unsigned)tail ? 0 : -ENOMEM; }
struct net_device { int d; };
struct napi_struct { int d; };
#define alloc_netdev_dummy(n) ((struct net_device *)calloc(1, sizeof(struct net_device)))
#define free_netdev(n) free(n)
#define netif_napi_add(n, p, f) ((void)(n), (void)(p), (void)(f))
#define netif_napi_del(p) ((void)(p))
#define napi_enable(p) ((void)(p))
#define napi_disable(p) ((void)(p))
#define napi_synchronize(p) ((void)(p))
#define napi_schedule(p) ((void)(p))
#define napi_is_scheduled(p) 1
struct arphdr { __be16 ar_hrd, ar_pro; u8 ar_hln, ar_pln; __be16 ar_op; };
struct iphdr { u8 ihl, tos; __be16 tot_len, id, frag_off; u8 ttl, protocol; __be16 check; __be32 saddr, daddr; };
struct udphdr { __be16 source, dest, len, check; };
enum { ARPHRD_ETHER = 1, ARPOP_REPLY = 2, IPPROTO_ICMP = 1, IPPROTO_UDP = 17 };
static const u8 rfc1042_header[6] = { 0xaa, 0xaa, 3, 0, 0, 0 };
/* where the IP packet begins in a frame of ap.c's data(): behind the 802.11 header, CCMP's 8 bytes and LLC/SNAP. Only our own data frames
 * have skb->protocol set to IP, and the driver looks before it puts anything in front of the frame. */
static inline u8 *compat_ip(const struct sk_buff *s)
{ u8 *p = s->data; return p + ((p[0] & 0x80) ? 26 : 24) + ((p[1] & 0x40) ? 8 : 0) + 8; }
#define ip_hdr(s) ((struct iphdr *)(void *)compat_ip(s))
#define udp_hdr(s) ((struct udphdr *)(void *)(compat_ip(s) + (compat_ip(s)[0] & 15) * 4))
#define ETH_P_IP 0x0800
#define ETH_P_ARP 0x0806
#define ETH_P_IPV6 0x86dd

/* ---- the rest of the computer */
struct dmi_system_id { int (*callback)(const struct dmi_system_id *); const char *ident; struct { u8 slot; const char *substr; } matches[4]; void *driver_data; };
#define dmi_first_match(l) ((void)(l), (const struct dmi_system_id *)NULL)
#define sort(b, n, z, c, s) qsort(b, n, z, c)
#define request_firmware(f, n, d) compat_firmware(f, n)
#define firmware_request_nowarn(f, n, d) compat_firmware(f, n)
#define request_partial_firmware_into_buf(f, n, d, b, s, o) (-EOPNOTSUPP)
int compat_firmware(const struct firmware **fw, const char *name);
#define dev_name(d) "nbt"
#define dev_printk(l, d, ...) compat_log("info", __VA_ARGS__)
#define dev_info_once(d, ...) compat_log("info", __VA_ARGS__)
#define dev_err_once(d, ...) compat_log("err", __VA_ARGS__)
#define dev_warn_once(d, ...) compat_log("warn", __VA_ARGS__)
#define dev_warn_ratelimited dev_warn
#define dev_err_ratelimited dev_err
#define pr_warn(...) compat_log("warn", __VA_ARGS__)
#define pr_info(...) compat_log("info", __VA_ARGS__)
#define dump_stack() do { } while (0)
#define str_enable_disable(x) ((x) ? "enable" : "disable")
#define str_on_off(x) ((x) ? "on" : "off")
#define str_yes_no(x) ((x) ? "yes" : "no")
#define str_read_write(x) ((x) ? "read" : "write")
struct usb_anchor { int d; };
#define USB_DEVICE_AND_INTERFACE_INFO(v, p, c, s, r) .d = (v) << 16 | (p)
#endif
