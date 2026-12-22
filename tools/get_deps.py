#!/usr/bin/env python3
"""Downloads what the build and the tests need into deps/ and checks every file against a fixed SHA-256.

  python3 tools/get_deps.py            everything
  python3 tools/get_deps.py --tests    only what the tests on this computer need (no compiler for the car)

Nothing here is part of this repository: see NOTICE.md for the licences."""
import hashlib, io, os, platform, shutil, sys, tarfile, time, urllib.request, zipfile
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); DEPS = os.path.join(ROOT, "deps")
ZIG = {("Darwin", "arm64"): ("aarch64-macos", "3cc2bab367e185cdfb27501c4b30b1b0653c28d9f73df8dc91488e66ece5fa6b"),
       ("Darwin", "x86_64"): ("x86_64-macos", "375b6909fc1495d16fc2c7db9538f707456bfc3373b14ee83fdd3e22b3d43f7f"),
       ("Linux", "x86_64"): ("x86_64-linux", "02aa270f183da276e5b5920b1dac44a63f1a49e55050ebde3aecc9eb82f93239"),
       ("Linux", "aarch64"): ("aarch64-linux", "958ed7d1e00d0ea76590d27666efbf7a932281b3d7ba0c6b01b0ff26498f667f")}
UPSTREAM = "https://raw.githubusercontent.com/valinet/nbt-aacp/be19f03d58da62f6528e1e372c041db5efacb4dc/"
PLUGIN = (("aa_entry_plugin.cpp", "a21016ad3b2a52245fb0a1d595592346f2b3fdf96237ca3ca2e6265809389ab8"),
          ("nbt_image_abi.hpp", "21b3619a90de6d5167dd31f230895201a906eeddd0f0e6cd7037bad747a535af"),
          ("pdc_state.hpp", "c8c3b5c09a6506cffad7539b7778fc0a394d96ce15d56d0da21230142aaf8bae"))
PLUGIN_LICENSE = "4152000822a9c21068a4a66fb3bef5cd8d01e76273bd2dc79ab31a0b231468fc"
LINUX_FIRMWARE = "https://gitlab.com/kernel-firmware/linux-firmware/-/raw/20261124/"     # a dated tag, not the moving main
# lwIP 2.2.1, BSD-3-Clause: (top folder in the zip, URL, SHA-256). Both have the same sources, only the line ends differ; the second when
# the first does not answer. tools/make_release.py names them in the zip's SOURCE.txt
LWIP = (("lwip-STABLE-2_2_1_RELEASE", "https://github.com/lwip-tcpip/lwip/archive/refs/tags/STABLE-2_2_1_RELEASE.zip",
         "2fdef2de21a907f7d590e91d46ff041e2bd0407f0ab1e82c37d7d39d60cbfd78"),
        ("lwip-2.2.1", "https://download.savannah.nongnu.org/releases/lwip/lwip-2.2.1.zip",
         "7b622662dba2383d71f874f2e494b54ae948531559c17acbe75797966d646878"))


def get(url, sha):
    print("  " + url, flush=True)
    for again in (2, 1, 0):
        try:
            with urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": "nbt-wireless-build"}), timeout=60) as r: data = r.read()
            break
        except OSError as e:
            print("    %s" % e, flush=True)
            if not again: raise
            time.sleep(3)
    found = hashlib.sha256(data).hexdigest()
    if found != sha: sys.exit("wrong SHA-256, nothing was saved\n  expected %s\n  got      %s" % (sha, found))
    return data


def put(name, data):
    path = os.path.join(DEPS, name); os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path + ".part", "wb") as f: f.write(data)
    os.replace(path + ".part", path)


def have(name): return os.path.exists(os.path.join(DEPS, name))


def unpack(archive, top, name):
    """<top>/ of the archive becomes deps/<name>/, only when everything is there"""
    new = os.path.join(DEPS, name + ".part"); shutil.rmtree(new, ignore_errors=True); os.makedirs(new)
    archive(new); os.rename(os.path.join(new, top), os.path.join(DEPS, name)); shutil.rmtree(new)


