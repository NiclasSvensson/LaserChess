"""Shows the training in a web browser, at http://localhost:8000.

train.py starts this by itself. To look at old runs without training:

    venv/bin/python dashboard.py
"""

import argparse
import json
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import unquote, urlparse

ROOT = Path(__file__).parent
RUNS = ROOT/"runs"


def list_runs():
    """The names of the runs, with the latest first."""
    if not RUNS.exists():
        return []
    runs = [folder for folder in RUNS.iterdir() if (folder/"status.json").exists()]
    runs.sort(key=lambda folder: (folder/"status.json").stat().st_mtime, reverse=True)
    return [folder.name for folder in runs]


def read_run(name):
    folder = RUNS/name
    metrics = folder/"metrics.jsonl"
    lines = metrics.read_text().splitlines() if metrics.exists() else []
    replay = folder/"game.json"
    return dict(
        status=json.loads((folder/"status.json").read_text()),
        metrics=[json.loads(line) for line in lines],
        game=json.loads(replay.read_text()) if replay.exists() else None,
    )


class Handler(BaseHTTPRequestHandler):
    def do_GET(self):
        path = unquote(urlparse(self.path).path)
        try:
            if path == "/":
                self.answer((ROOT/"dashboard.html").read_bytes(), "text/html; charset=utf-8")
            elif path == "/runs":
                self.answer(json.dumps(list_runs()).encode(), "application/json")
            elif path.startswith("/runs/") and path[6:] in list_runs():
                self.answer(json.dumps(read_run(path[6:])).encode(), "application/json")
            else:
                self.send_error(404)
        except (BrokenPipeError, ConnectionResetError):
            pass        # The browser did not wait for the answer

    def answer(self, body, kind):
        self.send_response(200)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, *arguments):
        pass


def start(port):
    """Runs the dashboard in the background of the training."""
    try:
        # Only reachable from this computer
        server = ThreadingHTTPServer(("127.0.0.1", port), Handler)
    except OSError:
        print(f"Port {port} is taken, probably by a dashboard that is already running")
        return
    threading.Thread(target=server.serve_forever, daemon=True).start()
    print(f"Dashboard: http://localhost:{port}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--port", type=int, default=8000)
    port = parser.parse_args().port
    print(f"Dashboard: http://localhost:{port}")
    try:
        ThreadingHTTPServer(("127.0.0.1", port), Handler).serve_forever()
    except KeyboardInterrupt:
        pass
