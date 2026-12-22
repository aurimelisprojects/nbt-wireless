#!/usr/bin/env python3
"""tools/adapter_ids.py against copies of its places, damaged on purpose: an ID missing, two digits swapped, another order, one ID
more, an ID in the other chip's table, a list that is gone or there twice, a driver more or less, a firmware that is not installed.
Every damage has to end in "ADAPTER IDS: ERRORS" and code 1, with the damaged place named and the others still good; the undamaged
copy in "ADAPTER IDS GOOD" and code 0. The repository itself is not changed.

  python3 tests/adapter_ids_test.py [folder]     folder: where the copies are taken from, by default this repository"""
import glob, os, re, shutil, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__)); TOOL = os.path.join(HERE, "..", "tools", "adapter_ids.py")
FROM = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(HERE)
RTW88, D89, F89 = "src/wifi/rtw88", "src/wifi/rtw89/rtw8851bu.c", "src/wifi/rtw89/rtw8851b.c"; D1, D2, NEW, HEADER = RTW88 + "/rtw8821au.c", RTW88 + "/rtw8812au.c", RTW88 + "/rtw9999au.c", RTW88 + "/usb.h"
C, SH, PY = "src/wifi/src/usbio_qnx.c", "src/controller/wireless.sh", "install.py"
# the drivers with their headers and the files that name the firmware; not the big tables of numbers
COPIED = [C, SH, PY, D89, F89] + sorted(os.path.relpath(x, FROM).replace(os.sep, "/") for x in glob.glob(os.path.join(FROM, RTW88, "*.h")) + glob.glob(os.path.join(FROM, RTW88, "rtw*.c")) if not x.endswith(("_table.c", "_table.h")))
GOOD = len([x for x in COPIED if re.search(r"/rtw\w+u\.c$", x)]) + 4      # lines "ok": every driver, the three lists, the firmware
bad = 0


def ok(name, good, more=""):
    global bad
    print(("  ok   " if good else "BAD  ") + name + ((": " + more) if more and not good else "")); bad += 0 if good else 1


def run(name=None, change=None):
    """the tool on a copy, after change (a function: the text of the file name, "" when there is none -> its new text, None: no file);
    code, the output, its BAD lines, and whether the change changed anything"""
    with tempfile.TemporaryDirectory() as d:
        for f in COPIED:
            os.makedirs(os.path.dirname(os.path.join(d, f)), exist_ok=True); shutil.copy(os.path.join(FROM, f), os.path.join(d, f))
        p = os.path.join(d, name or PY); old = ""
        if os.path.isfile(p):
            with open(p, encoding="utf-8", errors="replace") as f: old = f.read()
        new = change(old) if change else old
        if new is None: os.remove(p)
        elif change:
            with open(p, "w", encoding="utf-8") as f: f.write(new)
        r = subprocess.run([sys.executable, TOOL, d], capture_output=True, text=True); out = r.stdout + r.stderr
        return r.returncode, out, [x for x in out.splitlines() if x.startswith("BAD")], new != old


def sub(a, b, flags=0): return lambda t: re.sub(a, b, t, count=1, flags=flags)
def pair(v, p): return r"\{\s*0x%s\s*,\s*0x%s\s*\}" % (v, p)
def entry(v, p): return "\t{ USB_DEVICE_AND_INTERFACE_INFO(0x%s, 0x%s, 0xff, 0xff, 0xff),\n\t  .driver_info = 0 },\n\t{}," % (v, p)      # before the table's end
LINE = r'(?m)^ADAPTERS ?= ?"[^"\n]*".*\n'                                    # the one line of wireless.sh and of install.py
TABLE = r"(?s)static const u16 g_ids_8812a\[\]\[2\]\s*=\s*\{.*?\}\s*;\n?"    # one whole table of usbio_qnx.c
ENTRY = r"\{\s*USB_DEVICE_AND_INTERFACE_INFO\(0x2357, 0x%s,.*?\},[^\n]*\n"   # one entry of a driver's table
# in one of the three places: what is done -> (the change for usbio_qnx.c, the one for both lines, what the tool has to say)
DAMAGE = {
    "an ID missing": (sub(pair("2357", "011e") + r"\s*,?", ""), sub(" 2357:011e", ""), "missing: 2357:011e"),
    "two digits swapped": (sub(r"0x2357(\s*,\s*)0x011e", r"0x2357\g<1>0x01e1"), sub("2357:011e", "2357:01e1"), "missing: 2357:011e; too many: 2357:01e1"),
    "another order": (sub("(%s)(\\s*,\\s*)(%s)" % (pair("0bda", "0811"), pair("0bda", "0820")), r"\3\2\1"), sub("0bda:0811 0bda:0820", "0bda:0820 0bda:0811"), "another order: number 1 is 0bda:0820"),
    "one ID more": (sub(pair("7392", "b611"), "{ 0x7392, 0xb611 }, { 0x1234, 0x5678 }"), sub("7392:b611", "7392:b611 1234:5678"), "too many: 1234:5678"),
    "an ID twice": (sub(pair("7392", "b611"), "{ 0x7392, 0xb611 }, { 0x2357, 0x011e }"), sub("7392:b611", "7392:b611 2357:011e"), "twice: 2357:011e"),
    "the list gone": (sub(TABLE, ""), sub(LINE, ""), "the list is not there"),
    "the list twice": (sub(TABLE, r"\g<0>\g<0>"), sub(LINE, r"\g<0>\g<0>"), "the list is there 2 times"),
    "the file gone": (lambda t: None, lambda t: None, "the file is not there"),
}
# in a driver or its header: what is done -> (file, the change, what the tool has to say, do the three lists then differ from the
# drivers: True all three and each says it, False none is looked at, None some)
SOURCE = {
    "the first driver's table lost an ID": (D1, sub(ENTRY % "011e", "", re.S), "too many: 2357:011e", True),
    "the second driver's table lost an ID": (D2, sub(ENTRY % "0101", "", re.S), "too many: 2357:0101", True),
    "the first driver's table got an ID": (D1, sub(r"\t\{\},", entry("1234", "5678")), "missing: 1234:5678", True),
    "the second driver's table got an ID": (D2, sub(r"\t\{\},", entry("1234", "5678")), "missing: 1234:5678", True),
    "Realtek's vendor number changed in the header": (HEADER, sub(r"(RTW_USB_VENDOR_ID_REALTEK\s+)0x0bda", r"\g<1>0x0bdb"), "missing: 0bdb:0811", True),
    "Realtek's vendor number gone from the header": (HEADER, sub(r"#define RTW_USB_VENDOR_ID_REALTEK[^\n]*\n", ""), "no header beside the driver defines it", False),
    "a driver's table read as one ID only": (D1, lambda t: t.replace("USB_DEVICE_AND_INTERFACE_INFO(", "ANOTHER_FORM(").replace("ANOTHER_FORM(", "USB_DEVICE_AND_INTERFACE_INFO(", 1), "1 IDs found", False),
    "an entry of a driver's table in another form": (D2, sub(r"USB_DEVICE_AND_INTERFACE_INFO\(0x2357, 0x0101, 0xff, 0xff, 0xff\)", "USB_DEVICE(0x2357, 0x0101)"), "does not understand", False),
    "an ID in two drivers' tables": (D2, sub(r"\t\{\},", entry("2357", "011e")), "in more than one table: 2357:011e", False),
    "a driver gone, its table still in the Wi-Fi program": (D2, lambda t: None, "a table that belongs to no driver: g_ids_8812a", None),
    "the rtw89 driver no longer knows the one adapter taken of it": (D89, sub("0x3625, 0x010b", "0x3625, 0x010c"), "the driver does not know 3625:010b", False),
    "a new driver, no table for it in the Wi-Fi program": (NEW, lambda t: "static const struct usb_device_id t[] = {\n%s\n};\n" % entry("1234", "0001").replace("\t{},", entry("1234", "0002")), "g_ids_9999a: the list is not there", None),
}

