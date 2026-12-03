# Music Drop — iPod nano 7G NanoApps music sync

Homebrew NanoApps app for the iPod nano 7th gen (Mid 2015) running
[NanoApps](https://github.com/nfzerox/NanoApps) firmware. Drop MP3s into
`/Music` on the iPod disk, open **Music Drop**, tap **Sync** — it rebuilds
the signed music database on-device so the native Music app sees the new
tracks. The device auto-reboots after a successful sync so the library
reloads without a manual restart.

## What it does

1. Scans `/Music` (and any MP3s already under `iPod_Control/Music`).
2. Reads tags and cover art.
3. Rewrites the signed library (`Library.itdb`, `Locations.itdb`,
   `Dynamic.itdb`, `Extras.itdb`, `Genius.itdb`) via the nanosync-core
   SQLite + HASHAB writer.
4. Writes a run log to `/Apps/Data/NanoSync/sync.txt`.
5. Auto-reboots the iPod ~1.6 s after a successful sync (deliberate
   kernel-panic reboot, which the Nano 7 survives cleanly).
   On failure it shows an error card with a **Tap to retry** button.

## Files

| File | Purpose |
|------|---------|
| `musicdrop.c` | LVGL UI + sync orchestration |
| `syscalls.c` | Minimal newlib stubs (`_exit`, `_write`, `_sbrk`, …) |
| `mini_fmt.c` | Tiny `printf`-family formatter (replaces newlib `snprintf`) |
| `Makefile` | NanoApps app build (`LV_SURFACE := 1`) |
| `Info.plist` | App identity / icon glyph `music` (color `#38b2ac`) |

## Prerequisites

This app is part of the NanoApps SDK tree and reuses the nanosync-core
library sources from `nano7-untethered/music-sync/`:

- NanoApps SDK: `<repo>/NanoApps/sdk` (LVGL, `hb_sdk.h`, `hb_prefs.h`)
- nanosync-core: `<repo>/nano7-untethered/music-sync/csrc` + `third_party`
- ARM toolchain + newlib

## Build

Inside the NanoApps repo, place this folder at `apps/musicdrop/`:

```sh
cd NanoApps
./start build musicdrop
```

Output: `NanoApps/apps/musicdrop/build/musicdrop.hbapp` (~724 KB with LVGL).

Package an installable zip:

```sh
./start package musicdrop   # -> build/packages/musicdrop.zip
```

## Install

1. Put the iPod into Disk Mode ("OK to disconnect").
2. Mount the disk, e.g. `udisksctl mount -b /dev/sda1`.
3. Copy the `Music Drop.nanoapp` folder (from `build/packages/musicdrop.zip`)
   into `/Apps/` on the iPod.
4. Make sure `/Apps/Data/NanoSync/guid.txt` contains the iPod's USB serial
   (the GUID used by the signed HASHAB library output).
5. Eject/unmount and reboot to the Home screen; **Music Drop** appears as an
   app icon.

## Use

1. Unplug, enter Disk Mode, copy MP3s into `/Music`.
2. Reboot to Home, open **Music Drop**.
3. Tap **TAP TO SYNC** — progress bar + status show scan/tag/database work.
4. On success a "Sync complete" card appears, then the iPod reboots itself.
5. Reopen the native **Music** app — the new tracks appear.

If sync fails, tap **Tap to retry**. The detailed log is at
`/Apps/Data/NanoSync/sync.txt` on the iPod disk.

## Notes

- The app uses LVGL (`LV_SURFACE := 1`) with Montserrat fonts and the
  `hb_color_*()` theme panels/buttons, matching NanoApps' `notes.c` /
  `clock.c` style.
- The ~724 KB image is near the NanoApps launch-size comfort zone (~500 KB).
  If the app hangs or reboots on open, switch to `RAW_SURFACE := 1` and
  rebuild; the raw-surface build was ~460 KB and launched reliably.

## License

Inherits NanoApps / nanosync-core licensing; see each dependency's source
headers.
