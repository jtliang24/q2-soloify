# q2-soloify

Soloify plays Spotify on Q2 Pod devices (Shanling Q2, M1 Plus) through Spotify's own
[Soloist](https://developer.spotify.com/documentation/soloist), for accounts librespot can't
play. Because Soloist can't run on the player itself, the **bridge** (this repo's Python
server) runs Soloist on a home computer, encodes its audio as Opus, and serves it over TLS.
The **relay** on the device's card connects to the bridge, decodes the audio, and keeps
the Spotify page's controls, browsing, and Now Playing working.

```
home computer                                     M1 Plus
phone's Spotify app ──cloud──► Soloist ─► bridge ══ TLS, port 7443 ══► relay (.soloify/q2-soloify) ─► headphones / USB
                                           ▲                                   │
                                           └── browsing, queue, controls ◄─────┘
```

## Guided setup

You need **Python 3.11+**, **Docker** (recommended;
[macOS](https://docs.docker.com/desktop/setup/install/mac-install/),
[Windows](https://docs.docker.com/desktop/setup/install/windows-install/),
[Linux](https://docs.docker.com/engine/install/)) or **Linux with [Nix](https://nixos.org/download/)**
and PulseAudio/PipeWire, a **Spotify Premium** account, and your own
[Soloist API key](https://developer.spotify.com/documentation/soloist).

Download `soloify-setup.py` from the matching
[release](https://github.com/jtliang24/q2-soloify/releases) (or run from this checkout):

```sh
python3 soloify-setup.py --check   # read-only readiness check; no downloads or containers
python3 soloify-setup.py
```

On Windows use `py -3 soloify-setup.py`. An installed bridge also provides `soloify setup`.
Setup never installs Docker, Nix, Python, or firmware.

The wizard walks you through:

1. **Pairing `soloify`** in Spotify's device picker on your home LAN.
2. **Optional browsing login** (Spotify Web API PKCE with redirect URI
   `http://127.0.0.1:8888/callback`) for playlists, search, and queue.
3. **Home or away listening** (LAN only, or LAN + port-forwarded WAN).
4. **Starting the bridge**, with automatic startup on by default.
5. **Pairing your device by code**, or exporting `.soloify/` to copy onto the card.

Keep the bridge computer powered, awake, and online, and back up `~/.soloify-bridge`
(`--root`), which holds your bridge identity, paired session, OAuth tokens, and API key.
Soloist builds expire after 90 days and the bridge renews them automatically after 60 days.

For OS-specific pairing notes, away listening, pairing by code, Soloist diagnostics, and
troubleshooting, see [docs/setup.md](docs/setup.md).

## Device setup

How Soloify is installed on your card depends on your firmware (setup does not flash
firmware):

| Device / firmware | How to install |
| --- | --- |
- **Q2 on upstream Q2 Pod 1.9.1 or later:** [install from the App Store](docs/device.md#install-from-the-app-store).
- **M1 Plus with the `step5-soloify` firmware:** [its own Soloify row](docs/device.md#m1-plus).
- **Any other Q2 Pod release:** [in place of Spotify's librespot](docs/device.md#in-place-of-spotifys-librespot).

See [docs/device.md](docs/device.md) for full instructions and [card/README.md](card/README.md)
for the card file details.

## Status

The bridge and relay carry audio, state, album covers, controls, browsing, search, queue,
and settings (protocol version 2; deploy bridge and relay together). Pause stops output
immediately and rewinds Soloist to the last heard position; resume refills a fresh buffer.

- [Step 4](docs/step4.md) and [reliability follow-up](docs/step4-followup.md): laptop
  validation, live Spotify checks, and the [M1 runbook](docs/step4-runbook.md).
- [Step 5](docs/step5.md): firmware Soloify row, Delay/Quality settings, and M1 pass
  (UI scrub still fails on the M1, as in [step 3](docs/step3.md)).
- [Pause and rewind](docs/pause-rewind.md) and [follow-up](docs/pause-rewind-followup.md):
  implementation and M1 verification (physical verification is partial).

Spotify's terms forbid redistributing Soloist, so this repository never includes it; each
computer fetches its own build using its own API key.

## Documentation

- [Setup & operations](docs/setup.md) — prerequisites, OS pairing notes, device pairing by code, away listening, diagnostics, and troubleshooting
- [Device setup](docs/device.md) — App Store install, M1 Plus setup, and manual `.spotify/` replacement
- [Manual setup](docs/manual-setup.md) — running natively, with Nix, or manually with Docker/Podman from a checkout
- [Development notes](docs/development.md) — building, testing, linting, and running from a checkout
- [Wire protocol](docs/wire.md) and [Design plan](PLAN.md) — architecture and protocol v2 specification
- [Releasing](docs/releasing.md) — building and publishing matching release artifacts

## Layout

| Path | What |
| --- | --- |
| `bridge/soloify/` | Python bridge: TLS listener, Soloist supervision, WebSocket, state, covers, audio |
| `relay/` | C relay for the card and its build script |
| `card/` | Card launcher (`run`), `aplay.sh`, `remote.sample`, and measurement helper (`log.sh`) |
| `tests/` | Bridge and relay test suites |
| `tools/` | `soloist-fetch`, `soloist-run`, `soloify-sink`, `soloify-stall`, `release.py` |
| `container/` | `Containerfile`, `entrypoint`, `pulse.pa` |
| `compose*.yaml` | Docker/Podman Compose files (default, Linux host networking, dev) |
| `flake.nix` | Optional Nix dev shell and `soloist` launcher |
| `docs/` | Setup, device, protocol, development, release, and verification docs |

## Alternative

Snapify by js-surya is an alternative Spotify card app for the Shanling Q2 running
Q2 Pod 2.0.2 or later. It supports private remote listening over Tailscale. Its
lossless audio path uses Encore and Snapcast to preserve Soloist's 16- and 24-bit
samples at 44.1 kHz in a 32-bit PCM stream.

[Snapify on GitHub](https://github.com/js-surya/q2-snapify) ·