rc, out, l, _ = run(); m = re.search(r"^ADAPTER IDS GOOD \((\d+)\)$", out, re.M); ok("undamaged: every driver and all three places good, code 0", rc == 0 and out.count("  ok   ") == GOOD and m and not l, out)
def noticed(what, name, change, says):
    rc, out, l, changed = run(name, change)
    ok("noticed in %s: %s" % (name, what), changed and rc == 1 and out.endswith("ADAPTER IDS: ERRORS\n") and l and all(x.startswith("BAD  %s: " % name) for x in l) and any(says in x for x in l) and out.count("  ok   ") == GOOD - len(l), out)
for what, (c, line, says) in DAMAGE.items():
    for name, change in ((C, c), (SH, line), (PY, line)): noticed(what, name, change, says)
noticed("an ID in the other chip's table", C, lambda t: sub(pair("0bda", "8812"), "{ 0x2357, 0x011e }, { 0x0bda, 0x8812 }")(sub(pair("2357", "011e") + r"\s*,?", "")(t)), "g_ids_8821a: missing: 2357:011e; g_ids_8812a: too many: 2357:011e")
noticed("a table for a chip that has no driver", C, sub(TABLE, "\\g<0>static const u16 g_ids_8814a[][2] = { { 0x0bda, 0x8813 } };\n"), "a table that belongs to no driver: g_ids_8814a")
noticed("a pair that is not written in hex", C, sub(pair("7392", "b611"), "{ 0x7392, 0xb611 }, { 9047, 301 }"), "more than pairs")
noticed("the firmware of a chip is not installed", PY, sub(r'\("build/rtw8812a_fw\.bin", "rtw8812a_fw\.bin", "600"\),? ?', ""), "FILES does not install the firmware rtw8812a_fw.bin")
noticed("another adapter with the TX10UB Nano's chip taken", C, sub(pair("3625", "010b"), "{ 0x3625, 0x010b }, { 0x0bda, 0xb851 }"), "g_ids_8851b: too many: 0bda:b851")
noticed("the TX10UB Nano's firmware is not installed", PY, sub(r'\("build/rtw8851b_fw\.bin", "rtw8851b_fw\.bin", "600"\),? ?', ""), "FILES does not install the firmware rtw8851b_fw.bin")
noticed("capital letters, which the controller would not find", SH, sub("0bda:a811", "0BDA:A811"), "not vendor:product in 4 and 4 small hex digits: 0BDA:A811")
for what, (name, change, says, places) in SOURCE.items():
    rc, out, l, changed = run(name, change); here = [x for x in l if any(x.startswith("BAD  %s: " % y) for y in (C, SH, PY))]
    ok("noticed: " + what, changed and rc == 1 and out.endswith("ADAPTER IDS: ERRORS\n") and (len(l) == len(here) == 3 and all(says in x for x in l) if places else any(says in x for x in l) and (places is None or not here)), out)
r = subprocess.run([sys.executable, TOOL, "--list", FROM], capture_output=True, text=True); l = r.stdout.split("\n")
ok("--list: the drivers' IDs, one in a line", r.returncode == 0 and len(l) > 2 and l[-1] == "" and all(re.fullmatch("[0-9a-f]{4}:[0-9a-f]{4}", x) for x in l[:-1]) and "2357:011e" in l and m and len(l) - 1 == int(m[1]), r.stdout + r.stderr)
print("ALL GOOD" if not bad else "%d BAD" % bad); sys.exit(1 if bad else 0)
