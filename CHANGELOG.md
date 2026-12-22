# Changelog

## v2026.12.22-rc3

**A test version, for the TP-Link Archer TX10UB Nano. Its driver was never run with a real adapter yet, in a car or anywhere else: it may not
work at all, and what it does on your head unit is at your own risk.** For daily use take the
[latest release](https://github.com/aurimelisprojects/nbt-wireless/releases/latest) instead. This test version may be taken down again later.

How to try it (the README in the zip has the details):

1. `python3 install.py stop`, then `install` from the folder of this version, over whatever is there.
2. Plug in the TX10UB Nano, then `python3 install.py start --adapter-debug`. **Do not run `enable`**: then a restart of the NBT is enough to stop
   everything of ours.
3. Wait three minutes, then `python3 install.py report`, also when it works, and attach the file `logs/report-<date>.txt` to a post in
   [Problems](https://github.com/aurimelisprojects/nbt-wireless/discussions/new?category=problems) or
   [Car reports](https://github.com/aurimelisprojects/nbt-wireless/discussions/new?category=car-reports). Look through it first.
4. To go back, `stop`, then `install` from the folder of the latest release, or `python3 install.py uninstall`, which removes everything of ours.

What changed since v2026.12.22-rc2, which was tried in a car: the disk was ejected, but no Wi-Fi adapter came in its place.

- The program that ejects the disk hung afterwards and held on to it until it was ended from outside after 45 seconds: a read of its own was
  never finished, and the NBT's USB library waits for that for ever. It now ends every transfer, sees when one ran out of time, and lets go of
  the disk at once.
- **This alone does not make the adapter work.** In an emulator the NBT's own USB service, `io-usb`, refuses a device with this adapter's
  published USB descriptors: its Bluetooth part has endpoints with a packet size of zero, which is normal for Bluetooth, and `io-usb` then drops
  the whole device, Wi-Fi included. Its message in the system log is `Endpoint has wMaxPacketSize of zero`.
- `install.py report` also holds what the NBT's own USB service wrote in the system log, and whether its driver for disks runs.

What changed in v2026.12.22-rc2 since v2026.12.22-rc1:

- **The TX10UB Nano is switched from disk to Wi-Fi.** The first try in a car showed that the NBT does not see a Wi-Fi adapter but a disk with drivers
  for Windows, `0bda:1a2b`: the adapter becomes `3625:010b` only when that disk is ejected, which Windows does by itself and the NBT does not. So the
  driver was not even started. The controller now ejects the disk (`nbtwifi89 switch`, and if that does not do it, the NBT's own `eject-cd`), three
  tries at most. **Not tried with a real adapter yet.** `0bda:1a2b` is the number of all Realtek adapters that do this, so another adapter of the
  list that begins as a disk is switched too.
- `install.py check` and `report` say when an adapter is still a disk; `report` has the log of the switching.
- `install.py report` holds the last two sessions again: the NBT's `ls` also lists the folder itself, which took their place.
- The Wi-Fi programs for all other adapters are the same as in rc1, byte for byte.

## v2026.12.22-rc1

**A test version, for the TP-Link Archer TX10UB Nano. Its driver was never run with a real adapter, in a car or anywhere else: it may not work
at all, and what it does on your head unit is at your own risk.** For daily use take the
[latest release](https://github.com/aurimelisprojects/nbt-wireless/releases/latest) instead. This test version may be taken down again later.

How to try it (the README in the zip has the details):

1. If you have an Archer T2U Nano, begin with that one and the
   [latest release](https://github.com/aurimelisprojects/nbt-wireless/releases/latest), not with this version: then it is known that everything else
   works in your car. (This version takes the T2U Nano too, but its Wi-Fi programs are newer than those of the release and were not tried in a car.)
2. Install this version over it: `python3 install.py stop` and `install`, plug in the TX10UB Nano instead, then
   `python3 install.py start --adapter-debug`. **Do not run `enable`**: then a restart of the NBT is enough to stop everything of ours.
3. Wait two minutes, then `python3 install.py report`, also when it works, and attach the file `logs/report-<date>.txt` to a post in
   [Problems](https://github.com/aurimelisprojects/nbt-wireless/discussions/new?category=problems) or
   [Car reports](https://github.com/aurimelisprojects/nbt-wireless/discussions/new?category=car-reports). Look through it first.
4. To go back, `stop`, then `install` from the folder of the latest release, or `python3 install.py uninstall`, which removes everything of ours. The
   phone's cable works again as soon as the adapter is out and the NBT was restarted.

What changed since v2026.12.20.3:

- **The TP-Link Archer TX10UB Nano (`3625:010b`, chip RTL8851BU) is taken**, only this one adapter with that chip. It has a Wi-Fi program of its
  own, `nbtwifi89` (`nbtwifi89-aa` for Android Auto), with the Linux driver `rtw89` from Linux v6.18.70 and the firmware `rtw8851b_fw.bin`; the
  controller starts it when it finds this USB ID. The programs for all other adapters are the same as without it, byte for byte. **Never run with
  a real adapter:** the tests let the whole program (driver, firmware, access point) work with a make-believe chip and phone.
  About 3 MB more on the NBT's disk.
- More USB Wi-Fi adapters are recognised, no longer `2357:011e` only. The README lists every USB ID with its
  status and says how to try an adapter and report it:
  - the 26 USB IDs of the RTL8821AU driver's list (the chip of the Archer T2U Nano: same driver, same firmware);
  - the 34 USB IDs of the RTL8812AU, with the Linux driver for that chip (`rtw8812a`, from Linux v6.15 like the rest) and its firmware
    `rtw8812a_fw.bin` added;
  - the 34 USB IDs of the RTL8822BU / RTL8812BU (`rtw8822b`, `rtw8822b_fw.bin`);
  - the 2 USB IDs of the RTL8723DU (`rtw8723d`, `rtw8723d_fw.bin`), a 2.4 GHz-only chip: for an adapter without 5 GHz the Wi-Fi program
    uses channel 6 instead of channel 36 by itself.

  The USB ID picks the driver.

  **Only the TP-Link Archer T2U Nano (`2357:011e`) was tried in a car. The other RTL8821AU adapters were not tried in a car; the drivers for
  the RTL8812AU, RTL8822BU and RTL8723DU were never run with a real adapter at all.** The tests show that each ID is found, that it gets the right driver and that other
  devices are not taken for an adapter; they cannot show how another board's radio behaves.
- The controller tells the Wi-Fi program which adapter it found, and the program asks the NBT's USB for that one, as before.
- The controller and `install.py check` now want the adapter's vendor and product in one and the same device of the USB list (before, anywhere
  in the list). `check` shows the ID it found, and which other devices are plugged in when it found none.
- `tools/adapter_ids.py`: the lists in the Wi-Fi program, the controller and the installer must equal the drivers'.
- `install.py` installs the firmware of the other three chips too (about 240 KB more on the NBT's disk).
- `install.py report`: one text file, `logs/report-<date>.txt`, to attach to a post: how far the Wi-Fi came (adapter found, chip started,
  network announced, phone joined, picture), the USB devices, the Wi-Fi program's and the controller's logs, the last two sessions and the
  names of crash files. Bluetooth and Wi-Fi addresses, the Wi-Fi password and name, VINs, telephone numbers and e-mails are replaced; the logs
  that hold names of phones or contacts are left out. If anything is left, the file is not written.
- `install.py start --adapter-debug`: the Wi-Fi program also writes the driver's debug messages (at most 1500 lines, not those of every
  packet), until the NBT restarts. Without it nothing changes.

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
- Tried in one car only (an F31): the programs of this version are the ones installed there, under the earlier version number
  v2026.12.20.2 (only the version file differs). See "What is proven" in the README.
- Licence: PolyForm Noncommercial 1.0.0; the Wi-Fi programs and the USB stand-in for CarPlay are GPLv3; `src/plugin/` is a changed part of
  the host program, under the same PolyForm Noncommercial 1.0.0. Details in [NOTICE.md](NOTICE.md).
