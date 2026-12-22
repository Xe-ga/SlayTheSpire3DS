import argparse
import hashlib
import io
import shutil
import subprocess
import zipfile
import os
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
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


BUILDER = "StS3D-Builder-1.0.3.exe"
BUILDER_HASH = "f1c5c2c913e1294956853532ff82f2ddf042477b018d46745db7dad186b26acc"
PYTHON = [sys.executable, "-I", "-X", "utf8", "-B", "-u"]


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


def main():
    parser = argparse.ArgumentParser(description="Build a private 3DS package from a local Linux Steam installation.")
    parser.add_argument("--game", type=Path, help="Steam game folder or desktop-1.0.jar")
    parser.add_argument("--check-game", action="store_true", help="only verify the Linux Steam files")
    args = parser.parse_args()
    game = find_game(args.game)
    java = verify_game(game)
    print("Verified Linux Steam JAR and Java.", flush=True)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError) as error:
        sys.exit(str(error))
