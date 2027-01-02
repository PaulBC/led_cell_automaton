#!/usr/bin/env python3
"""Show the panel in a browser, as LEDs.

Put the program to run after it, and then open http://localhost:8064

    python3 pc/view.py                      the firmware, in Espressif's emulator
    python3 pc/view.py wall                 the same, for two panels one above the other
    python3 pc/view.py wide                 the same, for three panels side by side, 96 by 64
    python3 pc/view.py wires                decoded from the signal on the M-1's wires (also wall_wires, wide_wires)
    python3 pc/view.py ./panel --lines      the PC version (add a show, such as weave)

Anything else the program prints goes to this window. Ctrl-C stops both.
"""
import http.server
import os
import re
import subprocess
import sys
import threading
import time

PORT = 8064
PAGE_PORT = 8065                                     # the panel's own web page, when the firmware is running
FIRMWARE = {"": "emulator"}
FIRMWARE.update({name: "emulator_" + name for name in ("wall", "wide", "wires", "wall_wires", "wide_wires")})

PAGE = rb"""<!DOCTYPE html>
<html lang="en">
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>LED CA</title>
<style>
  html, body { height: 100%; margin: 0; background: #0c0a0a; }
  body { display: grid; place-items: center; }
  canvas { border-radius: 6px; }
</style>
<canvas id="c" role="img" aria-label="The panel's lights"></canvas>
<script>
const c = document.getElementById('c'), g = c.getContext('2d');
let W = 64, H = 64, panels = [], boxes = true;        // panels: x, y, width, height, quarter turns
// What each of the three lights in a dot looks like: its edge, its face, its middle, and its glow.
const LOOKS = [[238,36,16], [255,66,38], [255,138,102], [255,42,20]].map(red => [red, [red[1], red[0], red[1]], [red[2], red[1] + 30, 255]]);
const sprites = new Map();
function sprite(r, g, b) {                           // each is a share of the panel's brightest, 0 to 1
  // a quarter of full power already looks bright, and eyes even out the rest
  const eye = v => Math.min(1, (v * 4) ** 0.45), power = [eye(r), eye(g), eye(b)];
  const key = power.map(v => Math.round(v * 40)).join();
  if (!sprites.has(key)) {
    const most = Math.max(...power), mix = look => [0, 1, 2].map(k => Math.min(255, Math.round(look.reduce((sum, c, i) => sum + c[k] * power[i] / most, 0))));
    const [edge, face, middle, glow] = LOOKS.map(mix), p = document.createElement('canvas'), q = p.getContext('2d');
    p.width = p.height = 128;
    q.globalAlpha = most;
    const halo = q.createRadialGradient(64, 64, 26, 64, 64, 64);
    halo.addColorStop(0, `rgba(${glow},.4)`); halo.addColorStop(1, `rgba(${glow},0)`); q.fillStyle = halo; q.fillRect(0, 0, 128, 128);
    const disk = q.createRadialGradient(64, 64, 0, 64, 64, 26);
    disk.addColorStop(0, `rgb(${middle})`); disk.addColorStop(0.55, `rgb(${face})`); disk.addColorStop(1, `rgb(${edge})`);
    q.fillStyle = disk; q.beginPath(); q.arc(64, 64, 26, 0, 7); q.fill();
    sprites.set(key, p);
  }
  return sprites.get(key);
}
let line = '';
function dots(draw) {                                // a period is dark, and anything else is rrggbb
  for (let i = 0, p = 0; i < W * H && p < line.length; i++) {
    if (line[p] === '.') { p++; continue; }
    draw(i, ...[0, 2, 4].map(k => (parseInt(line.substr(p + k, 2), 16) / 255) ** 2));
    p += 6;
  }
}
function paint() {
  const dots1 = Math.min(innerWidth * .94 / (W + 2), innerHeight * .94 / (H + 2)), z = dots1 * Math.min(devicePixelRatio || 1, 2);
  c.style.width = dots1 * (W + 2) + 'px'; c.style.height = dots1 * (H + 2) + 'px';
  c.width = z * (W + 2); c.height = z * (H + 2);
  g.fillStyle = '#0a0606'; g.fillRect(0, 0, c.width, c.height);
  g.fillStyle = '#211312';
  for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) { g.beginPath(); g.arc((x + 1.5) * z, (y + 1.5) * z, 0.4 * z, 0, 7); g.fill(); }
  dots((i, red, green, blue) => g.drawImage(sprite(red, green, blue), (i % W + 0.5) * z, (Math.floor(i / W) + 0.5) * z, 2 * z, 2 * z));
  if (boxes && panels.length > 1) panels.forEach(([x, y, w, h, turn], i) => {
    g.strokeStyle = g.fillStyle = '#7fa8c9'; g.lineWidth = z * .16;
    g.strokeRect((x + 1.1) * z, (y + 1.1) * z, (w - .2) * z, (h - .2) * z);
    // its number, in the corner that is top left on the panel itself, turned the way the panel is
    const [cx, cy] = [[0, 0], [w, 0], [w, h], [0, h]][turn];
    g.save(); g.translate((x + 1 + cx) * z, (y + 1 + cy) * z); g.rotate(turn * Math.PI / 2);
    g.font = `${2.6 * z}px system-ui, sans-serif`; g.textBaseline = 'top'; g.fillText(`${i + 1} \u2191`, .9 * z, .8 * z); g.restore();
  });
}
const news = new EventSource('pictures');
news.onmessage = e => { line = e.data; paint(); };
news.addEventListener('panels', e => { const [w, h, ...rest] = e.data.split(' '); W = +w; H = +h; panels = rest.map(p => p.split(',').map(Number)); paint(); });
c.onclick = () => { boxes = !boxes; paint(); };      // a click hides the boxes
addEventListener('resize', paint); paint();
</script>
</html>
"""

