"""Local reference server (127.0.0.1 only): serves build/ref and accepts PUT of result files into build/."""
import http.server, os
class H(http.server.SimpleHTTPRequestHandler):
    def __init__(s, *a, **k): super().__init__(*a, directory="build/ref", **k)
    def do_PUT(s):
        n = os.path.basename(s.path); open("build/" + n, "wb").write(s.rfile.read(int(s.headers["Content-Length"]))); s.send_response(204); s.end_headers()
    def end_headers(s): s.send_header("Cache-Control", "no-store"); super().end_headers()
    def log_message(s, *a): pass
http.server.ThreadingHTTPServer(("127.0.0.1", 5500), H).serve_forever()
