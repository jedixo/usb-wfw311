USB.386 - USB in 32-bit code for Windows for Workgroups 3.11
===========================================================

WINUSB 1.2 by ages2001 (github.com/ages2001/WINUSB, GPL-3.0, LICENSE) with changes, so that
it needs no real-mode part: WINUSB.SYS is not loaded; SYSTEM.INI has device=usb.386.

  build.sh [WORKDIR]   USB.386, WINMOUSE.DRV, WINWHEEL.EXE, USBTREE.EXE (Open Watcom, NASM)
  src\                 WINUSB 1.2's source with our changes:

  vxd\usbbd.c (new)    each drive slot is a BlockDev device (not INT 13h; pseudo drive 60h +
                       slot) that FAT32.386 gives a drive letter; 'FLPY' at +70h and a media
                       function at +74h as in FLOPPY.386
  core\blk.c           slots without the DOS driver (blk_make_slots), FAT32 volumes get them
                       (blk_fat32_any), disks that have DOS letters through the BIOS do not
  vxd\platvxd.c        the standalone start (until now for Windows 95/98/ME) serves Windows
                       3.1x: BIOS drives read first (bios_scan); a stick that was in at the
                       start keeps its DOS letter, its INT 13h transfers are done here; the
                       letter goes when Windows ends. PM API 5: requests from any memory
                       vxd_control() looks at the message before it reads cb (the BSS still has
                       the previous session's data then: page fault at the second start)
  vxd\ps2.c            a mouse that does not answer F6h (set defaults) is used: PCem's
                       IntelliMouse has no F6h and was left dead
  core\ohci.c          logs an unrecoverable error

Options: SYSTEM.INI [WINUSB] Options=/R:n (drive slots, default 2, at most 4); [FAT32] USB=0
turns the letters off. WINMOUSE.DRV is the mouse driver (USB mice, and PS/2 in ring 0).

Tested in QEMU: UHCI, EHCI, xHCI: keyboard, mouse, tablet, hub, stick hot plugged and
unplugged, 163 files copied and compared, at boot and in a second Windows session.
Known problems:
  - OHCI: QEMU's controller stops with an unrecoverable error during transfers (cause not
    found; the trace shows nothing wrong before it).
  - After Ctrl+Alt+Del in a DOS box, Windows takes Alt as held with a USB keyboard.
  - FORMAT of a USB letter; letters of slots are there even when empty (not in File Manager).
  - Not tried on real hardware.
