/* compat.c's request_firmware_nowait(): the driver must get the whole firmware file, whatever its size. The RTL8822B's has
 * 161 KB; a reader that stops at 64 KB hands the driver a file that its own size check refuses. Made-up files of awkward sizes
 * first, then the real ones of deps/ (tools/get_deps.py; with --tests they are not there and that part is left out).
 *   fw_test <folder for made-up files> <folder with the firmware> */
#include <unistd.h>
#include "main.h"
#include "fw.h"

static const struct firmware *got; static int calls, bad;
static void cb(const struct firmware *fw, void *ctx) { got = fw; ++calls; (void)ctx; }
#define OK(x, ...) do { int r_ = (x); printf("%s ", r_ ? "  ok  " : "BAD   "); printf(__VA_ARGS__); printf("\n"); bad |= !r_; } while (0)
static u8 *whole(const char *path, size_t *n)
{
    FILE *h = fopen(path, "rb"); u8 *b; long size;   /* not fstat(): on Linux <sys/stat.h> brings the kernel's own u64 types along */
    if (!h || fseek(h, 0, SEEK_END) || (size = ftell(h)) < 0 || fseek(h, 0, SEEK_SET)) { if (h) fclose(h); return NULL; }
    b = malloc((size_t)size + 1); *n = fread(b, 1, (size_t)size + 1, h); fclose(h);
    return b;
}
/* loads <dir>/<name> the driver's way ("rtw88/<name>") and compares with the file itself; 0: not there */
static int load(const char *dir, const char *name, size_t *size)
{
    char path[600], asked[100]; size_t n = 0; u8 *b; int same;
    snprintf(path, sizeof path, "%s/%s", dir, name); snprintf(asked, sizeof asked, "rtw88/%s", name);
    b = whole(path, &n);
    setenv("NBTWIFI_FW", dir, 1); got = NULL; calls = 0;
    request_firmware_nowait(NULL, true, asked, NULL, 0, NULL, cb);
    if (!b) { OK(calls == 1 && !got, "%s is not there: the driver is told so, once", name); return 0; }
    same = calls == 1 && got && got->size == n && !memcmp(got->data, b, n);
    OK(same, "%s: the driver gets all %u bytes of the file, unchanged%s", name, (unsigned)n, same ? "" : " (NOT)");
    if (same) OK(got->data[n] == 0, "%s: the byte after the last one can be read and is 0", name);   /* ASan: reading past the memory would stop here */
    *size = n; free(b);
    if (got && strcmp(name, "rtw8822b_fw.bin")) { free((void *)got->data); free((void *)got); got = NULL; }   /* the RTL8822B's is looked at once more */
    return same;
}
int main(int argc, char **argv)
{
    static const unsigned sizes[] = { 1, 31898, 65535, 65536, 65537, 131071, 131072, 131073, 161240, 300000 };
    static const char *const old[] = { "rtw8821a_fw.bin", "rtw8812a_fw.bin", "rtw8723d_fw.bin" };
    char path[600]; size_t n = 0; unsigned i, k;
    if (argc < 3) return 2;
    for (i = 0; i < ARRAY_SIZE(sizes); ++i) {
        FILE *h; snprintf(path, sizeof path, "%s/made_up_fw.bin", argv[1]); h = fopen(path, "wb");
        if (!h) { printf("BAD    cannot write %s\n", path); return 1; }
        for (k = 0; k < sizes[i]; ++k) fputc((int)((k * 2654435761u) >> 24), h);
        fclose(h);
        if (!load(argv[1], "made_up_fw.bin", &n) || n != sizes[i]) bad = 1;
    }
    remove(path);
    load(argv[1], "made_up_fw.bin", &n);   /* gone now */
    for (i = 0; i < ARRAY_SIZE(old); ++i) {
        snprintf(path, sizeof path, "%s/%s", argv[2], old[i]);
        if (access(path, R_OK)) { printf("       not checked: %s is not in %s\n", old[i], argv[2]); continue; }
        if (load(argv[2], old[i], &n)) OK(n < 65536, "%s: under 64 KB, read in one go as it always was", old[i]);
    }
    snprintf(path, sizeof path, "%s/rtw8822b_fw.bin", argv[2]);
    if (access(path, R_OK)) printf("       not checked: rtw8822b_fw.bin is not in %s\n", argv[2]);
    else if (load(argv[2], "rtw8822b_fw.bin", &n)) {   /* the sum that mac.c's check_firmware_size() makes before it loads the chip */
        const struct rtw_fw_hdr *h = (const void *)got->data;
        u32 d = le32_to_cpu(h->dmem_size) + FW_HDR_CHKSUM_SIZE, m = le32_to_cpu(h->imem_size) + FW_HDR_CHKSUM_SIZE, e = (h->mem_usage & BIT(4)) ? le32_to_cpu(h->emem_size) + FW_HDR_CHKSUM_SIZE : 0;
        OK(n > 65536, "rtw8822b_fw.bin: more than 64 KB (%u bytes)", (unsigned)n);
        OK(FW_HDR_SIZE + d + m + e == got->size, "rtw8822b_fw.bin: its header counts %u + %u + %u + %u bytes, the size the driver got: the driver's check lets it through", FW_HDR_SIZE, d, m, e);
        OK(FW_HDR_SIZE + d + m + e != 65536, "... and would not, cut at 64 KB");
        free((void *)got->data); free((void *)got);
    }
    printf(bad ? "ERRORS\n" : "ALL GOOD\n"); return bad;
}
