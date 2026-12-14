# Keeping the Y2 configured during development

13 December 2026 · [Y2Linux Beta 9.3.69, baseline 322](https://github.com/SchulzCode/Y2Linux/releases/tag/baseline-322) · [Local test results](developer-checks.txt)

**Historical, offline study.** See the [subsequent device test](usb-device.md) for what happened on hardware. A custom system can be packaged without a replacement settings partition. The [local hosted prototype](hosted.md) now exercises two apps under ARM emulation without an administrator login. The stock release has no documented way to enroll the first developer key in place.

## What we verified

| Route | Effect on this installation |
| --- | --- |
| USB developer mode | Changes the USB functions. SSH still requires a provisioned owner key. The absence of that key prevents the SSH service from starting. [USB contract](https://github.com/SchulzCode/Y2Linux/blob/eca587bdf87193fc7017d4e6b68347f8ddeb2af2/platform/contract.json#L8749) · [SSH prerequisites](https://github.com/SchulzCode/Y2Linux/blob/eca587bdf87193fc7017d4e6b68347f8ddeb2af2/platform/crates/y2-platform/src/commands/devices/ssh.rs#L73-L90) |
| Official first-owner image | Initializes USRDATA, also called Y2DATA. This replaces settings, the library database, radio files, Wi-Fi and Bluetooth state. The [personalization tool](https://github.com/SchulzCode/Y2Linux/blob/eca587bdf87193fc7017d4e6b68347f8ddeb2af2/tools/production/owner_data.py#L45-L80) expects an unused template. |
| System-only package | The [documented preserving profile](https://github.com/SchulzCode/Y2Linux/blob/main/docs/INSTALL.md#updating) selects BOOTIMG and ANDROID, the Linux root filesystem. It excludes USRDATA, internal media and recovery. Installing the same public build this way would leave the missing key missing. |
| Removable SD development system | The [current development build entry point](https://github.com/SchulzCode/Y2Linux/blob/eca587bdf87193fc7017d4e6b68347f8ddeb2af2/tools/build/development.py) retires the old SD-root workflow. An AppDir copied to an SD card has no launcher in this release. |
| Export Player Data | The [Reborn action](https://github.com/SchulzCode/Y2Reborn/blob/db91c21b9bc976b7e03f406efdc2a9247e70a96f/crates/reborn-platform/src/client.rs#L236) includes a database snapshot, session settings and the preferred Bluetooth peer. The [export contract](https://github.com/SchulzCode/Y2Linux/blob/eca587bdf87193fc7017d4e6b68347f8ddeb2af2/docs/architecture/platform-maintenance-v1.md#L13-L23) excludes pairing secrets and leaves Wi-Fi credentials out by default. It describes authenticated retrieval and provides no automatic import. The export itself resides on Y2DATA. |

The Mac updater's [Keep Settings option](https://github.com/y1-community/Innioasis-Updater/releases/tag/2.5.6.5) depends on firmware compatibility. Its packaged documentation describes separate base and preserving profiles. We inspected the package without launching the updater. No live write plan was tested. The presence of both profiles in a folder is insufficient evidence of which profile a tool will apply.

## From investigation to device testing

1. The Mac build now uses the matching Reborn source and the shared libraries from the signed release. It changes a local copy of the root filesystem. The [standard upstream build](https://github.com/SchulzCode/Y2Linux/blob/main/docs/BUILDING.md#1-host-requirements) targets x86-64 Linux. The Mac experiment cross-compiles only the application and reuses the platform.
2. Reborn keeps the screen and input devices. The hosted demo uses UID and GID 65534 and exits on a broken connection. The app session is temporary. The emulator tests cover menus, app input, crash handling and synthetic settings. Sleep, power consumption, controller latency and simultaneous physical audio playback still require a test device.
3. Test on a spare player first. Hold the data and library schemas, updater trust, channel and version rules constant. Compare settings, library and pairings across boot. Keeping the partition out of a flash cannot prevent a program from changing it later.
4. For a daily player, require a private, independently verified backup and a tested recovery route before considering a write. The [official verifier](https://github.com/SchulzCode/Y2Linux/blob/eca587bdf87193fc7017d4e6b68347f8ddeb2af2/tools/production/verify_readback.py) compares Y2DATA before and after the operation, before normal boot changes state. The offline study used synthetic data. Subsequent device backups contain sensitive material and are kept outside the project.
5. Seek an upstream handoff for lasting support. An [official update](https://github.com/SchulzCode/Y2Linux/blob/main/docs/RECOVERY-AND-UPDATES.md) replaces the system image. Expect local system additions to disappear after a successful update. A modified build's update and rollback behavior must be tested separately.

## Limits of the checks

The [offline checker](../tools/check_profiles.py) matched the locally retained manifest and both installation profiles. It compared all 21 rows, including the 800 MiB data partition, and rejected three inappropriate test cases. The signed official OTA files were verified separately with the release public key. Decompressed boot, root and recovery images matched the recorded first-install hashes. These are original system files. They cannot recover personal settings.

We ran the upstream verifier against temporary simulated data, original partition-table prefixes and the verified official images. It accepted matching data and rejected a one-byte difference. These tests establish what the tooling checks. They say nothing about the live contents of a player, flash reliability or the success of a restore. No player writes, SSH provisioning, exports or hardware tests took place during this investigation.
