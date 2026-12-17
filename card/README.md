# Soloify card files

Install the matching ZIP at the card's root on a Q2 with Q2 Pod 2.0.2 or
later, or an M1 Plus with Q2 Pod 2.0.3-m1.1 or later. Use
[guided setup](../README.md#guided-setup) to pair by code or export a
private `remote` file. See the [device guide](../docs/device.md) for
installation, migration and rollback.

| File | Purpose |
| --- | --- |
| `q2-soloify` | The same MIPS relay on both devices. |
| `q2app` | Declares a Streaming row and a seekable Now Playing source. |
| `run` | Checks for the source and nowplaying capabilities, then supervises the relay at `/tmp/q2-soloify`. It logs to `spot.log` and retries crashes with a 5 to 60 second backoff. |
| `aplay.sh` | Starts `q2video -s` with the output and volume selected by the firmware. |
| `remote` | Private endpoints and pairing credentials. See `remote.sample` for its format. |
| `.delay`, `.quality` | The relay's settings, applied on the next connection. A zero selects Automatic or Bridge default. |
| `.legacy-imported` | Marks completed settings import from a legacy Soloify relay in `.spotify`. |
| `away` | Records endpoints successfully used away from home. |
| `log.sh` | Optional development measurements of battery, Wi-Fi, CPU and memory. |

The ZIP contains the relay, launcher, sink, manifest and release version.
An App Store update retains private files. Remove deletes the whole
`.soloify` folder, including its settings and pairing. Choose **Stop Soloify**
in the app to end the supervisor and relay.
