[← Back to the README](../README.md)

# Troubleshooting

The *host program* below is [nbt-aacp](https://github.com/valinet/nbt-aacp).

## The computer part

Errors on your computer, before anything reaches the car.

**Windows, `nbt-wireless.bat`** (for the experimental window see [its page](WINDOW.md#something-does-not-work)):

| What you see | What to do |
|---|---|
| "Unpack the whole zip first" | Right-click the zip, "Extract All…", and double-click `nbt-wireless.bat` in the new folder. It needs all the files beside it |
| "The publisher could not be verified. Are you sure you want to run this software?" | It is not signed. If you downloaded it from [our releases](https://github.com/aurimelisprojects/nbt-wireless/releases/latest), press "Run". If Windows shows "Windows protected your PC" instead: "More info", then "Run anyway" |
| It says that files are missing, although you unpacked everything | Your antivirus program may have removed them: look into its history. Delete the folder and unpack the zip again |
| The release has no file with "windows" in its name, or you want to use your own Python | Take the other `.zip`, install [Python ↗](https://www.python.org/downloads/) 3.9 or newer, open the folder where `install.py` is, click its address bar, type `cmd` and press Enter. Once: `py -m pip install -r requirements.txt`; then the commands below with `py` instead of `python3` |

**macOS, Linux:**

| What you see | What to do |
|---|---|
| "No such file or directory" with `install.py` or `requirements.txt` | The terminal is in another folder, or the zip is not unpacked. Unpack it, and open the terminal in the folder where `install.py` is |
| "paramiko is missing" | `. .venv/bin/activate` first, in every new terminal; if there is no `.venv` yet, the whole line from [Install](../README.md#macos-linux) |
| Nothing shows while you type the password | That is how it should be: type it to the end and press Enter |

## The car part

Connect the ENET cable, switch the ignition on and choose **5 Status** and **1 Check** in the Windows menu, or run on macOS and Linux:

```sh
python3 install.py status      # what it is doing now: the last line "waiting: …" gives the reason
python3 install.py check       # "good" = as it should be, "note" = not so, "BAD" = it cannot be installed like this
```

| What you see | What to do |
|---|---|
| **It worked, and after a restart of the car nothing comes**; `status`: "not running", "Automatic start: off" | The automatic start is off after every `install`. `start` starts it now, `enable` lets it start by itself from now on |
| `status`: "no more automatic starts" | The NBT restarted twice within 3 minutes of a start or a session. `enable` switches it on again; then wait at least 3 minutes between restarts |
| `status`: "waiting: no Wi-Fi adapter" | Pull the adapter out and plug it in again. Only the TP-Link Archer T2U Nano (USB ID `2357:011e`) and the T2U V3 (`2357:011f`) are taken. The T2U V3 is not tried in our car |
| `status`: "waiting: an iPhone is on the cable" | Unplug the phone's cable |
| `status`: "waiting: no phone with CarPlay or Android Auto on Bluetooth" | Connect the phone to the car in iDrive's Bluetooth menu. If it is connected and this stays, see the next line |
| **iDrive shows "Wireless needs coding: set BTAS_IAP = aktiv in HU_NBT"** | The NBT's iPod program does not run, and the NBT did not let us open the iPhone's channel. It needs [the coding BTAS_IAP](DETAILS.md#the-coding-btas_iap) |
| **The update said "NOT FINISHED"** | Do the update once more: it goes on from where it stopped |
| **The phone is on the car's Bluetooth, but CarPlay or Android Auto never starts** | The coding `BTAS_IAP` may be off, and opening the channel without it did not work. A sign of it: no cover art in iDrive when music plays from an iPhone over Bluetooth. How to see it and set it: [The coding BTAS_IAP](DETAILS.md#the-coding-btas_iap) |
| **CarPlay works without the cable, Android Auto works over the cable, but wireless Android Auto never starts**; `status` or the log: "Android Auto did not answer within 180 s" | A known problem: [some Android phones never ask](#known-problems). The NBT now tries to wake such a phone by itself: keep the phone unlocked and wait 3 minutes, without pairing it again meanwhile. On the phone: in the Android Auto settings tap "Version" until developer mode is on, then ⋮ → Developer settings, and see that "Wireless Android Auto" is ticked. Still nothing? Please [tell us](https://github.com/aurimelisprojects/nbt-wireless/discussions/new?category=car-reports), with the phone's model |
| **The phone asks for a Wi-Fi password**, or you look for the car's Wi-Fi in the phone's settings | Nothing has to be chosen or typed on the phone: it gets the Wi-Fi's name and password from the car over Bluetooth and joins by itself. Only the Bluetooth pairing in iDrive is needed. If it does not connect by itself, see the other lines of this table |
| `status`: "this phone is not ready (connect it with the cable once)" | Plug the phone's cable in in place of the adapter, wait until CarPlay or Android Auto shows, then put the adapter back |
| `status`: "5 failures in a row" | Pull the adapter out and plug it in again, or switch the ignition off and on: then it tries again |
| `status`: "waiting: Bluetooth does not answer", or **Android Auto does not come back** after `stop`, `install`, `uninstall` or `disable` | Restart the NBT |
| `check`: "the host program has not saved the car's Bluetooth address yet" | Switch "Maintain Bluetooth" off in the host program's settings in iDrive, restart the NBT, wait a minute |
| "the NBT refused the password" | It is the root password for SSH. Type it by hand instead of pasting it. The Windows menu asks again at once |
| "no connection to the NBT" | Ignition on, ENET cable in at both ends. Another address or port: `--host`, `--port` ([Install](../README.md#install)) |
| **No connecting animation, or the iDrive Touch pad does nothing** | The animation is only for 1280x480 screens and CarPlay; the touch pad is off unless you installed with `--touchpad` |

**Still not solved?** Write it under [Problems](https://github.com/aurimelisprojects/nbt-wireless/discussions/new?category=problems). The form asks for what `status` and `check` print, and for the log lines around
that time: `python3 install.py logs` (Windows: **6 Logs**) copies the logs to `logs/<date>/` in the folder of nbt-wireless on your computer.

**Your logs contain private data: Bluetooth addresses, names of phones, maybe names from calls.** Do not attach the folder as it is. Copy only the lines around the
fault and replace addresses (`00:11:22:33:44:55`), names and telephone numbers. The Wi-Fi password is already removed by `logs`. Never publish the NBT's
password, the VIN, or files from `backups/`.

Problems that also happen **over the cable** belong to the [host program](https://github.com/valinet/nbt-aacp), but say there that this add-on is
installed, or better try without it first.

## If something goes wrong

- **`install` broke off** (connection lost, an error): run it again. It first puts the earlier version back, or deletes the unfinished new one;
  `check` says when something of that kind is left. The automatic start is off after every `install` until you `enable` it.
- **Before `enable`**, a restart of the NBT is enough: nothing of ours starts. `disable` stops it and switches the automatic start off,
  `uninstall` removes everything of ours ([Switch off, uninstall](../README.md#switch-off-uninstall)). Without the Wi-Fi adapter no wireless session begins.
- **After `enable`**, if the NBT restarts twice within 3 minutes of a start or of a session, the controller does not start by itself any more
  (`status` says why, `enable` allows it again). The touch pad program stops the same way after two restarts within 60 s of its first session,
  the animation after two restarts while it was shown; `install` lets them start again.
- **After an update of nbt-aacp the phone does not come without the cable any more:** nbt-wireless works only with nbt-aacp 2026.12.14.44 and 2026.12.14.48, and with the package
  nbt-android-auto 2026.12.14, and does not start with another version; `status` says "NOT STARTED". Go back to a slot with one of these (iDrive: "About" → "Reboot and use slot …"), or remove nbt-wireless with
  `uninstall` and use what the new version offers.
- **No SSH:** nothing of ours can be switched off or removed without it; unplug the adapter, and get SSH back as the host program's README says
  ([Requirements](https://github.com/valinet/nbt-aacp#requirements-before-you-start)). The host program's own safety net for a version of it that
  crashes is step 5 of [its install steps](https://github.com/valinet/nbt-aacp#steps).

## As designed

These are not faults: it works this way on purpose, or the car does.

- The phone joins the car's Wi-Fi by itself. You never choose that network or type its password on the phone.
- During CarPlay the iPhone is not on the car's Bluetooth, so Bluetooth music from it is not there: the sound comes through CarPlay. The host program takes the iPhone off for that time.
- The connecting animation ends when CarPlay's first picture comes, so it may stop in the middle.
- The NBT's Bluetooth may turn the Android phone down a few times before it accepts it; then Android Auto takes longer to come.
- From switching the head unit on to CarPlay takes longer than the [20–27 s](DETAILS.md#what-is-proven) from the start of our program: first the iPhone has to connect to the car's Bluetooth.
- If the Android phone vanishes suddenly (out of range, switched off), the old picture may stay for up to 20 s.
- "Disconnect" inside the Android Auto app: it does not come back by itself.
- If the head unit restarts twice within 3 minutes of a start, the program does not start a third time: see [Switch off, uninstall](../README.md#switch-off-uninstall).

More in [Limits of the design](HOW-IT-WORKS.md#limits-of-the-design).

## Known problems

Seen, and not solved.

- **Some Android phones never start wireless Android Auto**, although CarPlay works without the cable and Android Auto works over the cable.
  The NBT is ready and waits; the phone never asks for the connection over Bluetooth. Five people reported it, with Samsung and Xiaomi phones.
  In our car the phones ask by themselves, so we cannot see it there. Since `v2026.12.25` the NBT registers the Bluetooth service anew while
  the phone is silent, and connects the phone's Bluetooth anew once. One [report](https://github.com/aurimelisprojects/nbt-wireless/discussions/8)
  so far: two phones that never started connect with it. Which of the two steps helps is not known yet: whether it works for you or not,
  please [tell us](https://github.com/aurimelisprojects/nbt-wireless/discussions/new?category=car-reports).
- **Stopping our program while Android Auto runs** (`stop`, `uninstall`, `disable`; `update` refuses) can leave the car's Bluetooth unable to take
  Android Auto again until the head unit restarts (seen 3 times in 5). Do it while CarPlay runs or no phone is connected.
- **Once the head unit restarted by itself during wireless Android Auto** (with an earlier version): the NBT's own video decoder crashed
  after only a few pictures had come through. After the restart Android Auto connected again by itself. Seen once; the cause is not known
  for sure.

[← Back to the README](../README.md)
