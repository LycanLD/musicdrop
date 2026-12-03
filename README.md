# Music Drop

NanoApps application for the iPod nano 7G (Mid 2015) that rebuilds the
on-device music library from files placed in `/Music`. It is a front end to
the `nanosync-core` library builder; the sync runs on the device and the iPod
reboots on success so the native Music app reloads the updated library.

## Features

- Scans `/Music` and existing `iPod_Control/Music` content.
- Reads MP3/MP4/WAV/AIFF tags and embedded cover art.
- Rewrites the five library databases (`Library.itdb`, `Locations.itdb`,
  `Dynamic.itdb`, `Extras.itdb`, `Genius.itdb`) and signs `Locations.itdb`
  with the device GUID.
- Writes a run log to `/Apps/Data/NanoSync/sync.txt`.
- Reboots the device approximately 1.6 seconds after a successful sync.
  Failed syncs display an error card with a retry button.

## Screenshots

Idle screen:

![Idle screen](screenshots/screenshot0002.png)

Restarting after a successful sync:

![Restarting screen](screenshots/screenshot0003.png)

The same restarting state captured a second time:

![Restarting screen, second capture](screenshots/screenshot0004.png)

## Contents

| File | Purpose |
|------|---------|
| `musicdrop.c` | LVGL interface and sync orchestration |
| `syscalls.c` | newlib stubs for the freestanding target |
| `mini_fmt.c` | minimal `printf`-family formatter |
| `Makefile` | NanoApps build (`LV_SURFACE := 1`) |
| `Info.plist` | bundle identity and home-screen icon glyph |

## Credits

This app is a UI and integration layer. The library-writing code is not
original to it.

- [NanoApps](https://github.com/nfzerox/NanoApps) (nfzerox) — SDK, LVGL
  integration, untethered firmware and app framework.
- [nano7-untethered](https://github.com/olievans123/nano7-untethered)
  (olievans123) — `nanosync-core`: the C library builder, filesystem and
  tag readers, artwork decoder, incremental cache, and the `hashab/` signing
  code used under `music-sync/`.
- The nanosync core is a port of `nanodb.py`, the original drag-and-drop
  music builder for the nano 7G; its database schema was derived from a
  library written by iTunes for firmware 1.1.2.
- [hashab](https://github.com/dstaley/hashab) (dstaley) — HashAB signature
  implementation, used via `nano7-untethered/music-sync/hashab/`.
- [SQLite](https://www.sqlite.org/) 3.46.1, [miniz](https://github.com/richgel999/miniz),
  and stb_image — bundled in nanosync-core's `third_party/` directory.
- [LVGL](https://github.com/lvgl/lvgl) 9 — GUI toolkit provided by the
  NanoApps SDK.

## Building

Requires the NanoApps SDK, the nanosync-core sources from
`nano7-untethered/music-sync/`, and `arm-none-eabi-gcc` with newlib.

Place this repository at `NanoApps/apps/musicdrop/`, then:

```sh
cd NanoApps
./start build musicdrop
./start package musicdrop
```

The build produces `apps/musicdrop/build/musicdrop.hbapp` (~783 KB) and a
zip at `build/packages/musicdrop.zip`.

## Installing

1. Enter Disk Mode on the iPod and mount its disk.
2. Copy `Music Drop.nanoapp` from the package zip into `/Apps/`.
3. Ensure `/Apps/Data/NanoSync/guid.txt` contains the device's 16-digit USB
   serial. The library signature is keyed to this value; a missing or wrong
   GUID causes the firmware to reject the library.
4. Unmount, eject, and reboot to the Home screen.

## Usage

1. Enter Disk Mode and copy audio files into `/Music`.
2. Reboot, then open **Music Drop** from the Home screen.
3. Tap **TAP TO SYNC**.
4. On success the application displays a result card and reboots the iPod.
   The new content appears in the native Music app.
5. On failure, tap **Tap to retry** and inspect
   `/Apps/Data/NanoSync/sync.txt`.

## Limitations

- The compiled LVGL image is above NanoApps' ~500 KB recommended app size.
  If it fails to launch, change `LV_SURFACE := 1` to `RAW_SURFACE := 1`
  and rebuild. The raw-surface build was approximately 460 KB and launched
  reliably, but uses a smaller font and manual touch handling.
- Supported audio formats are those handled by nanosync-core and the
  iPod firmware: MP3, AAC, Apple Lossless, WAV and AIFF. FLAC and Ogg are
  not supported.
