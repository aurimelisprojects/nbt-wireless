[← Back to the README](../README.md)

# How it works

Both wireless CarPlay and wireless Android Auto begin over Bluetooth, where the phone gets a Wi-Fi network's name and password. The
rest goes over Wi-Fi. The NBT has Bluetooth, but its own Wi-Fi is not used here: the second radio is a USB adapter, driven by our own program.

```
iPhone ──Bluetooth──▶ NBT's Bluetooth service ──/dev/IAP1──▶ btlink ──┐
   │                                                                  ▼
   └────Wi-Fi 5 GHz────────────▶ USB adapter ─────────────────────▶ nbtwifi ──▶ usbshim ──▶ nbt_carplay   (host program)

Android ──Bluetooth──▶ NBT's Bluetooth service ──/dev/IAP1──▶ aabt      (only tells the phone our Wi-Fi)
   └────Wi-Fi 5 GHz────────────▶ USB adapter ─────────────────────▶ nbtwifi-aa ▶ aashim ──▶ oneplus_native (host program)
```

## What is in each folder

| Folder | What it does |
|---|---|
| `src/controller/` | `wireless.sh` waits for the ignition, the adapter and a phone, starts everything in order, watches it, and puts everything back at the end. `bmw_iap.sh` stops the NBT's iPod program while we use its Bluetooth channel, and starts it again whatever happened to us; when it does not run at all (the coding `BTAS_IAP` is off), `btlink` registers the iPhone's Bluetooth service instead of the NBT. `cluster-trace.sh` is the launcher (see "Starting by itself"); `VERSION` is the version |
| `src/wifi/` | `nbtwifi` and `nbtwifi-aa`: Linux's rtw88 driver (`rtw88/`) as an ordinary program, a WPA2 access point with DHCP and mDNS, and the link to the host program (`src/carlink.c`) |
| `src/bluetooth/` | `btlink.c` carries the iPhone's iAP2 between the NBT's Bluetooth service and `nbtwifi`; `aabt.c` starts wireless Android Auto: it lends the NBT's `IAP` service to the Android phone for the session, then gives it back |
| `src/usb-shim/` | Stand-ins for `libusbdi.so.2`, loaded only by the host program's two phone programs. To them our Wi-Fi looks like a USB device they know already |
| `src/touchpad/` | The iDrive Touch controller's pad as a second knob while CarPlay or Android Auto is on screen ([src/touchpad/README.md](../src/touchpad/README.md)) |
| `src/langas/` | The connecting animation shown while CarPlay connects, and its pictures ([src/langas/README.md](../src/langas/README.md)) |
| `src/plugin/` | Optional, noncommercial: the host program's iDrive plugin with our changes, for its menu pages ([src/plugin/README.md](../src/plugin/README.md)) |
| `src/qnx-symbols/` | The names of the functions in the car's libraries that our programs call, so that they can be linked without any file of the car |
| `tests/` | Tests that need no car: the controller, the installer, the programs, the touch pad and the animation ([CONTRIBUTING.md](../CONTRIBUTING.md)) |
| `tools/` | `get_deps.py` (compiler and sources from elsewhere), `make_release.py` (the zip), `check_host.py` (does the host program still have what we use), `check_private.py` (no private data in the repository) |
| `licenses/` | The licence texts of the GPLv3 parts, rtw88 and lwIP ([NOTICE.md](../NOTICE.md)) |
| `docs/` | This file, [DETAILS.md](DETAILS.md), [TROUBLESHOOTING.md](TROUBLESHOOTING.md) and the pictures |

The top folder has `install.py` and `nbt_ssh.py` (the installer, run on your computer), `build.sh` and the documents.

## CarPlay

The host program can do wireless CarPlay with a *bridge board* on the USB port (its `docs/WIRELESS-BRIDGE.md`). We are that board, in software: `usbshim` shows
`nbt_carplay` a USB device `1d6b:0104` with one network interface and carries its Ethernet frames to `nbtwifi`. The CarPlay program itself is the host
program's, unchanged.

## Android Auto

The NBT's Bluetooth service rejects every incoming channel it does not know, Android Auto's too. So the service name `IAP`, which it does know, is registered
with Android Auto's UUID for the length of a session, and `aabt` has to accept the phone's request before the NBT rejects it. Afterwards `IAP` is registered
again exactly as the NBT does it.

The NBT used to win that race most of the time. Its library carries out only one rejection at a time and answers a second one "busy", and then the phone
is not rejected. The phone asks every 5.1–5.3 s, so from 5.04 s after its last request a second process of `aabt` (the *guard*) keeps the NBT busy
with rejections of nobody (address 0) until our answer to the phone is through. In the car the phone was then accepted at its first request.

