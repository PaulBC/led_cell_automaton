#!/usr/bin/env python3
"""Show the panel in a browser, as LEDs.

Put the program to run after it, and then open http://localhost:8064

    python3 pc/view.py                      the firmware, in Espressif's emulator
    python3 pc/view.py three                the same, with three panels (or two, or one)
    python3 pc/view.py wires m1             the same, decoded from the signal on the M-1's wires
    python3 pc/view.py wires waveshare      and on those of Waveshare's board, with two panels (or add three)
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
import urllib.error
import urllib.request

PORT = 8064
PAGE_PORT = 8065                                     # the panel's own web page, when the firmware is running
FIRMWARE = {"": "emulator", "wires m1": "emulator_wires_m1", "wires waveshare": "emulator_wires_waveshare"}
LAYOUTS = ("one", "two", "three")                     # the names in src/display/panels.h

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
let W = 64, H = 64, panels = [], boxes = true;        // panels: x, y, width, height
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
  c.title = panels.length > 1 ? `Click to ${boxes ? 'hide' : 'see'} the display boundaries` : '';
  if (boxes && panels.length > 1) panels.forEach(([x, y, w, h], i) => {
    g.strokeStyle = g.fillStyle = '#7fa8c9'; g.lineWidth = z * .16;
    g.strokeRect((x + 1.1) * z, (y + 1.1) * z, (w - .2) * z, (h - .2) * z);
    g.font = `${2.6 * z}px system-ui, sans-serif`; g.textBaseline = 'top'; g.fillText(i + 1, (x + 1.9) * z, (y + 1.8) * z);
  });
}
const news = new EventSource('pictures');
news.onmessage = e => { line = e.data; paint(); };
news.addEventListener('panels', e => { const [w, h, ...rest] = e.data.split(' '); W = +w; H = +h; panels = rest.map(p => p.split(',').map(Number)); paint(); });
c.onclick = () => { boxes = !boxes; paint(); };      // a click hides the boxes, or shows them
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
    print(f"{time.strftime('%H:%M:%S')}  The chip thinks it's {time.strftime('%H:%M:%S', time.localtime(chip / 1000))}, which is {how}.", flush=True)
    return off


def choose(layout):
    """Ask for these panels on the display's own web page, as a person would. It restarts if they're new."""
    ask = urllib.request.Request(f"http://127.0.0.1:{PAGE_PORT}/options", f"layout={layout}&order=".encode(), {"X-Panel": "1"})
    direct = urllib.request.build_opener(urllib.request.ProxyHandler({}))
    while True:                                      # until the page is up
        try:
            direct.open(ask, timeout=10).close()
            return
        except urllib.error.HTTPError as e:
            print(f"I couldn't choose the panels: {e.read().decode(errors='replace')}", flush=True)
            return
        except OSError:
            time.sleep(1)


def main():
    command = sys.argv[1:]
    wanted = None
    if command and command[0] in ("-h", "--help"):
        sys.exit(__doc__)
    if command and command[-1] in LAYOUTS and (len(command) == 1 or command[0] == "wires"):
        wanted = command.pop()
    name = " ".join(command)
    if command and command[0] == "wires" and name not in FIRMWARE:
        sys.exit("Which board's wires? Say wires m1 or wires waveshare, and then how many panels, if you like.")
    if name in FIRMWARE:
        build = FIRMWARE[name]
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
        if wanted:
            print("It will restart once, to change the panels.", flush=True)
            threading.Thread(target=choose, args=(wanted,), daemon=True).start()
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
