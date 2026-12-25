[← Back to the README](../README.md)

# Details

What most people do not need for the installation. The short way is in the [README](../README.md). The *host program* is [nbt-aacp](https://github.com/valinet/nbt-aacp).

[Options of install](#options-of-install) · [The coding BTAS_IAP](#the-coding-btas_iap) · [iDrive Touch pad](#the-idrive-touch-pad) · [Connecting animation](#the-connecting-animation) ·
[Changed iDrive plugin](#optional-the-changed-idrive-plugin) · [What is written to the NBT](#what-is-written-to-the-nbt) · [What is proven](#what-is-proven) · [Build it yourself](#build-it-yourself)

## Options of install

| Option of `install` | |
|---|---|
| (none) | any phone that is connected to the car over Bluetooth may connect, the one used last goes first |
| `--android 00:AA:…` | your own Android phone's Bluetooth address: it counts as known from the start |
| `--own-only` | only your own iPhone (and the phone given with `--android`) |
| `--no-android` | CarPlay only |
| `--touchpad` | also the iDrive Touch pad program ([src/touchpad/](../src/touchpad/README.md)); `--no-touchpad` switches it off again. Without either, an update keeps the choice |

**`update`** puts the version of this folder in place of the installed one, in one go: it stops the old one, makes a backup, installs, starts, and switches the automatic start on again if it was on. It keeps everything chosen at the installation; an option given with it changes that. Not while Android Auto is running. To allow other phones again after `--own-only`, or Android again after `--no-android`: `stop`, then `install` without the option, `start`, `enable`.

**Windows, with an option:** open the unpacked folder, click its address bar, type `cmd`, press Enter, and give `nbt-wireless.bat` the command, for example
`nbt-wireless.bat install --touchpad`. It takes everything that `python3 install.py` takes. With `--host` and `--port` alone the menu opens and uses them for every command. [The experimental window](WINDOW.md) takes no options.

For all commands: `--host 169.254.x.x --port 22` when your NBT has another address or port. The NBT's root password is asked for, or taken from the environment variable
`NBT_PASSWORD`. `--yes` skips the questions, for scripts.

The Wi-Fi network is called `nbt-wireless-` and 4 random characters, for example `nbt-wireless-4F2A`. Name and password are different in every car, so that a phone used in two cars does not mix them up. Nobody has to type them: the phone gets both over Bluetooth. CarPlay and Android Auto use the same network, one at a time.

## The coding BTAS_IAP

**The head unit may need the coding `BTAS_IAP` = `aktiv`** (iAP over Bluetooth). Both phones start over this one Bluetooth channel of the NBT before they join the Wi-Fi: the iPhone talks to the NBT on it, and for Android Auto this add-on borrows the same channel. When the coding is off, the NBT does not open that channel and its iPod program does not run. This add-on notices that and opens the channel itself, without changing the coding; it lasts until the NBT restarts. **We tried it in our car with the NBT's iPod program stopped and its Bluetooth service taken away in memory; not yet in a car whose coding is really off.** If the NBT refuses, the CarPlay page in iDrive shows "Wireless needs coding: set BTAS_IAP = aktiv in HU_NBT" for 25 s: then it does need the coding. `check` shows a note when the NBT's iPod program does not run, and `logs` then has the line "we open the iPhone's channel ourselves". The host program's author found it switched off on his test car although the order option 6NR was there, and gives this sign: with the coding off, iDrive shows **no cover art** when music plays from an iPhone over Bluetooth. If your phone connects over Bluetooth but wireless CarPlay or Android Auto still never starts, code the head unit (`HU_NBT`) with BimmerCode (expert mode) or E-Sys and restart the NBT. If that is not enough, delete the phone in iDrive and the car on the phone, and pair them again.

## The iDrive Touch pad

If your controller has the touch pad on top, swiping up or down on it turns the knob in CarPlay and Android Auto, and a double tap pushes it.
It is **off unless you ask for it** with `install --touchpad`: it was tried in one car only, and it talks to the controller over the car's MOST bus.
Only switch it on if your controller has the touch pad. `install --no-touchpad` switches it off again. More in [src/touchpad/README.md](../src/touchpad/README.md).

## The connecting animation

While an iPhone connects to CarPlay, an animation shows the stage (looking for the phone, Wi-Fi or cable, "Trust", almost ready) instead of the
host program's page of text. It is installed with the rest, in English, or in Lithuanian when the [changed plugin](../src/plugin/README.md)'s
language is Lithuanian. It is shown **only on a 1280x480 screen**, and ends by itself on any other. To switch it off, create a file
`langas/isjungta` (Lithuanian for "switched off") in the host program's folder: [src/langas/README.md](../src/langas/README.md).

## Optional: the changed iDrive plugin

Our changed copy of the host program's iDrive plugin adds **Settings > Touchpad** and **Settings > Language** (iDrive's language, or
Lithuanian) to the CarPlay menu, translates that menu into **26 languages**: iDrive's 25 (among them English, German, French, Spanish and
Chinese) and Lithuanian. The translations other than English and Lithuanian are ours, not by native speakers: corrections are welcome.
It also keeps CarPlay out of the way of the parking display and reverse gear. You build a package from the host program's official installer and install it with that installer:
[src/plugin/README.md](../src/plugin/README.md). It is under the host program's licence, **noncommercial only**. Without it, the touch pad uses its
defaults and everything else works the same.

## What is written to the NBT

All of it is inside the host program's folder `/var/opt/hmi/data/rw/NbtAndroidAutoRT`:

- `nbt-wireless/` (programs, settings, logs of the last 20 sessions, at most about 10 MB)
- `langas/` (the connecting animation, about 14 MB). `install` wants 70 MB free.
- `cluster-trace.sh` and, when the automatic start is on, `trace-cluster`. The host program starts a file of that name by itself: that is how we
  get started without changing any of its files.
- Our version, short, in the version text of the slot in use, so that iDrive's "About" shows it: with our
  [changed plugin](../src/plugin/README.md) its end `+nbt-wireless` becomes our version (for example `+nbtw.12.20.3` for v2026.12.20.3), with
  the host program's own package a mark (for example `-W12203`) is put after its version. `uninstall` writes it back as it was.

The NBT's own files are not changed, and nothing outside the host program's folder is written to the disk. While it runs, the controller
redirects a few things in RAM only; they are gone after a restart of the NBT at the latest.

The files `touchpad-*` that the [changed plugin](../src/plugin/README.md)'s Touchpad page writes into the host program's folder are its settings
and are not removed by `uninstall`; its comparison with the backup lists them as new or changed.

## What is proven

| | |
|---|---|
| Other cars | We have seen 50+ people write on social networks and other platforms that it works in theirs. The details below are from our own car |
| Our car | An F31 with the original NBT; Wi-Fi adapter TP-Link Archer T2U Nano (AC600, chip RTL8821AU); 5 GHz, channel 36; the host program nbt-aacp 2026.12.14.48 (commit `be19f03`) |
| This version in our car | v2026.12.23 with the check of the nbt-aacp version is installed there. What is new since then ran in it on 2026-12-24 from memory, not installed: wireless CarPlay with the NBT's iPod program stopped connected 3 times out of 3, in 32 to 34 s, and the message on the screen was seen; the renewal of the Android Auto Bluetooth service ran once, in an earlier form, with a phone that asks by itself. Afterwards one waiting time in `wireless.sh` was made longer. Connecting a silent phone's Bluetooth anew, the T2U V3 and `update` were not tried in our car |
| Wireless CarPlay | on screen about 20–27 s after it was started, with the English connecting animation |
| Wireless Android Auto | one Android phone (a Nothing Phone (1) with Android 15); a call to it was heard while CarPlay was playing |
| Switching phones | without restarting the head unit: iPhone → Android about **20 s**, Android → iPhone about **22 s** (each measured once) |
| Starting by itself | after restarts of the head unit |
| iDrive Touch pad | swipes, double tap, "hold 0.6 s" and "off" in CarPlay and Android Auto; the sensitivity setting works (see [src/touchpad/](../src/touchpad/README.md)) |
| Connecting animation | while CarPlay connects, an animation instead of the text page: the English one, with every iDrive language of the car (see [src/langas/](../src/langas/README.md)) |
| Over the cable | each phone works when it is plugged in in place of the Wi-Fi adapter |
| Installer | our own car was installed from macOS only; on Windows 11 and Linux we tried it over SSH against a make-believe NBT, and so the [experimental window](WINDOW.md) |
| Tests without a car | 76 situations of the controller, each run in two shells (152 runs, 832 checks), plus tests of the installer, the touch pad, the connecting animation and the Bluetooth and Wi-Fi programs |

## Build it yourself

Not needed when you use the zip. macOS or Linux, Python 3.12 or newer, `git`, `nm` and `patch` (macOS: `xcode-select --install`, Linux: `binutils`, `patch`). Not on
Windows; WSL may work, but nobody has tried it.

```sh
git clone https://github.com/aurimelisprojects/nbt-wireless && cd nbt-wireless
python3 tools/get_deps.py      # compiler, lwIP, the adapter's firmware and the plugin's source, each checked against a fixed SHA-256
./build.sh                     # builds the programs and the plugin into build/
python3 tools/make_release.py  # if you want the zip: dist/
```

[← Back to the README](../README.md)
