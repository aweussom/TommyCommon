# SPDX-License-Identifier: GPL-3.0-or-later
"""A page to listen to what Tests "[.render]" wrote, for a browser on the user's own network.

  python common/tools/listen.py <folder with the WAV files> <address> [port]

Bind it to one address (the Tailscale one), not to 0.0.0.0. It serves the page and the folder's WAV files, nothing else.
"""
import html
import re
import sys
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import unquote

for s in (sys.stdout, sys.stderr):
    s.reconfigure(encoding="utf-8", errors="replace")

LESLIES = [("dry", "Uten Leslie"), ("plugin", "TommyLeslie: LazyWheel"), ("plugin1", "TommyLeslie: setBfree"), ("plugin2", "TommyLeslie: Calf"), ("ours", "Rotoren i TommyTone"), ("lazy", "LazyWheel, bare rotor"), ("lazyamp", "LazyWheel med forsterker"),
           ("calf", "Calf (etterbygd)"), ("sim", "LeslieSim (etterbygd)")]
GROUPS = [  # heading, what it is, [(file, name)]
    ("TommyGrand: samplet i sin helhet", "Flygelet har 16 anslagsnivåer og nå resonans i de åpne strengene. Uprightet er et Kawai med 2 nivåer.", [("TommyGrand-salamander_full", "Salamander Grand"), ("TommyGrand-upright_full", "Upright Piano"), ("TommyGrand-cp80", "Electric Grand CP80")]),
    ("TommyGrand: lett upright", "Bare anslaget er samplet. Brukes til honky-tonk og filt.", [("TommyGrand-upright", "Upright Light")]),
    ("TommyTines: elpiano", "Fysiske modeller. Clavineten har samplet anslag.",
     [("TommyTines-mark1", "Rhodes Mark I"), ("TommyTines-mark2", "Rhodes Mark II"), ("TommyTines-mark5", "Rhodes Mark V"), ("TommyTines-mark7", "Rhodes Mark 7"),
      ("TommyTines-mark8", "Rhodes Mark 8"), ("TommyTines-sparkletop", "Rhodes Sparkle Top"), ("TommyTines-wurli", "Wurlitzer 200A"),
      ("TommyTines-pianet", "Hohner Pianet T"), ("TommyTines-clavinet", "Hohner Clavinet D6")]),
    ("TommyTines: FM-piano", "Nye. FM-syntese som i DX7 og TX816, med egne stemmer.",
     [("TommyTines-fm_dx", "FM Piano DX"), ("TommyTines-fm_tx", "FM Piano TX"), ("TommyTines-fm_bells", "FM Piano Bells")]),
    ("TommyTone: orgel", "Modellerte tonehjul. Et orgel har ikke anslag, så volumet er likt uansett hvor hardt du slår.",
     [("TommyTone-tonewheel", "Tonewheel Organ"), ("TommyTone-restored", "Restored Organ"), ("TommyTone-worn", "Worn Organ")]),
    ("TommyTone: combo- og teaterorgel", "Nye. Registreringene er våre egne, med effektene på.",
     [(f"TommyTone-preset{i}", n) for i, n in ((16, "Combo Vox"), (17, "Combo Vox Vibrato"), (18, "Combo Farfisa"), (19, "Organ A Go Go"), (20, "Theatre Tibia"), (21, "Theatre Full"), (22, "Theatre Soft"))]),
    ("TommyTone: før og nå", "Før: setBfrees rotor. Nå: Leslie-modell og kabinettforsterker i hvert preset (LazyWheel, unntatt teaterorgelet).",
     [(f"TommyTone-{w}preset{i}", f"{n}, {'før' if w else 'nå'}") for i, n in ((0, "Ballad"), (1, "Jazz Trio"), (3, "Gospel Shout"), (5, "Rock"), (9, "Soul"), (12, "All Bars Out")) for w in ("old-", "")]),
    ("TommyTines: Rhodes og FM i lag", "Nytt, tenkt for GalaxyEP.", [("TommyTines-preset41", "Galaxy EP"), ("TommyTines-rhodes_fm", "Uten effekter")]),
    ("Leslie på orgel", "Samme frase gjennom hver modell, like sterkt. Sakte først, raskt fra 4 sekunder. TommyLeslie går tilbake til sakte etter 9 sekunder.",
     [(f"Leslie-orgel-{i}", n) for i, n in LESLIES]),
    ("Leslie på Rhodes", "Det samme med Rhodes Mark I.", [(f"Leslie-rhodes-{i}", n) for i, n in LESLIES]),
]

