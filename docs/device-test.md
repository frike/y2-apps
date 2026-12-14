# First Y2 hardware test

14 December 2026 · Y2Linux Beta 9.3.69 · Innioasis Y2

**Result**  The owner confirmed that Orbit Break opened and ran on the physical player. The device booted the modified Reborn build. The Mac had no access to the screen after disconnect, so this is an owner-observed launch.

## Finding the game

1. Open Settings → System → About, highlight Version and press Center seven times.
2. Open Diagnostics, then scroll to **Y2 Apps · Lab** at the bottom.
3. Choose Orbit Break. Center serves or pauses, and the wheel moves the paddle. Back returns to the launcher. Back again returns to Diagnostics.

## What was verified

- The boot and recovery payloads and partition table prefixes matched the expected release. After filesystem journal replay on an offline copy, all 1,990 original system entries matched the stock build by content, type and mode. The player had also created 15 runtime entries.
- The private system copy retained those 15 additions. The only replacement was Reborn. All 11 payload files matched the tested lab build. This player-specific filesystem has a different hash from the generic lab image.
- Before installation, two complete reads of each of the 820 MiB system and 800 MiB data partitions matched the respective private Mac backup. A filesystem check passed on a disposable copy of the data backup.
- Only the first 512 MiB of the system partition were written. A full readback matched the prepared image and the preserved system tail. Y2DATA matched its pre-install backup byte for byte before reboot. Boot, recovery and partition table checks passed again.
- The Mac holds the backup separately from this repository. Do not publish the partition files or player-specific image.

## Unverified on hardware

The launch confirms that the game can run on a Y2. There are no independent hardware measurements of frame rate, battery use or audio continuity. Wheel Check, sleep and resume, paired device reconnection, post-boot settings, signed OTA and physical restoration are still unverified. A future [official system update](https://github.com/SchulzCode/Y2Linux/blob/main/docs/RECOVERY-AND-UPDATES.md) should be expected to remove the local additions.
