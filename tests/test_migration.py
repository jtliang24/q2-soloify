"""The shared relay imports old Soloify settings without altering either installation."""

import asyncio
import os
import tempfile
from pathlib import Path

from relay_rig import relay_binary, until


async def start(folder, base):
    return await asyncio.create_subprocess_exec(
        str(relay_binary()),
        "-q",
        cwd=folder,
        env={**os.environ, "SOLOIFY_CARD": "1", "SOLOIFY_Q2POD": str(base)},
    )


async def stop(proc):
    if proc.returncode is None:
        proc.terminate()
    return await asyncio.wait_for(proc.wait(), 5)


async def test_interrupted_import_and_automatic_choice(tmp_path):
    legacy = tmp_path / ".spotify"
    legacy.mkdir()
    app = tmp_path / ".soloify"
    app.mkdir()
    (legacy / "librespot").write_bytes(b"\x7fELF" + b"x" * 4085 + b"SOLOIFY_PARENT\0")
    (legacy / "remote").write_text("127.0.0.1 7443 legacy\n")
    (legacy / ".delay").write_text("8000\n")
    (legacy / ".quality").write_text("160\n")
    (app / "remote").write_text("127.0.0.1 7443 current\n")
    (app / ".quality.new").mkdir()

    with tempfile.TemporaryDirectory(prefix="sf-") as folder:
        base = Path(folder) / "source"
        proc = await start(app, base)
        assert await asyncio.wait_for(proc.wait(), 5) == 1
        assert not (app / ".legacy-imported").exists()
        assert (app / ".delay").read_text() == "8000\n"
        assert (app / "remote").read_text() == "127.0.0.1 7443 current\n"

        (app / ".quality.new").rmdir()
        proc = await start(app, base)
        try:
            await until(lambda: (app / ".legacy-imported").exists())
            assert (app / ".quality").read_text() == "160\n"
        finally:
            await stop(proc)

        (app / ".delay").write_text("0\n")
        proc = await start(app, base)
        try:
            await until(lambda: Path(f"{base}.browse.sock").exists())
            assert (app / ".delay").read_text() == "0\n"
            assert (legacy / ".delay").read_text() == "8000\n"
            assert (legacy / "remote").read_text() == "127.0.0.1 7443 legacy\n"
        finally:
            await stop(proc)


async def test_ordinary_spotify_is_not_imported(tmp_path):
    legacy = tmp_path / ".spotify"
    legacy.mkdir()
    app = tmp_path / ".soloify"
    app.mkdir()
    (legacy / "librespot").write_bytes(b"\x7fELFregular Spotify")
    (legacy / "remote").write_text("127.0.0.1 7443 other\n")
    (legacy / ".delay").write_text("8000\n")
    with tempfile.TemporaryDirectory(prefix="sf-") as folder:
        base = Path(folder) / "source"
        proc = await start(app, base)
        try:
            await until(lambda: Path(f"{base}.browse.sock").exists())
            assert not (app / ".delay").exists()
            assert not (app / "remote").exists()
        finally:
            await stop(proc)
