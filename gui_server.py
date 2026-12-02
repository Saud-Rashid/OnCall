"""
MediQueue ER - GUI Bridge Server
Starts the compiled C++ backend (bin/hospital_engine.exe --api) in a persistent
subprocess and serves the interactive web dashboard on http://127.0.0.1:8765.
Zero external Python packages required (uses only Python 3 standard library).
"""

import json
import os
import subprocess
import sys
import threading
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
EXE_PATH = os.path.join(BASE_DIR, "bin", "hospital_engine.exe")
WEB_PATH = os.path.join(BASE_DIR, "web", "index.html")


def sanitize(text: str) -> str:
    return str(text or "").replace("|", "/").replace("\r", " ").replace("\n", " ").strip()


class CppEngineBridge:
    def __init__(self, exe_path: str):
        if not os.path.exists(exe_path):
            raise FileNotFoundError(
                f"C++ binary not found at {exe_path}. Run build.bat first."
            )
        self.proc = subprocess.Popen(
            [exe_path, "--api"],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            bufsize=1,
            cwd=BASE_DIR,
        )
        self.lock = threading.Lock()

    def send_command(self, line: str) -> dict:
        with self.lock:
            if self.proc.poll() is not None:
                raise RuntimeError("C++ engine process exited unexpectedly.")
            self.proc.stdin.write(line + "\n")
            self.proc.stdin.flush()
            resp = self.proc.stdout.readline()
            if not resp:
                raise RuntimeError("Empty response from C++ engine.")
            return json.loads(resp)

    def close(self):
        with self.lock:
            if self.proc.poll() is None:
                try:
                    self.proc.stdin.write("QUIT\n")
                    self.proc.stdin.flush()
                    self.proc.wait(timeout=2)
                except Exception:
                    self.proc.kill()


ENGINE = None


class GuiHandler(BaseHTTPRequestHandler):
    def log_message(self, format, *args):
        pass

    def _send_json(self, data: dict, status: int = 200):
        body = json.dumps(data).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        parsed = urlparse(self.path)
        if parsed.path in ("/", "/index.html"):
            with open(WEB_PATH, "rb") as f:
                content = f.read()
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(content)))
            self.end_headers()
            self.wfile.write(content)
            return

        if parsed.path == "/api/state":
            try:
                self._send_json(ENGINE.send_command("STATE"))
            except Exception as exc:
                self._send_json({"ok": False, "message": str(exc)}, 500)
            return

        self.send_error(404, "Not Found")

    def do_POST(self):
        parsed = urlparse(self.path)
        length = int(self.headers.get("Content-Length", "0"))
        raw = self.rfile.read(length) if length > 0 else b"{}"
        try:
            payload = json.loads(raw.decode("utf-8"))
        except Exception:
            payload = {}

        try:
            if parsed.path == "/api/register":
                cmd = "|".join([
                    "REGISTER",
                    str(int(payload.get("id", 0))),
                    sanitize(payload.get("name", "")),
                    str(int(payload.get("age", 0))),
                    sanitize(payload.get("contact", "N/A")),
                    sanitize(payload.get("condition", "")),
                    str(int(payload.get("severity", 4))),
                ])
            elif parsed.path == "/api/call-next":
                cmd = f"CALL_NEXT|{sanitize(payload.get('ward', ''))}"
            elif parsed.path == "/api/update-severity":
                cmd = "|".join([
                    "UPDATE_SEV",
                    str(int(payload.get("id", 0))),
                    str(int(payload.get("severity", 4))),
                    sanitize(payload.get("condition", "")),
                ])
            elif parsed.path == "/api/discharge":
                cmd = f"DISCHARGE|{int(payload.get('id', 0))}|{sanitize(payload.get('notes', 'Recovered'))}"
            elif parsed.path == "/api/delete":
                cmd = f"DELETE|{int(payload.get('id', 0))}"
            elif parsed.path == "/api/search":
                cmd = f"SEARCH|{int(payload.get('id', 0))}"
            elif parsed.path == "/api/undo":
                cmd = "UNDO"
            elif parsed.path == "/api/demo":
                cmd = "DEMO"
            elif parsed.path == "/api/reset":
                cmd = "RESET"
            else:
                self._send_json({"ok": False, "message": "Unknown endpoint"}, 404)
                return

            self._send_json(ENGINE.send_command(cmd))
        except Exception as exc:
            self._send_json({"ok": False, "message": str(exc)}, 500)


def main():
    global ENGINE
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 8765
    no_browser = "--no-browser" in sys.argv

    ENGINE = CppEngineBridge(EXE_PATH)
    server = ThreadingHTTPServer(("127.0.0.1", port), GuiHandler)
    url = f"http://127.0.0.1:{port}/"
    print(f"MediQueue ER GUI running at {url}")
    print("Press Ctrl+C to stop.")

    if not no_browser:
        threading.Timer(0.4, lambda: webbrowser.open(url)).start()

    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nShutting down...")
    finally:
        server.server_close()
        ENGINE.close()


if __name__ == "__main__":
    main()
