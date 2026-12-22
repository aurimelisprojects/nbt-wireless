#!/usr/bin/env python3
"""The USB IDs of the Wi-Fi adapters stand in several places, and all have to say the same, in the same order. The ones that count are
the tables of the drivers: every src/wifi/rtw88/rtw<chip>u.c that is there (rtw8821au.c: chip 8821a, the RTL8821AU). The other three
places are compared with them; each has to hold its list exactly once, in this form:

  src/wifi/src/usbio_qnx.c       static const u16 g_ids_8821a[][2] = { { 0x0bda, 0x0811 }, ... };     the Wi-Fi program: one table
                                 static const u16 g_ids_8812a[][2] = { { 0x0bda, 0x8812 }, ... };     for every driver, none more
  src/controller/wireless.sh     ADAPTERS="0bda:0811 0bda:0820 ..."                the controller, one line: the IDs of all tables,
  install.py                     ADAPTERS = "0bda:0811 0bda:0820 ...".split()      table after table as usbio_qnx.c has them; the
                                                                                   installer the same

One more driver is there, src/wifi/rtw89/rtw8851bu.c, for one adapter only (ONLY below): its table names more adapters with that chip,
and they are not taken. g_ids_8851b and the two lines have to hold the IDs of ONLY, and the driver has to know them.

And install.py has to install the firmware of every chip (the file that the chip's rtw<chip>.c names): ("build/rtw8821a_fw.bin", ...

  python3 tools/adapter_ids.py [--list] [folder]     folder: a copy of the repository, by default this one. Exit code 1 when
                                                     anything differs. --list: only the IDs, one in a line, in the order of the lines
                                                     (a new line for both: python3 tools/adapter_ids.py --list | tr '\\n' ' ')

Does it notice damage: python3 tests/adapter_ids_test.py"""
import os, re, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RTW88, RTW89, C, SH, PY = "src/wifi/rtw88", "src/wifi/rtw89", "src/wifi/src/usbio_qnx.c", "src/controller/wireless.sh", "install.py"
ID = re.compile(r"[0-9a-f]{4}:[0-9a-f]{4}")                       # as the controller and the installer compare them: small letters
ONLY = {"8851b": ["3625:010b"]}                                   # the drivers in rtw89, and what is taken of their tables: the TX10UB Nano
PAIR = r"\{\s*0[xX]([0-9A-Fa-f]{1,4})\s*,\s*0[xX]([0-9A-Fa-f]{1,4})\s*\}"


class Bad(Exception): pass


def read(root, name):
    try:
        with open(os.path.join(root, name), encoding="utf-8", errors="replace") as f: return f.read()
    except OSError: raise Bad("the file is not there")


def code(text): return re.sub(r"/\*.*?\*/|//[^\n]*", " ", text, flags=re.S)       # C without its comments
def times(n): return "the list is not there" if not n else "the list is there %d times" % n


def drivers(root):
    """the drivers that are there: {chip: file}, 8821a -> src/wifi/rtw88/rtw8821au.c"""
    d = {}
    for folder in (RTW88, RTW89):
        try: names = sorted(os.listdir(os.path.join(root, folder)))
        except OSError: names = []
        d.update({m[1]: folder + "/" + x for x in names for m in [re.fullmatch(r"rtw(\w+)u\.c", x)] if m})
    return d


def number(root, word):
    """a number of a driver's table: written out, or a name that a header beside the driver defines"""
    if re.fullmatch(r"0[xX][0-9A-Fa-f]{1,4}", word): return int(word, 16)
    found = set()
    for h in sorted(x for x in os.listdir(os.path.join(root, RTW88)) if x.endswith(".h")):
        found.update(int(x, 16) for x in re.findall(r"^[ \t]*#[ \t]*define[ \t]+%s[ \t]+0[xX]([0-9A-Fa-f]{1,4})[ \t]*$" % re.escape(word), code(read(root, RTW88 + "/" + h)), re.M))
    if len(found) != 1: raise Bad("%s: %s" % (word, "no header beside the driver defines it" if not found else "the headers define it with different values"))
    return found.pop()


