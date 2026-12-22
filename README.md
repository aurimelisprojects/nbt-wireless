# nbt-wireless

[![Downloads](https://img.shields.io/github/downloads/aurimelisprojects/nbt-wireless/total?label=downloads)](https://github.com/aurimelisprojects/nbt-wireless/releases/latest)
[![It works in my car](https://img.shields.io/badge/It_works_in_my_car-tell_us-2ea44f)](https://github.com/aurimelisprojects/nbt-wireless/discussions/new?category=car-reports)
[![It does not work](https://img.shields.io/badge/It_does_not_work-get_help-d73a49)](#something-does-not-work)

**Wireless CarPlay and Android Auto on the original NBT (iDrive 4), running on the head unit itself.** It uses the car's
own Bluetooth and a small 5 GHz USB Wi-Fi adapter. No bridge board, no dongle with its own system.

<img width="420" alt="CarPlay on the car's screen" src="docs/carplay.jpg" />

It is an add-on for **[valinet/nbt-aacp](https://github.com/valinet/nbt-aacp)**, which brings CarPlay and Android Auto over the cable to the NBT.
That project does the picture, the sound and the controls; this one only replaces the cable. All credit for the host program goes
to its authors.

**The cable keeps working.** In our car each phone works over the cable as before when it is plugged in in place of the Wi-Fi
adapter, also when this program is switched off.

> [!WARNING]
> **10+ users have confirmed that it works in their cars.** It is still a hobby project that runs as root on your car's head unit: a fault may
> restart the head unit, also while you drive, and could in the worst case leave it unusable. You install it at your own risk, without any warranty: read the [disclaimer](#disclaimer).
> Install, set up and test it only while parked.

Unofficial. Not affiliated with the car's maker, Apple, Google or any other company named here.

**[What you need](#what-you-need) · [Install](#install) · [Switch off, uninstall](#switch-off-uninstall) · [Something does not work](#something-does-not-work) · [What is proven](#what-is-proven)**

## Features

| | |
|---|---|
| **Wireless CarPlay** | The iPhone connects by itself: it gets the Wi-Fi network over the car's Bluetooth, then picture and sound go over 5 GHz Wi-Fi |
| **Wireless Android Auto** | The same for an Android phone |
| **Several phones** | Any phone paired with the car may connect, the one used last first. iPhone and Android take turns without restarting the head unit |
| **iDrive Touch pad** | Optional: swiping up or down turns the knob, a double tap pushes it |
| **Connecting animation** | Shows the stage while CarPlay connects, on 1280x480 screens |
| **Installer** | For Windows, macOS and Linux. It checks first, makes a backup, and `uninstall` compares the host program's folder with that backup |
| **The NBT's own files** | Not changed: everything is inside the host program's folder |
| **Hardware** | One USB Wi-Fi adapter, the TP-Link Archer T2U Nano. No bridge board |

How far each of these is proven, and in what: [What is proven](#what-is-proven).

## What you need

**Two programs, from two projects, in this order.** nbt-wireless is a wireless add-on: like a patch, it goes on top of nbt-aacp, and alone it does nothing.
It does not change nbt-aacp's programs, and `uninstall` takes it off again.

| | Download | What it does |
|---|---|---|
| **Step 1: the main program** | **nbt-aacp** by valinet: [version 2026.12.14.48](https://github.com/valinet/nbt-aacp/releases/tag/v2026.12.14.48-be19f03d). Windows: the `….exe`; macOS, Linux: the `…-python.zip`. Install it as [its README](https://github.com/valinet/nbt-aacp#install) says | CarPlay and Android Auto **over the cable** |
| **Check** | Connect your phone with the cable. Go on only when CarPlay or Android Auto works | |
| **Step 2: the wireless patch** | **nbt-wireless**, this project: the `nbt-wireless-v….zip` from [our latest release](https://github.com/aurimelisprojects/nbt-wireless/releases/latest). Then [Install](#install) | The same **without the cable** |

In detail:

1. The **original NBT** (`HU_NBT`, iDrive 4). Not CIC, not NBT Evo, not EntryNav. How to tell them apart is in the
   [host program's README](https://github.com/valinet/nbt-aacp#install).
2. **The host program (nbt-aacp, step 1) installed and working over the cable.** nbt-wireless was made with [2026.12.14.48](https://github.com/valinet/nbt-aacp/releases/tag/v2026.12.14.48-be19f03d)
   ([commit `be19f03`](https://github.com/valinet/nbt-aacp/commit/be19f03d58da62f6528e1e372c041db5efacb4dc)). Other versions may work; our installer tells you when yours is not that version.
3. **SSH root access** to the NBT and an **ENET cable**. Both are explained in the host program's README.
4. **The USB Wi-Fi adapter TP-Link Archer T2U Nano (AC600).** It goes into the NBT's USB port, where the phone's cable was. `install.py check`
   tells you whether the NBT sees it (its USB ID is `2357:011e`).
5. A computer with **Windows, macOS or Linux** and [Python](https://www.python.org/downloads/) 3.9 or newer. The installation into a real car was
   only done from macOS so far; on Windows 11 and Linux the installer was tested over SSH against a make-believe NBT.
6. Your phone paired with the car over Bluetooth. An iPhone, an Android phone, or both.
   - The host program must know the car's Bluetooth address: switch **"Maintain Bluetooth" off** in its settings in iDrive, restart the NBT and wait a
     minute. `check` tells you when it is missing.
   - **iPhone and Android** both work, over the cable and wirelessly. One phone of either kind is enough.
   - **The head unit may need the coding `BTAS_IAP` = `aktiv`** (iAP over Bluetooth). Both phones start over this one Bluetooth channel of the NBT
     before they join the Wi-Fi: the iPhone talks to the NBT on it, and for Android Auto this add-on borrows the same channel. It was only tried in
     a car where the channel works; whether it works without the coding is not known, for either phone. The host program's author found it
     switched off on his test car although the order option 6NR was there, and gives this sign: with the coding off, iDrive shows **no cover art**
     when music plays from an iPhone over Bluetooth. If your phone connects over Bluetooth but wireless CarPlay or Android Auto never starts, code
     the head unit (`HU_NBT`) with BimmerCode (expert mode) or E-Sys, then connect the phone again from iDrive.

## Install

**First the host program:** CarPlay or Android Auto must already work over the cable ([What you need](#what-you-need), step 1).

Then download `nbt-wireless-v….zip` from [Releases](https://github.com/aurimelisprojects/nbt-wireless/releases/latest) (not "Source code") and unpack it. The programs for the car are already built. Open a
terminal in the unpacked folder (Windows: right-click in the folder, "Open in Terminal") and install the one library that is needed:

```sh
py -m pip install -r requirements.txt                                                              # Windows
python3 -m venv .venv && . .venv/bin/activate && pip install -r requirements.txt                   # macOS, Linux
```

**On Windows write `py` instead of `python3`** in all commands below. On macOS and Linux, a new terminal needs `. .venv/bin/activate` again in that folder. (To build the programs yourself, see [below](#build-it-yourself).)

Connect the ENET cable, switch the ignition on (the battery should be well charged), unplug the phone's cable, plug in the adapter. Then:

```sh
python3 install.py check       # only reads: can it be installed?
python3 install.py install     # makes a backup on your computer, then copies the files. Asks first
python3 install.py start       # starts it now, until the next restart
```

`install` first shows its risks and asks you to type `yes`; nothing is written before that. For scripts, `--yes` skips the question.

Wait until CarPlay appears, and use it for a while. The automatic start is still off: when the NBT restarts, nothing of ours starts.

The NBT's root password is asked for, or taken from the environment variable `NBT_PASSWORD`. If your NBT has another address or port:
`--host 169.254.x.x --port 22`.

**`the NBT refused the password`:** the NBT was reached, only the password was not right. Type it by hand: nothing shows while you type, and on
Windows a password pasted with Ctrl+V may not arrive, without any sign of it.

| Option of `install` | |
|---|---|
| (none) | any phone that is connected to the car over Bluetooth may connect, the one used last goes first |
| `--android 00:AA:…` | your own Android phone's Bluetooth address: it counts as known from the start |
| `--own-only` | only your own iPhone (and the phone given with `--android`) |
| `--no-android` | CarPlay only |
| `--touchpad` | also the iDrive Touch pad program ([src/touchpad/](src/touchpad/README.md)); `--no-touchpad` switches it off again. Without either, an update keeps the choice |

The Wi-Fi network is called `nbt-wireless-` and 4 random characters, for example `nbt-wireless-4F2A`. Name and password are different in every
car, so that a phone used in two cars does not mix them up. Nobody has to type them: the phone gets both over Bluetooth. CarPlay and Android Auto
use the same network, one at a time.

### If something goes wrong

- **`install` broke off** (connection lost, an error): run it again. It first puts the earlier version back, or deletes the unfinished new one;
  `check` says when something of that kind is left. The automatic start is off after every `install` until you `enable` it.
- **Before `enable`**, a restart of the NBT is enough: nothing of ours starts. `disable` stops it and switches the automatic start off,
  `uninstall` removes everything of ours ([Switch off, uninstall](#switch-off-uninstall)). Without the Wi-Fi adapter no wireless session begins.
- **After `enable`**, if the NBT restarts twice within 3 minutes of a start or of a session, the controller does not start by itself any more
  (`status` says why, `enable` allows it again). The touch pad program stops the same way after two restarts within 60 s of its first session,
  the animation after two restarts while it was shown; `install` lets them start again.
- **No SSH:** nothing of ours can be switched off or removed without it; unplug the adapter, and get SSH back as the host program's README says
  ([Requirements](https://github.com/valinet/nbt-aacp#requirements-before-you-start)). The host program's own safety net for a version of it that
  crashes is step 5 of [its install steps](https://github.com/valinet/nbt-aacp#steps).

### When it works

Only when CarPlay has worked for a while:

```sh
python3 install.py enable      # from now on it starts by itself
```

**Updating:** `stop` (while CarPlay runs or no phone is connected, not during Android Auto), `install`, `start`, `enable`. The Wi-Fi name and password, the pairing and the known phones are kept. After updating the **host program**, run `install` again as well.

### Check the result in iDrive

While the CarPlay / Android Auto screen is open (hold <kbd>BACK</kbd>), press <kbd>OPTION</kbd> → **Settings** → **About**. The slot "(in use)" must show our mark:

| Your nbt-aacp | What "About" shows with nbt-wireless v2026.12.20.3 |
|---|---|
| The original one (most people) | `2026.12.14.48-`**`W12203`**`-be19f03d (in use)` |
| With our [changed iDrive plugin](src/plugin/README.md) | `2026.12.14.48-be19f03d`**`+nbtw.12.20.3`** `(in use)`, and the address of this project |

It looks like this, or similar:

<img width="700" alt="Example of the About page in iDrive: +nbtw, marked in red, in the line of the slot in use" src="docs/about.jpg" />

The photo is from our car, with the changed plugin: look for **`nbtw`** (marked in red). **Your numbers will be different**, also in the other slot. With the original nbt-aacp look for
**`W12203`** instead; the line with this project's address is not there. You do not need the button "Reboot and use slot …": it restarts the NBT with the other version.

No mark in the slot in use? Look again after the next restart of the NBT. If it is still missing, nbt-wireless is not installed there: run `install` again.
The mark says that it is **installed**; whether it runs is what `status` tells.

### The iDrive Touch pad

If your controller has the touch pad on top, swiping up or down on it turns the knob in CarPlay and Android Auto, and a double tap pushes it.
It is **off unless you ask for it** with `install --touchpad`: it was tried in one car only, and it talks to the controller over the car's MOST bus.
Only switch it on if your controller has the touch pad. `install --no-touchpad` switches it off again. More in [src/touchpad/README.md](src/touchpad/README.md).

### The connecting animation

While an iPhone connects to CarPlay, an animation shows the stage (looking for the phone, Wi-Fi or cable, "Trust", almost ready) instead of the
host program's page of text. It is installed with the rest, in English, or in Lithuanian when the [changed plugin](src/plugin/README.md)'s
language is Lithuanian. It is shown **only on a 1280x480 screen**, and ends by itself on any other. To switch it off, create a file
`langas/isjungta` (Lithuanian for "switched off") in the host program's folder: [src/langas/README.md](src/langas/README.md).

### Optional: the changed iDrive plugin

Our changed copy of the host program's iDrive plugin adds **Settings > Touchpad** and **Settings > Language** (iDrive's language, or
Lithuanian) to the CarPlay menu, translates that menu into **26 languages**: iDrive's 25 (among them English, German, French, Spanish and
Chinese) and Lithuanian. The translations other than English and Lithuanian are ours, not by native speakers: corrections are welcome.
It also keeps CarPlay out of the way of the parking display and reverse gear. You build a package from the host program's official installer and install it with that installer:
[src/plugin/README.md](src/plugin/README.md). It is under the host program's licence, **noncommercial only**. Without it, the touch pad uses its
defaults and everything else works the same.

## Switch off, uninstall

```sh
python3 install.py stop        # now
python3 install.py disable     # now, and no automatic start any more
python3 install.py uninstall   # removes everything of ours and compares the rest with the backup
```

After that, unplug the Wi-Fi adapter.

> [!IMPORTANT]
> Run our `uninstall` **before** you uninstall the host program. Its uninstaller deletes its whole folder, and ours is inside it.

What is written to the NBT, all of it inside the host program's folder `/var/opt/hmi/data/rw/NbtAndroidAutoRT`:

- `nbt-wireless/` (programs, settings, logs of the last 20 sessions, at most about 10 MB)
- `langas/` (the connecting animation, about 14 MB). `install` wants 70 MB free.
- `cluster-trace.sh` and, when the automatic start is on, `trace-cluster`. The host program starts a file of that name by itself: that is how we
  get started without changing any of its files.
- Our version, short, in the version text of the slot in use, so that iDrive's "About" shows it: with our
  [changed plugin](src/plugin/README.md) its end `+nbt-wireless` becomes our version (for example `+nbtw.12.20.3` for v2026.12.20.3), with
  the host program's own package a mark (for example `-W12203`) is put after its version. `uninstall` writes it back as it was.

The NBT's own files are not changed, and nothing outside the host program's folder is written to the disk. While it runs, the controller
redirects a few things in RAM only; they are gone after a restart of the NBT at the latest.

The files `touchpad-*` that the [changed plugin](src/plugin/README.md)'s Touchpad page writes into the host program's folder are its settings
and are not removed by `uninstall`; its comparison with the backup lists them as new or changed.

**If the NBT restarts twice within 3 minutes of a start, the program does not start a third time** and writes why (`status`). `enable` switches it on
again. So when you test restarts, wait at least 3 minutes between them.

## Something does not work

Most of it can be solved in a few minutes. Connect the ENET cable, switch the ignition on and run (on Windows `py` instead of `python3`):

```sh
python3 install.py status      # what it is doing now: the last line "waiting: …" gives the reason
python3 install.py check       # "good" = as it should be, "note" = not so, "BAD" = it cannot be installed like this
```

| What you see | What to do |
|---|---|
| **It worked, and after a restart of the car nothing comes**; `status`: "not running", "Automatic start: off" | The automatic start is off after every `install`. `start` starts it now, `enable` lets it start by itself from now on |
| `status`: "no more automatic starts" | The NBT restarted twice within 3 minutes of a start or a session. `enable` switches it on again; then wait at least 3 minutes between restarts |
| `status`: "waiting: no Wi-Fi adapter" | Pull the adapter out and plug it in again. Only the TP-Link Archer T2U Nano with the USB ID `2357:011e` is supported |
| `status`: "waiting: an iPhone is on the cable" | Unplug the phone's cable |
| `status`: "waiting: no phone with CarPlay or Android Auto on Bluetooth" | Connect the phone to the car in iDrive's Bluetooth menu. If it is connected and this stays, see the next line |
| **The phone is on the car's Bluetooth, but CarPlay or Android Auto never starts** | The coding `BTAS_IAP` may be off. A sign of it: no cover art in iDrive when music plays from an iPhone over Bluetooth. How to set it: last point of [What you need](#what-you-need) |
| `status`: "this phone is not ready (connect it with the cable once)" | Plug the phone's cable in in place of the adapter, wait until CarPlay or Android Auto shows, then put the adapter back |
| `status`: "5 failures in a row" | Pull the adapter out and plug it in again, or switch the ignition off and on: then it tries again |
| `status`: "waiting: Bluetooth does not answer", or **Android Auto does not come back** after `stop`, `install`, `uninstall` or `disable` | Restart the NBT |
| `check`: "the host program has not saved the car's Bluetooth address yet" | Switch "Maintain Bluetooth" off in the host program's settings in iDrive, restart the NBT, wait a minute |
| "the NBT refused the password" | Type the password by hand, do not paste it |
| "no connection to the NBT" | Ignition on, ENET cable in at both ends. Another address or port: `--host`, `--port` ([Install](#install)) |
| **No connecting animation, or the iDrive Touch pad does nothing** | The animation is only for 1280x480 screens and CarPlay; the touch pad is off unless you installed with `--touchpad` |

Look also at [As designed](#as-designed) and [Known problems](#known-problems). To switch it off or remove it: [If something goes wrong](#if-something-goes-wrong).

**Still not solved?** Write it under [Problems](https://github.com/aurimelisprojects/nbt-wireless/discussions/new?category=problems) in Discussions. The form asks for what `status` and `check` print, and for the log lines around
that time: `python3 install.py logs` copies the logs to `logs/<date>/` on your computer.

**Your logs contain private data: Bluetooth addresses, names of phones, maybe names from calls.** Do not attach the folder as it is. Copy only the lines around the
fault and replace addresses (`00:11:22:33:44:55`), names and telephone numbers. The Wi-Fi password is already removed by `logs`. Never publish the NBT's
password, the VIN, or files from `backups/`.

Problems that also happen **over the cable** belong to the [host program](https://github.com/valinet/nbt-aacp), but say there that this add-on is
installed, or better try without it first.

**It works in your car, or only partly?** A [car report](https://github.com/aurimelisprojects/nbt-wireless/discussions/new?category=car-reports) helps others with the same car and NBT.

## What is proven

| | |
|---|---|
| Other cars | 10+ users have confirmed that it works in theirs. The details below are from our own car |
| Our car | An F31 with the original NBT; Wi-Fi adapter TP-Link Archer T2U Nano (AC600, chip RTL8821AU); 5 GHz, channel 36; the host program nbt-aacp 2026.12.14.48 (commit `be19f03`) |
| This version in our car | The programs of this version are byte for byte the ones installed in that car on 2026-12-20 and used since. They are installed there under the earlier version number v2026.12.20.2: only the version file differs |
| Wireless CarPlay | on screen about 20–27 s after it was started, with the English connecting animation |
| Wireless Android Auto | one Android phone (a Nothing Phone (1) with Android 15); a call to it was heard while CarPlay was playing |
| Switching phones | without restarting the head unit: iPhone → Android about **20 s**, Android → iPhone about **22 s** (each measured once) |
| Starting by itself | after restarts of the head unit |
| iDrive Touch pad | swipes, double tap, "hold 0.6 s" and "off" in CarPlay and Android Auto; the sensitivity setting works (see [src/touchpad/](src/touchpad/README.md)) |
| Connecting animation | while CarPlay connects, an animation instead of the text page: the English one, with every iDrive language of the car (see [src/langas/](src/langas/README.md)) |
| Over the cable | each phone works when it is plugged in in place of the Wi-Fi adapter |
| Tests without a car | 69 situations of the controller, each run in two shells (138 runs, 668 checks), plus tests of the installer, the touch pad, the connecting animation and the Bluetooth and Wi-Fi programs |

## As designed

These are not faults: it works this way on purpose, or the car does.

- The NBT's Bluetooth may turn the Android phone down a few times before it accepts it; then Android Auto takes longer to come.
- From switching the head unit on to CarPlay takes longer than the 20–27 s above: first the iPhone has to connect to the car's Bluetooth.
- If the Android phone vanishes suddenly (out of range, switched off), the old picture may stay for up to 20 s.
- "Disconnect" inside the Android Auto app: it does not come back by itself.
- If the head unit restarts twice within 3 minutes of a start, the program does not start a third time: see [Switch off, uninstall](#switch-off-uninstall).

More in [Limits of the design](docs/HOW-IT-WORKS.md#limits-of-the-design).

## Known problems

Seen, and not solved.

- **Stopping our program while Android Auto runs** (`stop`, `install`, `uninstall`, `disable`) can leave the car's Bluetooth unable to take
  Android Auto again until the head unit restarts (seen 3 times in 5). Do it while CarPlay runs or no phone is connected.
- **Once the head unit restarted by itself during wireless Android Auto** (with an earlier version): the NBT's own video decoder crashed
  after only a few pictures had come through. After the restart Android Auto connected again by itself. Seen once; the cause is not known
  for sure.

## Build it yourself

Not needed when you use the zip. macOS or Linux, Python 3.12 or newer, `git`, `nm` and `patch` (macOS: `xcode-select --install`, Linux: `binutils`, `patch`). Not on
Windows; WSL may work, but nobody has tried it.

```sh
git clone https://github.com/aurimelisprojects/nbt-wireless && cd nbt-wireless
python3 tools/get_deps.py      # compiler, lwIP, the adapter's firmware and the plugin's source, each checked against a fixed SHA-256
./build.sh                     # builds the programs and the plugin into build/
python3 tools/make_release.py  # if you want the zip: dist/
```

## How it works

[docs/HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md), with [what is in each folder](docs/HOW-IT-WORKS.md#what-is-in-each-folder). Changing it
and running the tests: [CONTRIBUTING.md](CONTRIBUTING.md). Security problems: please report them privately, see [SECURITY.md](SECURITY.md).

## Credits

- [valinet/nbt-aacp](https://github.com/valinet/nbt-aacp) and [JayJay3071/nbt-android-auto](https://github.com/JayJay3071/nbt-android-auto), which it is based on: CarPlay
  and Android Auto on the NBT. Without them there would be nothing to make wireless.
- [Sq00ky/Supra-iDrive6-Android-Auto](https://github.com/Sq00ky/Supra-iDrive6-Android-Auto) (NBT-AAD): showed how wireless Android Auto starts on newer head units.
- The Linux kernel's rtw88 driver (Realtek and contributors) and [lwIP](https://savannah.nongnu.org/projects/lwip), which are part of the Wi-Fi program.
- valinet/nbt-aacp's wireless bridge, `radxa/nbt-bridge.py` and `docs/WIRELESS-BRIDGE.md`: our Wi-Fi program does inside the head unit
  what that bridge board does.
- [xcertplay](https://github.com/shilapi/xcertplay): the host program's CarPlay protocol knowledge, and so the CarPlay over Wi-Fi done here,
  follows it.
- [DAviS0d/BMW-NBT-Emulator](https://github.com/DAviS0d/BMW-NBT-Emulator), used for trials at home. Nothing of it is included.

Being named here does not mean that these projects support or endorse this one.

## Licence

[PolyForm Noncommercial License 1.0.0](LICENSE): free for personal and other noncommercial use, **no commercial use**, also not selling it
preinstalled or together with hardware. The Wi-Fi programs (`nbtwifi`, `nbtwifi-aa`) and the USB stand-in for CarPlay (`usbshim`) are under the
[GNU GPL version 3](licenses/GPL-3.0.txt). The rtw88 driver, lwIP and the Realtek firmware keep their own licences.
[src/plugin/](src/plugin/) is a changed part of the host program: its parts are by the host program's authors, our changes and added files by the
nbt-wireless contributors, all under the PolyForm Noncommercial License 1.0.0. Which file is under which licence: [NOTICE.md](NOTICE.md).
The host program itself is for noncommercial use only, so the two together are too.

## Interoperability

This project contains no code and no files of the car's maker, Harman, QNX or Apple, and changes none of theirs. What it needs to know about the NBT's Bluetooth and
USB interfaces was worked out on a car of our own, by watching the running system and by examining those interfaces, only so that the phone, the
adapter and the head unit can work together. Please do not post the NBT's files here, nor code taken from them.

## Disclaimer

**Unofficial hobby project, not a product.** It is not sold, and no authority has certified, approved or tested it, also not for use while
driving. It is not made, approved, certified or supported by BMW AG, Harman, Apple Inc., Google LLC, the makers of the phone and the
adapter named here, or the authors of the host program. All names and trademarks belong to their owners and are used only to say
what it works with. "The software" below means everything in this repository and what is built from it.

**No warranty.** As far as the law allows, the software is provided "as is", without any warranty, express or implied, also not that it is free of faults,
suits your car or keeps working after an update. See also "No Liability" in the [licence](LICENSE) (and sections 15 and 16 of the
[GPL](licenses/GPL-3.0.txt) for its GPLv3 parts).

**Your own risk.** The software runs as root on the head unit and changes how it works. It may cause restarts, loss of functions or data, security problems or permanent
damage, up to a head unit that no longer starts. Repair, programming or replacement can be expensive, and the manufacturer's warranty or service may be affected.
You decide whether to install it, and you need a backup and a way back before you do.

**Safety.**

- Install, update, set up and test only while the car is parked safely. Do not operate the phone or a computer while driving.
- The head unit also shows the reversing camera and the parking distance display, and plays their warnings. With this software they may come late, be covered, be
  wrong or be missing, for example while the head unit restarts. Never rely on them alone: look around you.
- If anything that matters for driving behaves differently than before, switch the software off (`disable`), unplug the adapter, and have the fault
  repaired before you drive on.

**Liability.** As far as the law allows, the authors and contributors are not liable for any damage or cost that arises from the software, from installing, using or removing it, or
from relying on its documentation: damage to the car, the head unit, the phone or other things, towing, diagnosis, repair, loss of use or of data. This does not limit
liability that the law does not allow to be limited, such as for intent or gross negligence or for injury to people, nor your rights as a consumer.

**Installing it for others.** If you install it in a car that is not yours, or for somebody else, you answer for that to them. As far as the law allows, you
keep the authors and contributors free of any claim that arises from it.

**No support.** Nobody has to help, to fix a fault, or to keep this working with later versions of the host program, the phones or the car. Questions are answered
when there is time.

**The law where you are.** You are responsible for following it: traffic and vehicle approval rules, the rules for 5 GHz Wi-Fi in vehicles, and the terms of the software and services
you use. This repository gives you no rights to software, services or trademarks of others.
