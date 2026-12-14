# Signed launcher on the physical Y2

14 December 2026 · Innioasis Y2 · Y2Linux Beta 9.3.69

The second installation started from the [two-app lab](device-test.md) on the configured player. The owner authorized a system-only update conditional on a fresh verified backup. No erase, boot image write, recovery write or settings partition write was issued.

**Hardware result** · After disconnecting USB, the owner confirmed that Downhill, Maze Escape, Snake and Space Courier each opened and played on this Y2. The USB packages were added after the one-time host update. The Mac could verify the transfer, while the owner checked gameplay on the physical screen. The full level simulations used the Mac. Battery use, long sessions and OTA behavior remain unmeasured.

## Backup and system

- The Mac saved 820 MiB of ANDROID and 800 MiB of USRDATA to a new private directory. Both complete second reads and both disk files matched by SHA-256. A filesystem check passed on a disposable copy of Y2DATA.
- After journal recovery on a temporary copy, all 2,004 expected system entries matched the first lab. The new image preserved the 15 runtime additions. Only Reborn and the launcher changed. The new system opener was added. The 12 deployment files matched the offline build.
- The updater wrote 512 MiB of Y2ROOT. The complete system readback matched the prepared image and the preserved 308 MiB tail. All 800 MiB of Y2DATA matched the pre-update backup before reboot. Boot, recovery and partition-table checks passed again.
- The owner confirmed normal Reborn startup. The Mac then recognized the player in MTP mode.

## USB transfer

The four games arrived separately over MTP under Internal Storage → Apps. The transfer client verified each Ed25519 signature, wrote the six required files per AppDir with the signature last, then read all 24 files back byte for byte. A fresh MTP connection repeated the 24 comparisons and wrote nothing. The private key remains on the Mac.

The player still uses the Diagnostics entry. The OTA updater itself has not been modified. A later system update may remove the entry, and OTA behavior has not been tested.

[How to build and copy one signed game](signed-games.md)
