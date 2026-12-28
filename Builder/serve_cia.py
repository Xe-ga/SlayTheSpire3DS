from http.server import BaseHTTPRequestHandler, HTTPServer
import ipaddress
import os
import secrets
import shutil
import subprocess
import time


def lan_address():
    route = subprocess.check_output(["ip", "-4", "route", "get", "192.0.2.1"], text=True)
    fields = route.split()
    if "src" not in fields:
        raise ValueError("Cannot detect LAN address. Specify --bind IP.")
    return fields[fields.index("src") + 1]


class Download(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_HEAD(self):
        self.send_package(False)

    def do_GET(self):
        self.send_package(True)

    def send_package(self, body):
        if self.path != self.server.route:
            self.send_error(404)
            return
        try:
            with self.server.package.open("rb") as stream:
                self.send_response(200)
                self.send_header("Content-Type", "application/octet-stream")
                self.send_header("Content-Length", str(os.fstat(stream.fileno()).st_size))
                self.end_headers()
                if body:
                    shutil.copyfileobj(stream, self.wfile)
                    self.wfile.flush()
                    self.server.sent = True
        except (BrokenPipeError, ConnectionResetError, TimeoutError):
            print("Transfer interrupted. Scan again to retry.", flush=True)


class InstallServer(HTTPServer):
    sent = False

    def get_request(self):
        connection, address = super().get_request()
        connection.settimeout(30)
        return connection, address


def serve(package, bind=None, port=0):
    package = package.resolve(strict=True)
    if package.suffix.lower() != ".cia" or not package.is_file():
        raise ValueError("Expected a CIA file")
    address = ipaddress.IPv4Address(bind or lan_address())
    if not address.is_private or address.is_unspecified or address.is_multicast:
        raise ValueError("Use a private LAN IPv4 address for --bind")
    with InstallServer((str(address), port), Download) as server:
        server.package = package
        server.route = f"/{secrets.token_hex(16)}/StS3D-1.0.3.cia"
        url = f"http://{address}:{server.server_port}{server.route}"
        print("Connect the 3DS to the same trusted network as this PC.\nIn FBI, choose Remote Install → Scan QR Code.")
        print("Scan within 10 minutes. Press Ctrl+C to stop sharing.", flush=True)
        subprocess.run(["qrencode", "-t", "UTF8", "-m", "4", url], check=True)
        deadline = time.monotonic() + 600
        while not server.sent:
            server.timeout = deadline - time.monotonic()
            if server.timeout <= 0:
                raise TimeoutError("No completed transfer. Restart with --serve-only FILE.")
            server.handle_request()
        print("CIA sent. Check FBI on the 3DS to confirm installation.")
