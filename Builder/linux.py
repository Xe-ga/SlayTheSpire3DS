import argparse
import hashlib
import io
import itertools
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BUILDER = "StS3D-Builder-1.0.3.exe"
BUILDER_HASH = "f1c5c2c913e1294956853532ff82f2ddf042477b018d46745db7dad186b26acc"
PYTHON = [sys.executable, "-I", "-X", "utf8", "-B", "-u"]
JAR = "desktop-1.0.jar"
JAR_HASH = "cfad868ac8d65a88e71a0bf096fb09f78811e553effe0787c5309a655e081673"
JAVA_HASH = "412975d7813ac511b2f31465c68a87a40ffb759225128fd1179aef819c98bf8a"


def digest(path):
    result = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            result.update(chunk)
    return result.hexdigest()


def libraries(home):
    for folder in (".steam/root", ".steam/steam", ".local/share/Steam",
                   ".steam/debian-installation", ".var/app/com.valvesoftware.Steam/data/Steam"):
        root = home / folder
        yield root
        manifest = root / "steamapps/libraryfolders.vdf"
        if manifest.is_file():
            for line in manifest.read_text(encoding="utf8").splitlines():
                match = re.match(r'\s*"path"\s+"([^"]+)"', line, re.I)
                if match:
                    yield Path(match[1].replace("\\\\", "\\"))


def find_game(path=None):
    if path is not None:
        path = path.expanduser().resolve()
        return path.parent if path.name == JAR else path
    for library in libraries(Path.home()):
        candidate = library / "steamapps/common/SlayTheSpire"
        if (candidate / JAR).is_file() and (candidate / "jre/bin/java").is_file():
            return candidate.resolve()
    raise ValueError("Linux Steam installation not found. Specify --game PATH.")


def verify_game(game):
    java = game / "jre/bin/java"
    for path, expected in ((game / JAR, JAR_HASH), (java, JAVA_HASH)):
        if digest(path) != expected:
            raise ValueError(f"Unsupported {path.name}. Verify the Linux game files in Steam.")
    if not os.access(java, os.X_OK):
        raise ValueError("Bundled Java is not executable.")
    return java


def unpack(builder, stage):
    data = builder.read_bytes()
    if hashlib.sha256(data).hexdigest() != BUILDER_HASH:
        raise ValueError("Builder SHA-256 mismatch. Use StS3D-Builder-1.0.3.exe from the 1.0.3 release.")
    end = data.rfind(b"PK\x05\x06")
    if end < 0:
        raise ValueError("Missing converter ZIP")
    with zipfile.ZipFile(io.BytesIO(data[:end + 22])) as archive:
        for name in archive.namelist():
            if name.startswith("app/") and ".." not in Path(name).parts:
                archive.extract(name, stage)
    app = stage / "app"
    for name in ("files.json", "port.elf", "build/rigs/RigSampler.class"):
        if not (app / name).is_file():
            raise ValueError(f"Missing converter resource {name}")
    shutil.copyfile(ROOT / "Builder/pipeline.py", app / "pipeline.py")
    shutil.copyfile(ROOT / "StS3D.rsf", app / "StS3D.rsf")
    shutil.copyfile(ROOT / "event_languages.py", app / "event_languages.py")
    return app


def verify_story_pages(app):
    table = Path("source/story_pages.h")
    if (app / table).read_text() != (ROOT / table).read_text():
        raise ValueError("Rendered event pages do not match the 1.0.3 game layout")


def convert(stage, game, java, builder, makerom):
    app = unpack(builder, stage)
    tools = stage / "tools"
    tools.mkdir()
    for name, command in (("makerom", makerom), ("bannertool", "bannertool"), ("ffmpeg", "ffmpeg")):
        path = shutil.which(command)
        if not path:
            raise ValueError(f"Cannot find {name}. Add its directory to PATH.")
        (tools / name).symlink_to(Path(path).resolve())
    shutil.copyfile(game / JAR, stage / JAR)
    if digest(stage / JAR) != JAR_HASH:
        raise ValueError("Steam archive changed during copy")
    env = dict(os.environ, STS3D_TOOLS=str(tools), STS_STEAM_JAVA=str(java),
               TMPDIR=str(stage), PATH=str(tools) + os.pathsep + os.environ["PATH"])

    subprocess.run([*PYTHON, "pipeline.py", "convert"], cwd=app, env=env, check=True)
    verify_story_pages(app)
    return app / "build/result.cia"