def driver(root, name):
    """the table of the driver name, in its order: ["0bda:0811", ...]"""
    text = code(read(root, name)); ids = []
    for v, p in re.findall(r"\bUSB_DEVICE_AND_INTERFACE_INFO\s*\(\s*(\w+)\s*,\s*(\w+)\s*,", text): ids.append("%04x:%04x" % (number(root, v), number(root, p)))
    if len(ids) < 2: raise Bad("%d IDs found in the driver's table: this tool does not understand it any more" % len(ids))
    if len(re.findall(r"\bUSB_DEVICE\w*\s*\(", text)) != len(ids): raise Bad("an entry of the driver's table is written in a way that this tool does not understand")
    twice = [x for x in dict.fromkeys(ids) if ids.count(x) > 1]
    if twice: raise Bad("twice in the driver's table: " + " ".join(twice))
    if not name.startswith(RTW89): return ids
    only = ONLY.get(re.search(r"rtw(\w+)u\.c$", name)[1])
    if not only: raise Bad("a driver in rtw89 of which nothing is taken: ONLY in this tool does not name it")
    gone = [x for x in only if x not in ids]
    if gone: raise Bad("the driver does not know " + " ".join(gone))
    return only


def tables(text, chips):
    """the tables of usbio_qnx.c, in its order: {chip: its IDs}. One for every chip that has a driver, none more"""
    found = [(m[1].lstrip("_"), m[2]) for m in re.finditer(r"\bg_ids(\w*)\s*\[\s*\]\s*\[\s*2\s*\]\s*=\s*\{(.*?)\}\s*;", code(text), re.S)]; d = {}
    more = [c for c, _ in found if c not in chips]
    if more: raise Bad("a table that belongs to no driver: " + " ".join("g_ids_" + c if c else "g_ids" for c in more))
    for chip in chips:
        n = [c for c, _ in found].count(chip)
        if n != 1: raise Bad("g_ids_%s: %s" % (chip, times(n)))
    for chip, body in found:
        rest = re.sub(PAIR + r"|[\s,]", "", body)
        if rest: raise Bad("g_ids_%s holds more than pairs like { 0x0bda, 0x0811 }: %s" % (chip, rest[:40]))
        d[chip] = ["%04x:%04x" % (int(v, 16), int(p, 16)) for v, p in re.findall(PAIR, body)]
    return d


def one_line(text, any_form, form):
    """the list of wireless.sh and of install.py: one line, and no other line that sets ADAPTERS"""
    n = len(re.findall(any_form, text, re.M)); m = re.findall(form, text, re.M)
    if n != 1: raise Bad(times(n))
    if len(m) != 1: raise Bad("the line that sets ADAPTERS is not in the form that this tool reads")
    wrong = [x for x in m[0].split() if not ID.fullmatch(x)]
    if wrong: raise Bad("not vendor:product in 4 and 4 small hex digits: " + " ".join(wrong))
    return m[0].split()
LINES = [(SH, r"^[ \t]*(?:\w+[ \t]+)*ADAPTERS\+?=", r'^ADAPTERS="([^"\n]*)"[ \t]*(?:#.*)?$'),
         (PY, r"^[ \t]*ADAPTERS[ \t]*(?::[^=\n]*|\+)?=(?!=)", r'^ADAPTERS = "([^"\n]*)"\.split\(\)[ \t]*(?:#.*)?$')]


def differences(ids, want, order=True):
    """what a list says other than the drivers' tables: the IDs it lacks, the ones it has too many or twice, or its other order"""
    d = [t + " ".join(l) for t, l in (("missing: ", [x for x in want if x not in ids]), ("too many: ", [x for x in dict.fromkeys(ids) if x not in want]),
                                      ("twice: ", [x for x in dict.fromkeys(ids) if ids.count(x) > 1])) if l]
    if not d and order and ids != want:
        k = [a != b for a, b in zip(ids, want)].index(True); d = ["another order: number %d is %s, in the drivers' tables %s" % (k + 1, ids[k], want[k])]
    return d


