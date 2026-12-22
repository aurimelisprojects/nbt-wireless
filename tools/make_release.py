#!/usr/bin/env python3
"""Puts the zip for a release into dist/: what install.py needs, already built, so that nobody needs a compiler. First ./build.sh

  python3 tools/make_release.py [--tag v2026.12.21]     --tag: stop when CHANGELOG.md or src/controller/VERSION say something else

The version is in src/controller/VERSION, and must be the newest one of CHANGELOG.md. The same sources give the same zip, byte for byte."""
import argparse, hashlib, os, re, subprocess, sys, zipfile
sys.dont_write_bytecode = True
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, ROOT)
import install
sys.path.insert(0, os.path.join(ROOT, "tools")); import get_deps
# the texts, with the documents that they link to
TEXTS = ["README.md", "CHANGELOG.md", "LICENSE", "NOTICE.md", "CONTRIBUTING.md", "SECURITY.md", "requirements.txt", "docs/HOW-IT-WORKS.md", "docs/DETAILS.md", "docs/TROUBLESHOOTING.md", "docs/carplay.jpg", "docs/about.jpg", "src/touchpad/README.md"]
PROGRAMS = ["install.py", "nbt_ssh.py"]
# the changed iDrive plugin (PolyForm Noncommercial 1.0.0) and what makes a package of nbt-aacp's installer with it: src/plugin/README.md
PLUGIN = ["src/plugin/README.md", "src/plugin/LICENSE", "src/plugin/make_package.py", "src/plugin/aa_entry_plugin.patch"]
SOURCE = "https://github.com/aurimelisprojects/nbt-wireless"            # where the source of every zip is; a fork that publishes its own zips changes this


def read(name):
    with open(os.path.join(ROOT, name), "rb") as f: return f.read()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); ap.add_argument("--tag"); a = ap.parse_args()
    version = read("src/controller/VERSION").decode().strip(); newest = re.search(r"^## (v\S+)", read("CHANGELOG.md").decode(), re.M)[1]
    if newest != version: sys.exit("the newest version in CHANGELOG.md is %s, src/controller/VERSION says %s" % (newest, version))
    if a.tag and a.tag != version: sys.exit("the tag is %s, src/controller/VERSION says %s" % (a.tag, version))
    names = TEXTS + PROGRAMS + ["licenses/" + x for x in sorted(os.listdir(os.path.join(ROOT, "licenses")))] \
        + ["src/controller/cluster-trace.sh"] + [src for src, _, _ in install.FILES + install.LFILES] + ["src/langas/README.md"] \
        + PLUGIN + ["src/plugin/translations/" + x for x in sorted(os.listdir(os.path.join(ROOT, "src/plugin/translations")))] + ["build/plugin/libNbtAndroidAutoMain.so"]
    names = list(dict.fromkeys(names))                                     # src/controller/VERSION is in both lists
    missing = [x for x in names if not os.path.isfile(os.path.join(ROOT, x))]
    if missing: sys.exit("missing: %s (first ./build.sh)" % " ".join(missing))
    commit = subprocess.run(["git", "-C", ROOT, "rev-parse", "HEAD"], capture_output=True, text=True).stdout.strip() or "unknown"
    files = {x.replace("build/plugin/", "src/plugin/"): read(x) for x in names}   # make_package.py finds the plugin beside it
    lwip = get_deps.LWIP[0]
    files["SOURCE.txt"] = ("nbt-wireless %s, built from commit %s of\n%s\nby ./build.sh. The source code of all programs in this zip, the GPLv3 ones (build/nbtwifi,\n"
        "build/nbtwifi-aa, build/shim/libusbdi.so.2) included, is there at that commit, except lwIP 2.2.1, which is compiled into\n"
        "build/nbtwifi and build/nbtwifi-aa: tools/get_deps.py downloads it from\n%s\n(SHA-256 %s).\n"
        "Licences: LICENSE, NOTICE.md and licenses/.\n" % (version, commit, SOURCE, lwip[1], lwip[2])).encode()
    top = "nbt-wireless-" + version; os.makedirs(os.path.join(ROOT, "dist"), exist_ok=True); path = os.path.join(ROOT, "dist", top + ".zip")
    with zipfile.ZipFile(path, "w") as z:
        for x, b in sorted(files.items()):
            i = zipfile.ZipInfo("%s/%s" % (top, x), (1980, 1, 1, 0, 0, 0)); i.compress_type = zipfile.ZIP_DEFLATED
            i.create_system = 3; i.external_attr = (0o100755 if x == "install.py" else 0o100644) << 16; z.writestr(i, b)
    with open(path, "rb") as f: h = hashlib.sha256(f.read()).hexdigest()
    with open(os.path.join(ROOT, "dist", "SHA256SUMS.txt"), "w", newline="\n") as f: f.write("%s  %s.zip\n" % (h, top))
    print("dist/%s.zip  %d files, %.1f MB\n%s" % (top, len(files), os.path.getsize(path) / 1e6, h))


if __name__ == "__main__": main()