def publish(result, output):
    expected = result.with_suffix(".sha256").read_text(encoding="ascii").strip()
    if digest(result) != expected:
        raise ValueError("CIA verification failed")
    with tempfile.NamedTemporaryFile(dir=output, prefix=".sts3d-") as temp:
        with result.open("rb") as source:
            shutil.copyfileobj(source, temp)
        temp.flush()
        os.fsync(temp.fileno())
        if digest(Path(temp.name)) != expected:
            raise ValueError("CIA copy verification failed")
        for number in itertools.count():
            suffix = f" ({number})" if number else ""
            target = output / f"StS3D-1.0.3{suffix}.cia"
            try:
                os.link(temp.name, target)
            except FileExistsError:
                continue
            return target


def destination(output, game):
    output = output.expanduser().resolve()
    if output.is_relative_to(game):
        raise ValueError("Choose an output directory outside the game folder")
    output.mkdir(parents=True, exist_ok=True)
    return output


def build(args):
    game = find_game(args.game)
    java = verify_game(game)
    print("Verified Linux Steam JAR and Java.", flush=True)
    if args.check_game:
        return
    builder = args.builder or ROOT / BUILDER
    if not args.builder and not builder.exists():
        builder = Path.home() / "Downloads" / BUILDER
    output = destination(args.output, game)
    if Path(tempfile.gettempdir()).resolve().is_relative_to(game):
        raise ValueError("Choose a TMPDIR outside the game folder")
    with tempfile.TemporaryDirectory(prefix="sts3d-") as directory:
        stage = Path(directory).resolve()
        if shutil.disk_usage(stage).free < 2200 * 1024**2 or shutil.disk_usage(output).free < 110 * 1024**2:
            raise ValueError("Need 2200 MiB temporary space and 110 MiB for output")
        check = subprocess.run([*PYTHON, "-c", "import numpy; from PIL.Image import Resampling, Transpose"],
                               stderr=subprocess.DEVNULL)
        if check.returncode:
            raise ValueError("Install NumPy and Pillow >= 9.1 in a Python virtual environment")
        result = convert(stage, game, java, builder, args.makerom)
        return publish(result, output)


def main():
    parser = argparse.ArgumentParser(description="Build a private 3DS package from a local Linux Steam installation.")
    parser.add_argument("--game", type=Path, help="Steam game folder or desktop-1.0.jar")
    parser.add_argument("--check-game", action="store_true", help="verify the Steam files and exit")
    parser.add_argument("--builder", type=Path, help="path to StS3D-Builder-1.0.3.exe")
    parser.add_argument("--makerom", default="makerom", help="native makerom executable")
    parser.add_argument("--output", type=Path, default=Path.cwd(), help="directory for the CIA (default: current directory)")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--no-serve", action="store_true", help="save without starting Remote Install")
    mode.add_argument("--serve-only", type=Path, help="serve an existing CIA without rebuilding")
    parser.add_argument("--bind", help="PC address on the same LAN as the 3DS (IPv4)")
    parser.add_argument("--port", type=int, default=0, help="HTTP port (default: automatic)")
    args = parser.parse_args()
    if not 0 <= args.port <= 65535:
        parser.error("Port must be between 0 and 65535")
    if args.serve_only and args.check_game:
        parser.error("--serve-only cannot be used with --check-game")
    result = args.serve_only or build(args)
    if result and not args.serve_only:
        print(f"Verified and saved {result}", flush=True)
    if result and not args.no_serve:
        sys.path.insert(0, str(ROOT / "Builder"))
        from serve_cia import serve
        serve(result, args.bind, args.port)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError, zipfile.BadZipFile) as error:
        sys.exit(str(error))
    except KeyboardInterrupt:
        sys.exit(130)
