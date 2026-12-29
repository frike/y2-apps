# Foreground applications on the Y2

This design describes our earlier Beta 9.3.69 experiment. [Y2Linux now supports native apps](https://github.com/SchulzCode/Y2Linux/issues/183#issuecomment-8130972895). See [the Beta 10 guide](y2linux.md) for the current packages.

The experiment asks how a user can temporarily give an offline native application the screen and controls, then return to the music player. The existing [Y2Linux developer guide](https://github.com/SchulzCode/Y2Linux/blob/main/docs/developer/README.md) and [maintainer discussion](https://github.com/SchulzCode/Y2Reborn/issues/226) are the starting points.

## What runs where

1. The [Reborn patch](../integration/reborn-apps.patch) starts an explicit session from Home → Games. The Games row uses the existing Home visibility and ordering settings. Reborn owns the display and input devices and retains its media loop, volume buttons and power handling.
2. A small [opener](../src/open_apps.c) obtains read-only handles for a bounded set of package files and drops privileges. The [launcher](../src/menu.c) verifies owner signatures, lists the games and runs only the selected entry.
3. Each [hosted client](../src/hosted.c) reads normalized controls as ARM Linux input events and sends complete 480 × 360 RGBA frames over a Unix socket. Idle screens sleep. Back returns to the selected icon. Holding Back asks Reborn to end the session.
4. A crashed child ends the whole stream so a partial frame cannot be interpreted as the next application.

## Evidence and tradeoffs

Hardware tests on an Innioasis Y2 covered all five games, copying four game folders over USB, opening Games from Home and returning with Back. See [the device report](usb-device.md) and [test coverage](testing.md). The screenshots are from preview renderers and emulation.

This is a trusted-code experiment. Signatures verify origin, while a separate process improves fault isolation. Filesystem, network and resource access still need stronger limits for a general third-party distribution system. Full 30 fps output moves about 20.7 MB per second before texture upload. Battery life, sustained frame pacing, playback continuity and updates need further testing on hardware.

## How could players accept games from other authors?

**Current behavior.** The launcher contains a single owner public key. An author can use the [standalone starter](../starter/README.md) to build a game and share its source. The player owner reviews that code, rebuilds it and signs locally. There is no enrollment UI, public distribution service or upstream agreement.

**Proposal for discussion.** A first release could keep installation offline. A developer would publish a signed AppDir and a public Ed25519 key. An owner could copy a package by USB or microSD. An account, storefront and central game signing service would all be optional.

1. The developer keeps their private key and publishes a fingerprint through a channel the owner can check independently. The player displays the fingerprint computed from the actual public key. A name or picture supplied with a package establishes no identity.
2. The owner opens Settings deliberately. Inserting a card or opening the games list never grants trust. Start with approval for one exact signed build. Let the owner separately allow updates for that signing key and game ID. Trusting every game from a publisher would be a broader, explicit choice.
3. Keep the approved public keys, game IDs and update policy in owner-controlled persistent settings. The launcher can read these decisions. Games must have no write access to them. Test persistence across OTA. Keep firmware update keys entirely separate. A family mode could require a parent PIN for changes.
4. Verify the signed manifest and every file before loading a package. A replacement publisher key needs fresh approval. Removing trust blocks future launches. With offline distribution, owners would need a way to receive and act on revocation notices.

Before general distribution, limit native code access to files, network and resources, and test recovery when a process hangs. A signature identifies the signing key and covers package bytes. It cannot certify code quality, age suitability or safety. A later catalog could list screenshots and links while leaving approval on the player.

## Open design question

Could a standalone app request a foreground session and receive Back, suspend and shutdown events through an existing platform interface? The current experiment requires a release-specific change to Reborn. A small Wheel Check example could exercise such an interface without requiring a game, package catalog or permanent service.
