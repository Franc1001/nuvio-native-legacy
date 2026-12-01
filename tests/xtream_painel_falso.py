# Mock Xtream panel: N channels in C categories, optional throughput limit.
#   python3 xtmock.py PORT N C KBPS   (KBPS 0 = unlimited)
import http.server, socketserver, sys, json, time, random
PORT, N, C, KBPS = int(sys.argv[1]), int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4])
random.seed(7)
cats = [{"category_id": str(1000 + i), "category_name": ("AL| 24/7 ALBANIA %d" % i) if i % 3 == 0 else ("UK| SPORTS %d" % i), "parent_id": 0} for i in range(C)]
streams = []
for i in range(N):
    g = i * C // N
    q = ["FHD", "HD", "HEVC"][i % 3]
    streams.append({"num": i + 1, "name": "ALB| CHANNEL %d %s" % (i // 3, q), "stream_type": "live",
        "stream_id": 50000 + i, "stream_icon": "http://logo.invalid/%d.png" % i,
        "epg_channel_id": "ch%d.al" % (i // 3), "added": "1700000000", "is_adult": 0,
        "category_id": str(1000 + g), "category_ids": [1000 + g], "custom_sid": "", "tv_archive": 0,
        "direct_source": "", "tv_archive_duration": 0})
LISTA = json.dumps(streams).encode()
CATS = json.dumps(cats).encode()
LOGIN = json.dumps({"user_info": {"username": "u", "password": "p", "auth": 1, "status": "Active",
    "exp_date": "1900000000", "is_trial": "0", "active_cons": "0", "created_at": "1700000000",
    "max_connections": "1", "allowed_output_formats": ["m3u8", "ts"]},
    "server_info": {"url": "127.0.0.1", "port": str(PORT), "server_protocol": "http", "timezone": "Europe/Tirane",
    "timestamp_now": int(time.time()), "time_now": ""}}).encode()
sys.stderr.write("mock: %d channels, %d categories, list %.1f MB, %d kbps\n" % (N, C, len(LISTA) / 1e6, KBPS))
class H(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    def log_message(self, *a): pass
    def mandar(self, corpo, tipo="application/json"):
        self.send_response(200); self.send_header("Content-Type", tipo)
        self.send_header("Content-Length", str(len(corpo))); self.end_headers()
        if not KBPS:
            self.wfile.write(corpo); return
        passo = max(1, KBPS * 1000 // 8 // 20)
        for i in range(0, len(corpo), passo):
            try: self.wfile.write(corpo[i:i + passo]); self.wfile.flush()
            except Exception: return
            time.sleep(0.05)
    def do_GET(self):
        p = self.path
        sys.stderr.write("mock GET %s\n" % p.split("&password")[0])
        if p.startswith("/player_api.php"):
            if "get_live_streams" in p: return self.mandar(LISTA)
            if "get_live_categories" in p: return self.mandar(CATS)
            if "action=" in p: return self.mandar(b"[]")
            return self.mandar(LOGIN)
        if p.startswith("/xmltv.php"): return self.mandar(b'<?xml version="1.0"?><tv></tv>', "text/xml")
        self.send_response(404); self.send_header("Content-Length", "0"); self.end_headers()
class S(socketserver.ThreadingMixIn, http.server.HTTPServer): daemon_threads = True; allow_reuse_address = True
S(("127.0.0.1", PORT), H).serve_forever()