STYLE = """
:root{--bg:#f1f0eb;--card:#fff;--ink:#17233c;--soft:#5d6880;--line:#d5dae4;--accent:#2450d3;--tint:#e0e7fb}
@media(prefers-color-scheme:dark){:root{--bg:#14181f;--card:#1e242e;--ink:#e9edf5;--soft:#a3aec2;--line:#37404f;--accent:#8ba9ff;--tint:#2a3658}}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.5 Inter,system-ui,sans-serif}
main{max-width:760px;margin:auto;padding:24px 16px 150px}h1{font-size:1.6rem;margin:0 0 4px}h2{font-size:1.05rem;margin:28px 0 0}
p{margin:0 0 10px;color:var(--soft)}.row{display:flex;flex-wrap:wrap;align-items:center;gap:8px;background:var(--card);border:1px solid var(--line);border-radius:8px;padding:8px 12px;margin-top:6px}
.row b{flex:1 1 170px;font-weight:600}button{font:inherit;min-height:44px;padding:0 14px;border:1px solid var(--line);border-radius:6px;background:transparent;color:var(--accent);cursor:pointer}
button[aria-pressed=true]{background:var(--tint);border-color:var(--accent)}button:focus-visible{outline:3px solid var(--accent);outline-offset:2px}
footer{position:fixed;inset:auto 0 0;background:var(--card);border-top:1px solid var(--line);padding:10px 16px calc(10px + env(safe-area-inset-bottom))}
footer div{max-width:728px;margin:auto}audio{width:100%;display:block;margin-top:4px}label{display:inline-flex;gap:8px;align-items:center;min-height:44px}
"""
SCRIPT = """
const a=document.querySelector('audio'),now=document.querySelector('#now');let on=null;
a.addEventListener('error',()=>{now.textContent='Filen kunne ikke spilles';});
a.addEventListener('ended',()=>{on?.setAttribute('aria-pressed','false');});
document.querySelector('#loop').addEventListener('change',e=>a.loop=e.target.checked);
document.querySelectorAll('button').forEach(b=>b.addEventListener('click',()=>{
 if(on===b&&!a.paused){a.pause();b.setAttribute('aria-pressed','false');return}
 const at=on&&on.dataset.kind===b.dataset.kind&&!a.paused?a.currentTime:0;
 on?.setAttribute('aria-pressed','false');on=b;b.setAttribute('aria-pressed','true');
 a.src=b.dataset.file;a.onloadedmetadata=()=>{if(at<a.duration)a.currentTime=at};a.play();now.textContent=b.dataset.name+' · '+b.textContent}));
"""


def page(folder):
    out = []
    for heading, about, sounds in GROUPS:
        rows = []
        for file, name in sounds:
            buttons = "".join(
                f'<button aria-pressed="false" aria-label="{html.escape(name)}, {text}" data-kind="{kind}" data-name="{html.escape(name)}" data-file="/{file}{kind}.wav">{text}</button>'
                for kind, text in (("", "Spill" if file.startswith("Leslie") else "Akkorder"), ("-touch", "Anslag og pedal")) if (folder / f"{file}{kind}.wav").is_file())
            if buttons:
                rows.append(f'<div class="row"><b>{html.escape(name)}</b>{buttons}</div>')
        if rows:
            out.append(f"<h2>{html.escape(heading)}</h2><p>{html.escape(about)}</p>" + "".join(rows))
    return f"""<!DOCTYPE html><html lang="no"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Tommy-instrumentene</title><style>{STYLE}</style></head><body><main><h1>Tommy-instrumentene</h1>
<p>Ingen romklang eller effekter, bortsett fra orgelets roterende høyttaler. Bytter du instrument mens det spiller, fortsetter det nye på samme sted, så du kan sammenligne direkte.</p>
<p>«Anslag og pedal»: samme tone fra svakt til sterkt, så bass og diskant, så en arpeggio med pedalen nede.</p>
{''.join(out)}</main><footer><div><span id="now" aria-live="polite">Velg et instrument</span> &nbsp; <label><input type="checkbox" id="loop"> Gjenta</label>
<audio controls preload="none"></audio></div></footer><script>{SCRIPT}</script></body></html>""".encode("utf-8")


class Handler(BaseHTTPRequestHandler):
    folder = Path()

    def do_HEAD(self):
        self.do_GET()

    def do_GET(self):
        name = unquote(self.path.split("?")[0]).lstrip("/")
        if not name:
            return self.reply(200, "text/html; charset=utf-8", page(self.folder))
        file = self.folder / name
        if not re.fullmatch(r"[\w-]+\.wav", name) or not file.is_file():
            return self.reply(404, "text/plain; charset=utf-8", "Finnes ikke".encode("utf-8"))
        data = file.read_bytes()
        part = re.fullmatch(r"bytes=(\d*)-(\d*)", self.headers.get("Range", ""))  # Safari and seeking need it
        if part and (part[1] or part[2]):
            first = int(part[1]) if part[1] else max(0, len(data) - int(part[2]))
            last = min(int(part[2]) if part[1] and part[2] else len(data) - 1, len(data) - 1)
            if first > last:
                return self.reply(416, "text/plain", b"", {"Content-Range": f"bytes */{len(data)}"})
            return self.reply(206, "audio/wav", data[first:last + 1], {"Content-Range": f"bytes {first}-{last}/{len(data)}"})
        self.reply(200, "audio/wav", data)

    def reply(self, status, kind, body, more=None):
        self.send_response(status)
        for key, value in {"Content-Type": kind, "Content-Length": len(body), "Accept-Ranges": "bytes", "Cache-Control": "no-cache", **(more or {})}.items():
            self.send_header(key, str(value))
        self.end_headers()
        if self.command != "HEAD":
            try:
                self.wfile.write(body)
            except ConnectionError:
                pass  # the browser let go: it seeked or changed the file

    def log_message(self, *_):
        pass


if __name__ == "__main__":
    Handler.folder = Path(sys.argv[1]).resolve()
    address, port = sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 9093
    print(f"http://{address}:{port}/", flush=True)
    ThreadingHTTPServer((address, port), Handler).serve_forever()
