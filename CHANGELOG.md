# Changelog

## v2026.12.20.3

First public release. Wireless CarPlay and wireless Android Auto for the original NBT (iDrive 4), as an add-on to
[valinet/nbt-aacp](https://github.com/valinet/nbt-aacp) (tested with 2026.12.14.48, commit be19f03).

- Uses the car's own Bluetooth and a USB Wi-Fi adapter (TP-Link Archer T2U Nano, RTL8821AU, 2357:011e) on 5 GHz; no bridge board or dongle.
- Any phone connected to the car over Bluetooth may connect, the one used last first; switching between iPhone and Android without
  restarting the head unit. A phone plugged in by cable takes over (with a second USB connection to the NBT beside the adapter; tried at home only).
- Installer for Windows, macOS and Linux: check, install (after a backup), start, stop, enable, disable, status, logs, uninstall (compared
  with the backup).
- A connecting animation for CarPlay on 1280x480 screens (English, or Lithuanian), installed with the rest; a file switches it off.
- Optional: iDrive Touch pad support (`--touchpad`); a changed iDrive plugin with Touchpad and Language pages and translations.
- Release zip with prebuilt programs; build from source with `tools/get_deps.py` and `./build.sh`.
- `install` shows the risks and asks you to type `yes` before it writes anything; `--yes` for scripts. Without a terminal and without `--yes` it refuses.
- Tried in one car only (an F31): the programs of this version are the ones installed there, under the earlier version number
  v2026.12.20.2 (only the version file differs). See "What is proven" in the README.
- Licence: PolyForm Noncommercial 1.0.0; the Wi-Fi programs and the USB stand-in for CarPlay are GPLv3; `src/plugin/` is a changed part of
  the host program, under the same PolyForm Noncommercial 1.0.0. Details in [NOTICE.md](NOTICE.md).
