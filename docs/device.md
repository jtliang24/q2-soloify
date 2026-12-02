# Device setup

Which Q2 Pod firmware runs your player determines how Soloify goes onto its card:

| Device / firmware | Method |
| --- | --- |
| **Q2 on upstream Q2 Pod 1.9.1 or later** | [Install from the App Store](#install-from-the-app-store). Its Soloify app pairs, swaps the relay into Spotify's slot, and restores Spotify again. |
| **M1 Plus (`step5-soloify` firmware, protocol v2)** | [M1 Plus](#m1-plus). Firmware provides its own **Streaming → Soloify** row and settings. |
| **Any other Q2 Pod release** | [In place of Spotify's librespot](#in-place-of-spotifys-librespot). Copy the relay into `.spotify/` by hand. |

Firmware installation is separate; the [guided setup](setup.md) wizard does not flash firmware. See [card/README.md](../card/README.md) for details on every file in `.soloify/`.

## Install from the App Store

For a Q2 on **upstream Q2 Pod 1.9.1 or later**, where the App Store reads custom sources.
It needs a release newer than `v0.0.1` published as the repository's Latest release
([docs/releasing.md](releasing.md#latest-and-prerelease)), because the App Store
installs only that. Set up the bridge first ([guided setup](../README.md#guided-setup)).

1. Add one line to `/mnt/mmc/.q2/custom-sources.list` (the card's `.q2` folder; make the
   file if it isn't there):

   ```text
   jtliang24/q2-soloify Soloify
   ```

   Then open the App Store on the Q2 and **Install** Soloify.
2. Open **Library → Apps → Soloify**. Choose **Pair with server**, run
   [`soloify pair-device`](setup.md#pairing-the-device) on the bridge's computer (or let the
   wizard do it) and type the code the Q2 shows.
3. Choose **Use Soloify for Spotify**, then pick **soloify** in the phone's Spotify device
   picker. **Streaming → Spotify** now plays through the bridge, with Now Playing,
   browsing, queue and controls.

### Managing the Soloify app

The app's Status shows what the Spotify slot holds, whether the Q2 is paired, whether the
bridge answers and the Away line. **Delay** (Automatic, 1, 2, 4 or 6 s) and **Quality**
(96, 128 or 160 kbit/s) are its rows too: Streaming has none for Spotify. The swap is the
[manual copy below](#in-place-of-spotifys-librespot), done for you: it backs up Spotify's
`librespot`, `run` and `aplay.sh` to `.soloify/backup/`, leaves `.spotify/cache` alone and
puts the relay in `.spotify`.

- **Restore Spotify** (shown while the relay is in the slot) puts the backup back and
  deletes `remote`, `.delay` and `.quality` from `.spotify`. Without a backup it removes
  only Soloify's files; install Spotify from the App Store then.
- **Repair** appears after an App Store **Update of Spotify**, which writes the real
  librespot over the relay. It runs the swap again and keeps that librespot as the new backup.
- **Update Spotify's copy** appears after a Soloify update, when the slot's relay is older
  than `.soloify/q2-soloify`.
- A Soloify **Update** replaces only the release's files: `remote`, `.delay`, `.quality` and
  `backup/` stay. A Soloify **Remove** deletes the whole `.soloify`, `backup/` included,
  but not `.spotify`, where the relay keeps working. **Restore Spotify before you Remove
  Soloify**, or install Spotify from the App Store afterwards.
- Spotify's own **Remove** deletes the files Spotify's release installed, the relay among
  them (it sits at `librespot`); `.spotify/cache`, `remote`, `.delay` and `.quality` stay.
  **Erase Spotify Data** is safe: it deletes only the cache and the logs.

## M1 Plus

Only the Q2 on upstream Q2 Pod uses the Library → Apps manager. On an **M1 Plus** running
Soloify-enabled firmware (`step5-soloify`, protocol v2), **Streaming → Soloify** is its own
row, and Delay and Quality stay in **Streaming Configuration**.

1. Run [guided setup](../README.md#guided-setup) and either [pair by code](setup.md#pairing-the-device)
   from **Streaming → Soloify** or copy the exported `.soloify/` folder to the root of the card.
2. Pick **soloify** in the phone's Spotify device picker.

The M1 Plus runs the same card files: `run` tells the devices apart (using the M1 Plus's
`/sys/class/graphics/fb0/virtual_size` and its Goodix touchscreen; a device matching neither
is taken for a Q2) and deletes `.soloify/q2app` on the M1 Plus so no second Soloify row
appears next to the firmware's own.

## In place of Spotify's librespot

The manual way, for a Q2 Pod without the App Store's [Soloify app](#install-from-the-app-store)
(or to do by hand what its swap does). Q2 Pod's releases have no Soloify row, but the relay can
take librespot's place in the card's `.spotify` folder: **Streaming → Spotify** then plays
through the bridge, with Now Playing, browsing, queue and controls. The firmware starts
`.spotify/run` and talks to `/tmp/q2-librespot.*`, the relay's own defaults, and the bridge
tells the page what it can't do, so the download rows are hidden. Spotify's librespot is gone
until you put it back.

1. Set up the bridge with [guided setup](../README.md#guided-setup) (or [manual setup](manual-setup.md)).
   Its exported `.soloify` folder holds every file below; use the files from one
   release together, as the relay and the bridge must speak the same protocol.
2. With the card in a computer, copy `.spotify`'s `librespot`, `run` and `aplay.sh`
   somewhere safe, such as a `.spotify-backup` folder at the card's root. Leave
   `.spotify/cache` where it is.
3. Copy the exported files into `.spotify`:

   | From `.soloify` | To `.spotify` |
   | --- | --- |
   | `q2-soloify` | `librespot` (the relay, renamed) |
   | `run` | `run` |
   | `aplay.sh` | `aplay.sh` |
   | `remote` | `remote` (or leave it out and [pair by code](setup.md#pairing-the-device)) |

   The relay must be named `librespot`, with no `q2-soloify` in `.spotify`: `run`
   starts `q2-soloify` first when there is one, and the firmware stops the service
   with `killall librespot`, which would miss it. Make the first three executable
   (`chmod 755`) and `remote` private (`chmod 600`). A `.soloify` folder left on the
   card does nothing: without a `q2app` file the firmware doesn't list it.
4. Optionally, set the delay and quality, which the firmware has no rows for here:
   `.spotify/.delay` holds the buffer target in milliseconds and `.spotify/.quality`
   96, 128 or 160 (kbit/s), one integer each. Without them the relay buffers 1 s on
   the LAN and 4 s beyond it, at the bridge's bitrate (160 by default).
5. Put the card back, open **Streaming → Spotify**, and choose **soloify** in the
   phone's Spotify device picker.

While it's installed:

- **Don't press Update or Remove on Spotify in the App Store.** Update writes the real
  librespot over the relay; Remove deletes the files Spotify installed, the relay among them,
  leaving the cache and `remote`.
  Erase Spotify Data is safe: it deletes only the cache and the logs.
- The row, the page and its messages still say Spotify. The Spotify Cache setting
  doesn't apply, and Sign Out answers that it's done on the server. With no
  `.spotify/remote` the page shows the pairing code as its error message; the relay writes
  `.spotify/remote`, and `.soloify/remote` too.
- To update, copy a newer release's relay over `.spotify/librespot` and its `run`
  and `aplay.sh` beside it. When the bridge's addresses change, export only `remote`
  and copy it to `.spotify/remote`.
- To go back to librespot, copy the backed-up files into `.spotify` and delete
  `remote`, `.delay` and `.quality`.

This is how the M1 ran in [step 3](step3.md) and [step 4](step4-runbook.md),
on older firmware. On a Q2, so far only the relay's build has been checked, under
qemu against the Q2's stock V1.32 libraries and ffmpeg. Search, Bluetooth output and
scrub haven't been tried with the current firmware.