def firmware(root, chips, installer):
    """the firmware files that install.py does not install: the chip's rtw<chip>.c names its file, FILES of install.py has to hold it"""
    d = []
    for chip, driver in chips.items():
        name = "%s/rtw%s.c" % (os.path.dirname(driver), chip); text = code(read(root, name) if os.path.isfile(os.path.join(root, name)) else "")
        m = re.search(r'\.fw_name\s*=\s*"(?:[^"/]*/)*([\w.-]+)"', text); f = m and m[1]
        if driver.startswith(RTW89):                                      # rtw89: the name without its end, and the newest format, 0: none in the name
            m = re.search(r'^#define RTW\w+_FW_BASENAME "rtw89/(\w+)"', text, re.M); f = m and re.search(r"^#define RTW\w+_FW_FORMAT_MAX 0$", text, re.M) and m[1] + ".bin"
        if not f: d.append("rtw%s.c names no firmware" % chip)
        elif not re.search(r'\(\s*"build/%s"\s*,\s*"%s"\s*,' % (re.escape(f), re.escape(f)), installer): d.append("FILES does not install the firmware %s" % f)
    return d


def main():
    a = [x for x in sys.argv[1:] if x != "--list"]
    if len(a) > 1 or (a and a[0].startswith("-")): print(__doc__, file=sys.stderr); return 2
    root = a[0] if a else ROOT; bad = 0; listing = "--list" in sys.argv[1:]
    def line(name, good, txt):
        nonlocal bad
        if not (good and listing): print("%s%s: %s" % ("  ok   " if good else "BAD  ", name, txt), file=sys.stderr if listing else sys.stdout)
        bad += not good
    found = drivers(root); want = {}                  # chip -> its driver, chip -> the IDs of its driver
    if not found: line(RTW88, False, "no driver rtw<chip>u.c is there")
    for chip, name in found.items():
        try: want[chip] = driver(root, name); line(name, True, "%d %s, the %s for the chip %s" % (len(want[chip]), "ID" if len(want[chip]) == 1 else "IDs", "only one taken of the driver" if name.startswith(RTW89) else "table of the driver", chip))
        except Bad as e: line(name, False, str(e))
    every = [x for c in want for x in want[c]]; twice = [x for x in dict.fromkeys(every) if every.count(x) > 1]
    if twice: line("the drivers", False, "in more than one table: " + " ".join(twice))
    if bad: print("ADAPTER IDS: ERRORS", file=sys.stderr if listing else sys.stdout); return 1
    try: have = tables(read(root, C), list(want)); d = ["g_ids_%s: %s" % (c, "; ".join(x)) for c in have for x in [differences(have[c], want[c])] if x]
    except Bad as e: have = None; d = [str(e)]
    every = [x for c in have or want for x in want[c]]                    # the lines: table after table, as usbio_qnx.c has them
    if listing: print("\n".join(every)); return 0
    line(C, not d, "; ".join(d) or "the same %s, in the same order" % " + ".join(str(len(want[c])) for c in have))
    for name, any_form, form in LINES:
        try: d = differences(one_line(read(root, name), any_form, form), every, have is not None)
        except Bad as e: d = [str(e)]
        line(name, not d, "; ".join(d) or "the same %d, in the same order" % len(every))
    try: d = firmware(root, found, read(root, PY))
    except Bad as e: d = [str(e)]
    line(PY, not d, "; ".join(d) or "installs the firmware of every chip (%d)" % len(want))
    print("ADAPTER IDS GOOD (%d)" % len(every) if not bad else "ADAPTER IDS: ERRORS"); return 1 if bad else 0


if __name__ == "__main__": sys.exit(main())