Some phones that are on the car's Bluetooth already never ask for the service once it is registered. So while no phone asks and no channel is
open, `aabt` takes the registration out and makes it again: first after 6 s, then every 35 s, 20 times at most between two sessions (`AARENEW` in
`conf`: the seconds between them, `0` switches it off). The early one is only for a phone that has not asked at all since the start. It does not do that before the NBT has reported the last channel closed, and when the NBT refuses to take the registration
out, it is left as it is. Once a phone has said on its channel that it joined our Wi-Fi, nothing is renewed until that phone asks again or `aabt`
is started anew (the controller does that when the phone leaves the car's Bluetooth). Not tried in a car yet.

The car cannot ask for Android Auto, only the phone can. When it is silent for about 30 s all the same, the controller takes it off the car's
Bluetooth once and brings it back (`btlink <phone> k`): it waits 8 s for the phone to come by itself, then the NBT calls the phone's hands-free
service, as it does after a start. Once for a phone until the NBT restarts, never during a call (`AANUDGE=0` in `conf`: never). What it did is kept per phone in `aa-nudge` beside the controller: a phone that started Android Auto after it gets it after 10 s from then on, in every try; a phone it did not help twice in a row is left alone (take its line out of the file to begin again). Not tried in a car yet.

When `aabt` gives `IAP` back, it first waits until the NBT reports the phone's channel closed: deregistering earlier was accepted, but afterwards the service
could not be registered again until the head unit restarted. That is not the whole story yet: stopping `aabt` in the middle of a session can still
leave the NBT in that state (see [Known problems](TROUBLESHOOTING.md#known-problems)).

## Switching phones

After a session that ended well, the controller waits up to 12 s for the next phone on the car's Bluetooth (`next_ready`). If one is there, the same
or another, the NBT's iPod program stays stopped and the next session starts at once, instead of giving it back and stopping it again. After CarPlay the
iPhone only counts as gone when it has left our Wi-Fi: during CarPlay the host program disconnects the iPhone from the car's Bluetooth itself.
An Android phone that leaves the car's Bluetooth is noticed within 4–8 s.

When CarPlay dropped, the same iPhone keeps priority for 20 s (`CPWAIT`): an Android phone waits meanwhile, and if the iPhone is back on
the car's Bluetooth, CarPlay begins again. If it is back there but does not come to our Wi-Fi, the Android phone gets its turn when the 20 s are
over. The Android phone gets it at once when the driver ticks another phone (or unticks the iPhone) in iDrive's Bluetooth menu (`nbt_knob`
writes that in its log), or when the host program's "Maintain Bluetooth" is ticked: then the iPhone stays on the car's Bluetooth during CarPlay,
and its being gone from there means it is really gone. With it unticked (the host program's default, and what the installation asks for) that cannot be told:
the host program takes every iPhone off during CarPlay.

## Two things that restart the head unit

Found the hard way; keep them in mind when you change something:

- The Bluetooth channel must be called **`IAP1`**. With any other name the NBT's Bluetooth service crashes when the channel closes, and the watchdog restarts the NBT.
- When `IAP` is given back, it must be as a **client** (`type=DevA`, empty `uuidReg`). As a server it is accepted without an error, but no iPhone gets a channel until the NBT has restarted.

## Starting by itself

The host program's `boot.sh` has a hook for its developers: if `trace-cluster` exists, it runs `cluster-trace.sh`. Ours is a launcher of a few lines that starts
`wireless.sh auto` and, if it was switched on, the touch pad program ([src/touchpad/](../src/touchpad/README.md)). It also starts the connecting
animation from `langas/` beside our folder ([src/langas/](../src/langas/README.md), installed with us), unless `langas/isjungta` is there. A start counts as survived after 3 minutes; after two that were not, the program does not start again until somebody allows it.

## What the controller changes while it runs

Two things, both in RAM only: nothing of this is written to the disk, and all of it is gone after a restart of the NBT at the latest.

- **`/bin/usb`.** The host program finds phones by running `usb`. While the Wi-Fi adapter is plugged in, the controller makes `/bin/usb` a
  link (`ln -sP`, in the process manager's path space) to a small script of its own in `/fs/ram3/nbt-usb/`. The script runs the real
  `/usr/sbin/usb`; only while the controller runs, it leaves the adapter out of that list and, when a wireless session wants it, adds the
  stand-in device. The link stays when the controller stops (the script then gives the real list unchanged) and is gone after a restart.
- **`nbt_carplay` and `oneplus_native`**, the host program's two phone programs, which its `boot.sh` puts into `/fs/ram3/nbt-aa-native/`. Only
  during a wireless session, the one in use is renamed to `nbt_carplay.real` or `oneplus_native.real` and a short script takes its name. For
  the wireless device only (`--wireless`, or bus 9 device 1) it adds our USB stand-in from `shim/` or `aashim/` and a few settings, then it runs
  the real program; for a phone on the cable it runs the real program unchanged. At the end of the session the original gets its name back.

## Limits of the design

- Only the RTL8821AU chip is built in (`src/wifi/rtw88/rtw8821au.c` lists further adapters with it; only `2357:011e` was tried in our car. `2357:011f`, the T2U V3, is looked for too: the controller tells `nbtwifi` which of the two it saw, in `NBTWIFI_ADAPTER`).
- The channel is 36, with 802.11n. Whether and how 5 GHz may be used in a car differs from country to country.
- It works with three versions of the host program only: nbt-aacp 2026.12.14.44 and 2026.12.14.48, and the package nbt-android-auto 2026.12.14. `wireless.sh host` compares the version of the slot that runs with them, and with any
  other nothing of ours starts: neither the controller nor the animation nor the touch pad program. `install.py` refuses to install, start or enable
  there. Later versions of the host program look for phones in another way and bring wireless CarPlay of their own for the same Wi-Fi adapter. A weekly
  job in this repository looks for changes in what we hold on to.
