import io
from pathlib import Path
import shutil
import subprocess
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch
import zipfile

import linux
import serve_cia


@patch("builtins.print", new=lambda *args, **kwargs: None)
class LinuxTests(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.game = self.root / "other library/steamapps/common/SlayTheSpire"
        self.java = self.game / "jre/bin/java"
        self.java.parent.mkdir(parents=True)
        self.java.write_bytes(b"runtime")
        self.java.chmod(0o700)
        self.jar = self.game / linux.JAR
        self.jar.write_bytes(b"archive")
        self.result = self.root / "result.cia"
        self.result.write_bytes(b"private package")
        self.result.with_suffix(".sha256").write_text(linux.digest(self.result))

    def test_flatpak_with_external_library(self):
        apps = self.root / ".var/app/com.valvesoftware.Steam/data/Steam/steamapps"
        apps.mkdir(parents=True)
        (apps / "libraryfolders.vdf").write_text(f'"path"  "{self.root}/other library"')
        with patch.object(Path, "home", return_value=self.root):
            self.assertEqual(linux.find_game(), self.game)
        self.assertEqual(linux.find_game(self.jar), self.game)

    def test_reject_changed_steam_files(self):
        with patch.object(linux, "JAR_HASH", linux.digest(self.jar)), \
             patch.object(linux, "JAVA_HASH", linux.digest(self.java)):
            self.assertEqual(linux.verify_game(self.game), self.java)
            self.java.write_bytes(b"other")
            with self.assertRaisesRegex(ValueError, "java"):
                linux.verify_game(self.game)
            self.jar.write_bytes(b"other")
            with self.assertRaisesRegex(ValueError, "desktop"):
                linux.verify_game(self.game)

    def test_converter(self):
        builder = self.root / "builder.exe"
        with zipfile.ZipFile(builder, "w") as archive:
            archive.writestr("app/StS3D.rsf", "  RemasterVersion: 3")
            for name in ("app/files.json", "app/port.elf", "app/build/rigs/RigSampler.class",
                         "app/../outside", "tools/runtime/python.exe"):
                archive.writestr(name, b"fixture")
        builder.write_bytes(b"MZ" + builder.read_bytes() + bytes(100000))
        with self.assertRaisesRegex(ValueError, "SHA-256"):
            linux.unpack(builder, self.root)
        with patch.object(linux, "BUILDER_HASH", linux.digest(builder)):
            app = linux.unpack(builder, self.root)
        self.assertTrue((app / "pipeline.py").exists())
        self.assertEqual((app / "StS3D.rsf").read_text(), "  RemasterVersion: 3")
        self.assertFalse((self.root / "tools").exists())
        self.assertFalse((self.root / "outside").exists())

    def test_changed_page_layout(self):
        table = self.root / "source/story_pages.h"
        table.parent.mkdir()
        table.write_bytes((linux.ROOT / "source/story_pages.h").read_bytes())
        linux.verify_story_pages(self.root)
        table.write_text("mismatched layout")
        with self.assertRaisesRegex(ValueError, "event pages"):
            linux.verify_story_pages(self.root)

    def test_failed_job_cleans_staging(self):
        args = SimpleNamespace(game=self.game, builder=self.root / "converter", makerom="makerom",
                               output=self.root, check_game=False)
        with patch.object(linux, "verify_game", return_value=self.java), \
             patch.object(shutil, "disk_usage", return_value=SimpleNamespace(free=4 * 1024**3)), \
             patch.object(subprocess, "run", return_value=SimpleNamespace(returncode=0)), \
             patch.object(linux, "convert", side_effect=KeyboardInterrupt) as convert:
            with self.assertRaises(KeyboardInterrupt):
                linux.build(args)
            self.assertFalse(convert.call_args.args[0].exists())
        self.assertFalse(list(self.root.glob("StS3D*.cia")))

    def test_output_symlink(self):
        alias = self.root / "alias"
        alias.symlink_to(self.game)
        with self.assertRaises(ValueError):
            linux.destination(alias / "out", self.game)
        self.assertFalse((self.game / "out").exists())

    def test_publish_and_detect_corruption(self):
        first = linux.publish(self.result, self.root)
        second = linux.publish(self.result, self.root)
        self.assertNotEqual(first, second)
        self.assertEqual(first.read_bytes(), second.read_bytes())
        self.result.write_bytes(b"corrupted")
        with self.assertRaises(ValueError):
            linux.publish(self.result, self.root)
        self.assertFalse(list(self.root.glob(".sts3d-*")))

    def request(self, request):
        self.server = SimpleNamespace(route="/secret.cia", package=self.result, sent=False)
        response = bytearray()
        connection = SimpleNamespace(makefile=lambda *args: io.BytesIO(request),
                                     sendall=response.extend)
        serve_cia.Download(connection, ("127.0.0.1", 10000), self.server)
        return bytes(response).split(b"\r\n\r\n", 1)

    def test_http(self):
        for route in (b"/", b"/../result.cia", b"/secret.cia?query"):
            headers, body = self.request(b"GET " + route + b" HTTP/1.0\r\n\r\n")
            self.assertIn(b"404", headers)
            self.assertNotIn(self.result.read_bytes(), body)
            self.assertFalse(self.server.sent)
        headers, body = self.request(b"HEAD /secret.cia HTTP/1.0\r\n\r\n")
        self.assertIn(b"Content-Length: 15", headers)
        self.assertEqual(body, b"")
        self.assertFalse(self.server.sent)
        headers, body = self.request(b"GET /secret.cia HTTP/1.0\r\n\r\n")
        self.assertIn(b"200 OK", headers)
        self.assertEqual(body, self.result.read_bytes())
        self.assertTrue(self.server.sent)

    def test_qr_and_shutdown(self):
        with patch.object(serve_cia, "InstallServer") as factory, \
             patch.object(subprocess, "run") as run:
            server = factory.return_value.__enter__.return_value
            server.server_port = 1234
            server.sent = False
            server.handle_request.side_effect = lambda: setattr(server, "sent", True)
            serve_cia.serve(self.result, "192.168.1.2")
            url = run.call_args.args[0][-1]
            self.assertEqual(url, "http://192.168.1.2:1234" + server.route)
            server.handle_request.assert_called_once()
            factory.return_value.__exit__.assert_called_once()

    def test_expired_link(self):
        with patch.object(serve_cia, "InstallServer") as factory, \
             patch.object(subprocess, "run"), \
             patch.object(serve_cia.time, "monotonic", side_effect=[0, 601]):
            server = factory.return_value.__enter__.return_value
            server.sent = False
            with self.assertRaises(TimeoutError):
                serve_cia.serve(self.result, "192.168.1.2")
            server.handle_request.assert_not_called()
            factory.return_value.__exit__.assert_called_once()

    def test_reject_wildcard(self):
        with self.assertRaises(ValueError):
            serve_cia.serve(self.result, "0.0.0.0")


if __name__ == "__main__":
    unittest.main()
