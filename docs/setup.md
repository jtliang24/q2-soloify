# Guided setup operations

Install **Python 3.11 or later**, then download `soloify-setup.py` from the matching
[release](https://github.com/jtliang24/q2-soloify/releases) (or run from a checkout).
On Windows use `py -3 soloify-setup.py`. An installed bridge also provides
`soloify setup` and `soloify setup --check`.

Run `python3 soloify-setup.py --check` for a read-only readiness report (no downloads or
containers), or `soloify setup --json` for automation. Both launchers accept `--json` on
its own. Setup never installs Docker, Nix, Python, firmware, or other system
prerequisites. Install Docker using its official instructions for
[macOS](https://docs.docker.com/desktop/setup/install/mac-install/),
[Windows](https://docs.docker.com/desktop/setup/install/windows-install/), or
[Linux](https://docs.docker.com/engine/install/). Native setup requires
[Nix](https://nixos.org/download/) and PulseAudio compatibility (a running PulseAudio or
PipeWire PulseAudio server).

The launcher checks daemon access, the active Docker context, Linux-container support,
architecture, native audio, and LAN addresses before asking for secrets or provisioning
the wizard. Remote Docker engines are unsupported. For an existing installation,
readiness reflects the method saved under `--root`. If its prerequisites are missing, fix
them and rerun or choose a new root to create a separate installation.

## Credentials, Spotify pairing, and storage

Have Spotify Premium and your own
[Soloist API key](https://developer.spotify.com/documentation/soloist) ready. The wizard
accepts a key file (including quoted or dragged-in paths) or hidden entry, and offers
imports for an existing paired session, `oauth.json`, and a matching Soloist archive. Each
computer downloads Soloist directly from Spotify; the release never includes Soloist or
anyone's credentials.

- **Pairing Soloist on the same LAN:**
  - **Linux Docker:** pairs temporarily with host networking after a connectivity probe.
    Native Linux Docker Engine needs no Desktop toggle. Where Linux Docker Desktop
    requires the setting, setup guides **Settings → Resources → Network → Enable host
    networking → Apply and restart**, then rechecks. See
    [Docker's host networking instructions](https://docs.docker.com/engine/network/drivers/host/).
    The Linux probe confirms container-to-host TCP reachability; phone discovery and
    firewall reachability still need the pairing test.
  - **macOS and Windows:** pair a native Soloist, stop it, and transfer the session into
    persistent container storage (Docker Desktop host networking is not required). Windows
    ARM uses the x86 build's emulation support; Intel Macs need an imported session.
    Firewall guidance and retry/import fallbacks are included.
  - Never run two copies of one paired session concurrently.
- **Optional Spotify browsing authorization:** create a developer app and register exactly
  `http://127.0.0.1:8888/callback`. Authorization happens in the host browser; the wizard
  transfers its token into bridge storage. Without it, Connect playback works, but device
  browsing, search and queue are unavailable.
- **Verification results:** setup reports separately on bridge readiness, device pairing
  or file export, LAN playback, WAN verification, and automatic Soloist renewal. Successful
  checks at home leave external verification pending until you confirm playback over a
  phone hotspot with home Wi-Fi disconnected.

`--root PATH` selects an installation (default `~/.soloify-bridge`). `setup-state.json`
records non-secret progress, locations and an installation-specific Compose
project/volume name. `secrets/api.key` is private; Docker keeps sessions, OAuth and bridge
identity in its named data volume, while native Linux keeps them in `ROOT/data`. Private
writes are atomic and mode 0600; Windows setup applies a user-only ACL. Do not share this
directory or unredacted Soloist logs, and keep `--root` backed up: it preserves the bridge
identity, paired session, OAuth credentials and API key. Soloist's own API-key argument is
visible to local process inspection.

Resume incomplete setup with the same root. Existing credentials and sessions are
kept by default, replacements require confirmation, and resources are rechecked.
Completed setups offer endpoint/export updates without credentials or pairing.
A lock prevents two wizards using one root. Do not delete the named volume or the
`data/bridge` identity directory: doing so invalidates the card's pin and token.
To migrate an existing manually managed installation, stop it first, import its
paired `soloist-state` and OAuth file, and keep using its original bridge identity if
you reuse its data directory. The wizard's default root creates a separate installation.

## Pairing the device

After the bridge starts, setup offers to pair the device by a code so no file needs to be
copied by hand. To pair outside the wizard, for instance another device later:

1. On the bridge computer, run `soloify pair-device` (from a checkout,
   `python -m soloify.cli pair-device`), or for Docker:

   ```sh
   docker compose -f ~/.soloify-bridge/compose.json exec -T -u soloify soloify soloify pair-device
   ```

   (Replace `~/.soloify-bridge` with your `--root` if customized.)
2. On a Q2 (upstream Q2 Pod 1.9.1+), open **Library → Apps → Soloify → Pair with server**.
   The device finds the bridge by a UDP broadcast on port 7444 and shows a six-digit code,
   such as `123 456`.
3. Type the code on the computer. A match proves the device reached this bridge, and the
   bridge sends its `remote` lines through that connection.

The wizard and `soloify pair-device` on the host answer the broadcast. A bridge in a
container can't hear it, so with the Docker command above the Q2 doesn't find it: enter
the computer's LAN address in the Q2's **Server address** row, or rerun setup, which
answers for it. The same applies on guest Wi-Fi or with client isolation. Windows may
show a Windows Firewall prompt for Python the first time: allow it on private networks, or
the device won't find the computer. **Pairing is LAN-only**: the bridge accepts it only from
private (LAN) addresses, only while `pair-device` waits, and five times a minute at most.

The paired device gets the LAN address and, when setup's away step is done, the WAN
address too, with one token and certificate pin. Without a WAN address `pair-device` ends
with "Paired for home only"; run [away listening](#away-listening), then pair again to
listen away. With a raw IP address as the WAN address it warns that the address changes
when your ISP changes it, so prefer a DDNS name. After pairing at home, the Q2's Soloify
app shows *Away: not yet verified* until the first connection through the WAN address
works, then *verified* with a date. It reads *not reached* after three WAN failures in a
row, and then the address in setup needs fixing before pairing again.

**On the M1 Plus** (and when using the [manual Spotify slot](device.md#in-place-of-spotifys-librespot))
there is no Soloify app, but a relay with no `remote` pairs by itself: its Soloify (or
Spotify) page shows the code as its error message, `"Pair: enter 123 456 on your Soloify
server"`. Run `soloify pair-device`, type the code, and press Retry. It has no address row,
so the computer must answer the broadcast (the wizard or a native `pair-device`); otherwise
export files and copy `remote` to the card. To pair again, delete `remote`.

Pairing reuses the bridge's token, so every device paired earlier keeps working;
`soloify remote --rotate` replaces it, which revokes them all. Declining or failing
pairing falls back to exporting a complete `.soloify` folder (MIPS relay, `run`,
`aplay.sh`, `q2app`, and private `remote`) to copy to the root of the card. Existing
installations can export only `remote`. The protocol is in
[docs/wire.md](wire.md#pairing-pair-version-1).

## Away listening

The route is:

```text
away device → public IPv4/DNS hostname:external TCP port
            → router forwarding → bridge LAN IPv4:internal TCP port
```

Choose “at home and away” in setup. Reserve the bridge's LAN address in the router's
DHCP settings. Supply a public IPv4 or DNS/DDNS hostname without `https://`, paths or
a port suffix. The default external TCP port is 7443, independently of the internal
bridge port. Setup prints the exact forwarding rule using your values.

Permit the internal TCP port in the host firewall. Docker publishes that internal port
on the host. Keep the OAuth callback (127.0.0.1:8888) and Spotify discovery local.
The card tries LAN first, WAN second; both endpoints retain the same authentication
token and SHA-256 certificate pin. You can also generate endpoints manually:

```sh
soloify --data data remote --lan 192.168.1.20 --port 7443 --wan music.example.com --wan-port 8443
```

Treat its output as a secret. `--wan-port` defaults to `--port`, preserving old behavior.
Use DDNS if your public address changes, and update its IPv4 record. DNS and TCP/TLS
checks verify the pinned certificate but do not establish external reachability from
inside the home. NAT loopback may make an otherwise correct endpoint fail locally.

Compare the router's WAN IPv4 with the public IPv4 reported by your ISP/router or an
external address service. A private WAN address or 100.64.0.0/10 can indicate another
router or carrier-grade NAT. For double NAT, forward the external TCP port through each
router to the next router, then to the bridge. With carrier-grade NAT, ask the ISP for
an inbound-capable public IPv4 address. Router changes are manual; this version does
not provision VPNs. A working LAN configuration remains usable if WAN is unresolved.

To verify, disconnect the device from home Wi-Fi, connect to a phone hotspot using
mobile data, and play. Until you confirm this succeeds, setup says
“WAN configured; external verification pending.” Rerun to change endpoints and pair or export
again without re-pairing Spotify.

## Startup and troubleshooting

The bridge computer must stay powered, awake, and connected. Docker needs to start
at login/boot; native Linux uses a systemd user service. Docker uses a release-pinned
image, installation-specific Compose file and persistent volume. The normal service publishes only the bridge port. A separate temporary
pairing configuration uses host networking on Linux; cancellation stops it and keeps
the volume. The default restart policy is `unless-stopped`; enable Docker startup in
Desktop's settings or your Linux configuration. Stopping with Compose prevents restart
until the service is started again. Use the generated `compose.json` for logs and
service operations. Do not use `down -v` unless you intend to erase the installation.

Native setup enters a pinned Nix environment, which supplies Python dependencies,
FFmpeg, PulseAudio tools and Soloist's Nix loader. Automatic startup creates a systemd
user service named `soloify-INSTALLATION.service`. It starts at login; enable user
lingering for startup without login/after logout, and ensure the user audio server
also remains available. A native installation needs a usable user systemd session.
If automatic startup is declined, setup prints a manual command and offers to start
it now. Keep the source checkout in place when running a development installation.

If pairing fails, use the same LAN, disable guest/client isolation and allow the
reported ZeroConf TCP port while pairing. NixOS users can use
`sudo nixos-firewall-tool open tcp PORT`, then reset the temporary rule. Retry or import
a session from a stopped Soloist. macOS requires Apple Silicon for native pairing;
Windows ARM runs Spotify's x86 Windows build under emulation.

A TLS pin mismatch means the endpoint reaches a different bridge identity. Fix
forwarding or regenerate `remote` from the intended identity. Connection failures
usually mean an incorrect LAN address, firewall, sleeping bridge, or wrong port.
Playback and successful Spotify login are separate from bridge TLS readiness.

Soloist builds expire 90 days after their build date. The bridge checks at startup and
every 24 hours, renewing once the installed build reaches 60 days old by staging and
validating a newer unexpired build and activating it when playback is idle. Inspect
build date, estimated expiry, and renewal eligibility with:

```sh
soloify --data ~/.soloify-bridge/data diagnostics     # native
# Docker: use the installation-specific compose file, never a different data directory
docker compose -f ~/.soloify-bridge/compose.json exec -T -u soloify soloify soloify diagnostics
```

Automatic renewal belongs to the bridge supervisor; no cron job or image rebuild is
needed. Downloading an identical, older, malformed or expired build is rejected before
replacement. While a usable build remains, failure logs its remaining lifetime and
retries daily. At expiry exit code 10, the supervisor tries immediately and clearly fails
if no usable replacement exists.