def main():
    if sys.version_info < (3, 12): sys.exit("Python 3.12 or newer is needed, this is %s" % platform.python_version())
    tests = "--tests" in sys.argv[1:]
    if not have("lwip"):      # lwIP: LWIP above
        try: top, data = LWIP[0][0], get(*LWIP[0][1:])
        except OSError: top, data = LWIP[1][0], get(*LWIP[1][1:])
        unpack(zipfile.ZipFile(io.BytesIO(data)).extractall, top, "lwip")
    if not have("nbt_native_service.c"):      # only for the tests: how the host program finds phones
        put("nbt_native_service.c", get(UPSTREAM + "src/android_auto/nbt_native_service.c", "ed5a910ae62e17a95f91aadcfbb9ef0a412182572a8c709a2d1df0c4fd2cda6d"))
    if not have("rtw8851b_fw.bin"):           # the TX10UB Nano's; also for the tests, which let the driver send it to a make-believe chip
        put("rtw8851b_fw.bin", get(LINUX_FIRMWARE + "rtw89/rtw8851b_fw.bin", "945c854d7cf69dd97bf1da0181b011787d9b3c5d59c47e8b9dbea4eb4eee170b"))
    if not tests:
        for name, sha in PLUGIN:              # the iDrive plugin of nbt-aacp, PolyForm Noncommercial 1.0.0: src/plugin/ changes it
            if not have("nbt-aacp/src/idrive/" + name):
                put("nbt-aacp/src/idrive/" + name, get(UPSTREAM + "src/idrive/" + name, sha))
        if not have("nbt-aacp/LICENSE"):
            put("nbt-aacp/LICENSE", get(UPSTREAM + "LICENSE", PLUGIN_LICENSE))
        if not have("rtw8821a_fw.bin"):       # the adapters' firmware (one file for each chip), with its licence beside it
            put("LICENCE.rtlwifi_firmware.txt", get(LINUX_FIRMWARE + "LICENSES/LICENCE.rtlwifi_firmware.txt", "a61351665b4f264f6c631364f85b907d8f8f41f8b369533ef4021765f9f3b62e"))
            put("rtw8821a_fw.bin", get(LINUX_FIRMWARE + "rtw88/rtw8821a_fw.bin", "4693ece655044d96f81bd3f3e8db14dc352b493219c4fd0a75788a6fbd9eac3c"))
        if not have("rtw8812a_fw.bin"):
            put("rtw8812a_fw.bin", get(LINUX_FIRMWARE + "rtw88/rtw8812a_fw.bin", "abdcca4e8bf76ebfba23d433de310ffefebd0ff9d01990639d4cd9602b32b71a"))
        if not have("rtw8822b_fw.bin"):
            put("rtw8822b_fw.bin", get(LINUX_FIRMWARE + "rtw88/rtw8822b_fw.bin", "a72da690597bfa99d8eb6fc2ab090d18d8ad92ac2befd35db1c9e3662d8d8418"))
        if not have("rtw8723d_fw.bin"):
            put("rtw8723d_fw.bin", get(LINUX_FIRMWARE + "rtw88/rtw8723d_fw.bin", "9c64e079815a333a3f7b731be7cc0be65206ebc883891659dc8ff5ed36a5e2f5"))
        if not have("zig"):                   # the compiler, MIT
            key = (platform.system(), platform.machine())
            if key not in ZIG: sys.exit("no Zig build listed for %s %s: macOS and Linux only, arm64 or x86_64" % key)
            name = "zig-%s-0.15.2" % ZIG[key][0]; data = get("https://ziglang.org/download/0.15.2/%s.tar.xz" % name, ZIG[key][1])
            unpack(lambda to: tarfile.open(fileobj=io.BytesIO(data), mode="r:xz").extractall(to, filter="data"), name, "zig")
    print("deps/ is complete")


if __name__ == "__main__":
    try: main()
    except OSError as e: sys.exit("not complete: %s. Run it again, what is there already stays" % e)