news = threading.Condition()
latest = [0, ""]                                     # how many pictures so far, and the last one
layout = []                                          # what PANELS said, as one string


class Handler(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path == "/pictures":
            self.send_response(200)
            self.send_header("Content-Type", "text/event-stream")
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            seen, told = 0, None
            try:
                while True:
                    with news:
                        news.wait_for(lambda: latest[0] > seen, timeout=10)
                        fresh, (seen, text) = latest[0] > seen, latest
                        if layout and told != layout[0]:
                            told = layout[0]
                            self.wfile.write(f"event: panels\ndata: {told}\n\n".encode())
                    self.wfile.write(f"data: {text}\n\n".encode() if fresh else b": still here\n\n")
                    self.wfile.flush()
            except OSError:
                return                               # the page was closed
        elif self.path == "/":
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(PAGE)))
            self.end_headers()
            self.wfile.write(PAGE)
        else:
            self.send_error(404)

    def log_message(self, *_):
        pass


def compare(chip, last):
    """Say so when the chip's clock has moved against this computer's. Returns what was last said."""
    off = chip / 1000 - time.time()
    if last is not None and abs(off - last) < 2:
        return last
    how = "right" if abs(off) < 1 else f"{abs(off):.1f} seconds {'ahead' if off > 0 else 'behind'}"
    print(f"{time.strftime('%H:%M:%S')}  The chip's clock is {how}, by this computer's.", flush=True)
    return off


def main():
    command = sys.argv[1:] or [""]
    if command[0] in ("-h", "--help"):
        sys.exit(__doc__)
    if command[0] in FIRMWARE:
        build = FIRMWARE[command[0]]
        firmware = f".pio/build/{build}/firmware.factory.bin"
        if not os.path.exists(firmware):
            sys.exit(f"That firmware isn't here yet. From the top folder, run: pio run -e {build}")
        command = ["esp-emu", "--chip", "esp32s3", "--firmware", firmware,
                   "--net", f"user,hostfwd=tcp:127.0.0.1:{PAGE_PORT}-:80"]
    try:
        # only this computer can see the page
        server = http.server.ThreadingHTTPServer(("127.0.0.1", PORT), Handler)
    except OSError:
        sys.exit(f"Port {PORT} is busy. Is this already running in another window?")
    server.daemon_threads = True
    try:
        program = subprocess.Popen(command, stdout=subprocess.PIPE)
    except FileNotFoundError:
        sys.exit(f"I can't find {command[0]}.")
    threading.Thread(target=server.serve_forever, daemon=True).start()
    print(f"Open http://localhost:{PORT} in a browser. Ctrl-C here stops it.", flush=True)
    if command[0] == "esp-emu":
        print(f"The panel's own page, to change what it shows, is http://localhost:{PAGE_PORT} once it has started.", flush=True)
    off = None
    try:
        for raw in program.stdout:
            text = raw.decode(errors="replace").rstrip("\r\n")
            if re.fullmatch(r"TIME \d{13}", text):
                off = compare(int(text[5:]), off)
                continue
            if re.fullmatch(r"PANELS [\d ,]+", text):
                layout[:] = [text[7:]]
                continue
            found = re.search(r"LIGHT ([.0-9a-f]{4096,})$", text)
            if found:
                with news:
                    latest[:] = latest[0] + 1, found[1]
                    news.notify_all()
            else:
                print(text, flush=True)
        print("The program has stopped.")
    except KeyboardInterrupt:
        print()
    finally:
        if program.poll() is None:
            program.terminate()


if __name__ == "__main__":
    main()
