# Soloify on the Q2 and M1 Plus

| Device | Minimum firmware for the shared card app |
| --- | --- |
| Shanling Q2 | Q2 Pod 2.0.2 |
| Shanling M1 Plus | Q2 Pod 2.0.3-m1.1 |

Both devices use the same `.soloify` ZIP. Soloify appears under **Streaming** and
runs alongside standalone Spotify (`.librespot`). Set up the [bridge](setup.md)
before opening Soloify.

## Install from the App Store

Until Soloify is in the shared catalogue, put the following line in
`/mnt/mmc/.q2/custom-sources.list` on the card:

```text
jtliang24/q2-soloify Soloify
```

The App Store installs the GitHub release marked Latest. For a prerelease,
download the matching `soloify-card-0.0.3.zip` from [Soloify releases](https://github.com/jtliang24/q2-soloify/releases)
and extract it to the card's root. Keep the hidden `.soloify` folder and its
existing settings when replacing the release files.

Open **Streaming → Soloify → Account** and [pair the device](setup.md#pairing-the-device).
Choose a track in Soloify or select **soloify** in the Spotify phone app's device
picker. Hold Play/Pause over a track to enqueue it. Double-press Centre on Now
Playing to scrub with the wheel.

## Configuration

**Streaming → Soloify → Configuration** is immediately below Account.

- **Delay** offers Automatic and 1, 2, 4 or 6 seconds. Automatic uses the
  selected endpoint's `buffer=` when present, otherwise 1 second on LAN or
  4 seconds away. A valid legacy delay, including 8 seconds, remains selected
  and displayed until changed.
- **Quality** offers Bridge default and 96, 128 or 160 kbit/s.

The relay reads both settings on each connection. Choose **Stop Soloify** and
reopen the app to apply them immediately.

## Upgrade from v0.0.2

Keep `.soloify/remote`, `.delay` and `.quality`. On a Q2 that used Soloify in
the old Spotify slot, open the new Soloify or back up those files from
`.spotify` **before the first launch of standalone Spotify**. Soloify imports
missing settings from a verified legacy relay slot and leaves `.spotify` for
[Spotify's own migration](https://github.com/DiamondBond/q2-librespot/releases/tag/q2-v1.11).

App Store **Update** replaces the package files and preserves pairing and
settings. **Remove** stops the selected app and deletes its entire folder.
Removing Soloify deletes `.soloify`, including its pairing, settings, migration
marker, logs and any legacy backup within that folder. Removing standalone
Spotify deletes `.librespot`, including its login and cache.

## Legacy rollback

Use [the tagged v0.0.2 release](https://github.com/jtliang24/q2-soloify/releases/tag/v0.0.2)
with Q2 Pod 2.0.1 and earlier and M1 Plus firmware before the cutover. Stop
Soloify, back up the card's `.soloify` folder and any legacy `.spotify` data,
then extract `soloify-card-0.0.2.zip` at the card root, replacing the installed
Soloify package files. Restore `remote`, `.delay` and `.quality` from your backup
if needed. Use the [v0.0.2 device guide](https://github.com/jtliang24/q2-soloify/blob/v0.0.2/docs/device.md)
for that firmware's Streaming row or Spotify-slot setup.
