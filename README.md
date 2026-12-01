# USB.386: USB for Windows for Workgroups 3.11, without real-mode code

A modified version of [WINUSB 1.2](https://github.com/ages2001/WINUSB) by ages2001. WINUSB supports DOS and Windows 1.0 to ME and, on Windows 3.x, starts from its DOS driver. This version is for Windows for Workgroups 3.11 only and needs no DOS driver: one VxD, loaded from SYSTEM.INI, does everything in ring 0.

## What works

- UHCI, EHCI and xHCI controllers, and hubs.
- Keyboards, mice and tablets. `WINMOUSE.DRV` also drives a PS/2 mouse from ring 0.
- Disks and memory sticks (FAT12, FAT16, FAT32), plugged in and out while Windows runs. They get drive letters from [FAT32.386](https://github.com/jedixo/fat32-wfw311), with 32-bit file access.
- A stick that is in when the computer starts keeps its MS-DOS letter; its transfers are done in ring 0 too.
- WINUSB's USB sound and cameras are still in the source, but I have not tried them here.

## Installing

1. Copy `bin\USB.386` and `bin\WINMOUSE.DRV` to `WINDOWS\SYSTEM`.
2. In `SYSTEM.INI`, add `device=usb.386` to `[386Enh]`, and set `mouse.drv=winmouse.drv` in `[boot]`.
3. For drive letters, install FAT32.386 (a version from December 2026 or later).
4. Do not load `WINUSB.SYS`.

Options: `[WINUSB] Options=/R:n` sets the number of drive slots (default 2, at most 4). `[FAT32] USB=0` turns the letters off.

## Known problems

- OHCI controllers fail during transfers in QEMU. The cause is not known.
- After Ctrl+Alt+Del in a DOS box, Windows treats Alt as held on a USB keyboard.
- Formatting a USB drive is not supported.
- A stick's MS-DOS letter goes away when Windows ends, until the computer is restarted.
- Tested in QEMU only.

## Building

`build.sh`, in Git Bash on Windows, with Open Watcom v2 (`WATCOM_DIR`, default `C:\WATCOM`), NASM and Python 3.

The first commit is WINUSB 1.2's source, unmodified. Our changes (December 2026) follow and are listed in [README.TXT](README.TXT). `MANUAL.md` is WINUSB's manual.

## License

GPL-3.0, as WINUSB. Copyright of the original: ages2001.
