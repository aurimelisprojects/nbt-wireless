# Changelog

## v2026.12.25

For **nbt-aacp 2026.12.14.48** (and 2026.12.14.44, and the package nbt-android-auto 2026.12.14) only. nbt-aacp `v2026.12.24.150` and later look for phones in another way and bring wireless
CarPlay of their own for the same Wi-Fi adapter: nbt-wireless does not work there. If you want to update nbt-aacp, update nbt-wireless to this
version first, or remove it with `uninstall`.

- **nbt-wireless now starts only with nbt-aacp 2026.12.14.48, the version it was made for, with 2026.12.14.44, the one just before it, and with
  the package nbt-android-auto 2026.12.14.** With any
  other version it stays silent (controller, animation and touch pad program), and `install`, `update`, `start` and `enable` refuse and say why;
  `stop`, `disable`, `status`, `logs` and `uninstall` work as before. Without this check, ours would keep trying next to a later nbt-aacp and stop
  the NBT's iPod program each time. In a slot with one of these versions it works as always, also after switching back to it. In our car since
  2026-12-23, with 2026.12.14.48 in one slot and a later nbt-aacp in the other: there ours stayed silent. With 2026.12.14.44 and with
  nbt-android-auto 2026.12.14, one owner each told us that wireless CarPlay works; the check was not tried in a car with these two.

- **Android phones that are on the car's Bluetooth and never start wireless Android Auto**, while the NBT waits for them. Five people reported it,
  with Samsung and Xiaomi phones. Two steps, both only while the phone stays silent:
  - **The Bluetooth service is registered anew: first after 6 s, then every 35 s.** At most 20 times between two sessions, never while a phone
    asks or a channel is open. `AARENEW=0` in `conf` switches it off.
  - **The phone is connected to the car's Bluetooth anew, once**, after about 30 s of silence: the NBT disconnects it and calls it back, so that
    it looks at the car again. Once for a phone until the NBT restarts, never during a call, never when the phone has asked. The NBT remembers
    what it did for each phone: a phone that started after it gets it after 10 s next time, a phone it did not help twice in a row is left alone
    from then on. If the phone does not come back, connect it in iDrive. `AANUDGE=0` in `conf` switches it off.

  One [report](https://github.com/aurimelisprojects/nbt-wireless/discussions/8) from another car: two phones that never started connect with it.
  In our car the phones ask by themselves, so we cannot see there which step helps: the first one ran in our car once, in an earlier form, and
  the phone connected as before; the second is not tried in our car. Whether it works for you or not, please
  [tell us](https://github.com/aurimelisprojects/nbt-wireless/discussions/new?category=car-reports).

- **Without the coding `BTAS_IAP`:** when the NBT's iPod program does not run, the start no longer ends with "could not stop BMW's iPod program: not exactly one process found". The add-on
  registers the iPhone's Bluetooth service itself, in the way the NBT does it with the coding on. The coding is not changed. Tried in our car with the NBT's iPod program stopped and its
  service taken away in memory: an iPhone paired anew and one paired before both connected, in 32 to 34 s. **Not yet tried in a car whose coding is really off**, nor with Android Auto
  in that state.
- If the NBT refuses the service, the CarPlay page in iDrive says so for 25 s: "Wireless needs coding: set BTAS_IAP = aktiv in HU_NBT".

- **`update`: one command instead of `stop`, `install`, `start`, `enable`** (in the Windows menu `U`, in the experimental window the button "Update"). It asks once, and keeps the pairing, the
  Wi-Fi name, the options chosen at the installation and the automatic start. Broken off? The same again finishes it. While Android Auto runs it refuses. Not tried in our car yet.

- **The TP-Link Archer T2U V3 (`2357:011f`) is taken as the Wi-Fi adapter too.** It has the same chip as the T2U Nano, and the driver knew it
  already; now the controller, the installer's check and `nbtwifi` look for it as well. Not tried in our car. One report that its Wi-Fi comes
  up; no report yet of a phone connected through it. The T2U Nano (`2357:011e`) is looked for exactly as before.

- **Fixed: a Bluetooth part of Android Auto that was too slow to start could take the NBT's `IAP` later**, when the controller had given up on it
  and an iPhone was connecting. It is stopped now. Seen in tests on a busy computer only, not in a car.
- The controller waits longer (40 s instead of 15) for the NBT's iPod program to stop, for a busy NBT.
- `check` shows a note when the NBT's iPod program does not run, and which version of ours is installed.

## v2026.12.23

**New: installing from Windows without Python and without typed commands.** The programs that go into the car are the ones of v2026.12.20.3, byte for byte: if that version works in your
car, you do not need this one. The Windows zips were tried on Windows 11 against a make-believe NBT, not yet with a real one.

- **Windows: a zip of its own, `nbt-wireless-<version>-windows.zip`, that needs no Python on the computer.** Unpack it and double-click `nbt-wireless.bat`: a menu opens
  that does what `install.py` does (check, install, start, enable, status, logs, stop, disable, uninstall) and says what comes next. It asks for the NBT's
  password once, shows a `*` for every character, and takes `Ctrl+V`. Inside are Python 3.14.11 and the libraries of `requirements.txt`, unchanged: [NOTICE.md](NOTICE.md).
- **Experimental: `nbt-wireless-<version>-windows-experimental.zip`, the same with a window instead of the menu** (`nbt-wireless-window.bat`). It begins with "Connect": it tries
  SSH, looks at what is installed in the NBT, and offers "Only the patch" or "Fresh". Fresh first downloads nbt-aacp 2026.12.14.48 from its author's GitHub, checks it and installs it
  with its own installer. Not tried with a real NBT yet: [docs/WINDOW.md](docs/WINDOW.md).
- The other zip stays as it was, for macOS, Linux and a Windows computer with Python. The programs for the NBT are the same in all three, and the same as in v2026.12.20.3.

## v2026.12.20.3

First public release. Wireless CarPlay and wireless Android Auto for the original NBT (iDrive 4), as an add-on to
[valinet/nbt-aacp](https://github.com/valinet/nbt-aacp) (tested with 2026.12.14.48, commit be19f03).

- Uses the car's own Bluetooth and a USB Wi-Fi adapter (TP-Link Archer T2U Nano, RTL8821AU, 2357:011e) on 5 GHz; no bridge board or dongle.
- Any phone connected to the car over Bluetooth may connect, the one used last first; switching between iPhone and Android without
  restarting the head unit. Each phone still works over the cable when it is plugged in in place of the adapter.
- Installer for Windows, macOS and Linux: check, install (after a backup), start, stop, enable, disable, status, logs, uninstall (compared
  with the backup).
- A connecting animation for CarPlay on 1280x480 screens (English, or Lithuanian), installed with the rest; a file switches it off.
- Optional: iDrive Touch pad support (`--touchpad`); a changed iDrive plugin with Touchpad and Language pages and translations.
- Release zip with prebuilt programs; build from source with `tools/get_deps.py` and `./build.sh`.
- `install` shows the risks and asks you to type `yes` before it writes anything; `--yes` for scripts. Without a terminal and without `--yes` it refuses.
- 10+ users have confirmed since the release that it works in their cars. In our own car (an F31) the same programs are installed, under the earlier version number
  v2026.12.20.2 (only the version file differs). See "What is proven" in docs/DETAILS.md.
- Licence: PolyForm Noncommercial 1.0.0; the Wi-Fi programs and the USB stand-in for CarPlay are GPLv3; `src/plugin/` is a changed part of
  the host program, under the same PolyForm Noncommercial 1.0.0. Details in [NOTICE.md](NOTICE.md).
