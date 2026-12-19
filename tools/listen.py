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

LESLIES = [("dry", "Uten Leslie"), ("plugin", "TommyLeslie: LazyWheel"), ("plugin1", "TommyLeslie: setBfree"), ("plugin2", "TommyLeslie: Calf"), ("ours", "Rotoren i TommyOrgan"), ("lazy", "LazyWheel, bare rotor"), ("lazyamp", "LazyWheel med forsterker"),
           ("calf", "Calf (etterbygd)"), ("sim", "LeslieSim (etterbygd)")]
VERBS = [("dry", "Tørt"), ("kCathedral5", "Hall: kCathedral5"), ("kGuitarHall2", "Hall: kGuitarHall2"), ("Verbity2", "Hall: Verbity2"), ("kPlate140", "Plate: kPlate140"),
         ("kPlate240", "Plate: kPlate240"), ("kPlateA", "Plate: kPlateA"), ("kWoodRoom", "Rom: kWoodRoom")]
SONG_VERBS = [VERBS[0], ("now", "Hallen som brukes i dag"), *VERBS[1:]]
CHAINS = [("dry", "Uten master"), ("air", "Air4"), ("nc3", "Air4 + NC-17, LOUDER 3 dB"), ("nc6", "Air4 + NC-17, LOUDER 6 dB"), ("glue", "Limkompressor (ButterComp2) + Air4"),
          ("gluenc3", "Limkompressor + Air4 + NC-17, 3 dB"), ("tape", "Tape (ToTape9) + Air4"), ("tapenc3", "Tape + Air4 + NC-17, 3 dB")]
MASTERS = [("dry", "Uten master (slik den kom, ca. -20 LUFS)"), ("default", "TommyMaster som den starter: mål -9 LUFS"), ("t11", "TommyMaster, mål -11 LUFS"),
           ("t14", "TommyMaster, mål -14 LUFS (strømmetjenestenes nivå)"), ("limitonly", "Bare auto-nivå og limiter, mål -9 (uten glue, tape, air, louder)"),
           ("levelonly", "Bare auto-nivå, mål -9 (alt annet av: toppene går over 0 dB)")]
GROUPS = [  # heading, what it is, [(file, name)]
    ("NYEST: TommyMaster, rockelåt", "NY AUTO-NIVÅ (19.12, kveld): den pumper ikke lenger. Den ferdige pluginen, med standardinnstillingene: auto-nivå, glue, tape, air, NC-17 3 dB og limiter på -1 dBTP. Her er "
     "de IKKE like sterke: volumet er poenget. Hør om -9 blir for presset, og hva tape og resten gjør mot «bare limiter». Auto-nivået stanser når "
     "kjeden tar mer enn 6 dB; da blir det litt under målet.",
     [(f"FX-master-bv-dry" if i == "dry" else f"TommyMaster-bv-{i}", n) for i, n in MASTERS]),
    ("NYEST: TommyMaster, akustisk låt", "Det samme på låta med piano og akustiske gitarer. Den når ikke helt -9 (ca. -10,2): den siste LU-en ville kostet over 6 dB ekstra press.",
     [(f"FX-master-ww-dry" if i == "dry" else f"TommyMaster-ww-{i}", n) for i, n in MASTERS]),
    ("NY: TommyFX chorus-typer, kassegitar", "Juno-60 (to BBD-er i motfase, målt av pendragon-andyh), Dimension D (fire knapper, Florian Anwanders tabell) og en strykeensemble, ved siden av dagens chorus. Alle like sterke, full mix, uten romklang.",
     [(f"TommyFX-chorus-guitar-{i}", m) for i, m in [('dry', 'Tørr'), ('chorus', 'Dagens chorus'), ('juno1', 'Juno I'), ('juno2', 'Juno II'), ('juno12', 'Juno I+II'), ('dim1', 'Dimension 1'), ('dim2', 'Dimension 2'), ('dim3', 'Dimension 3'), ('dim4', 'Dimension 4'), ('ensemble', 'Ensemble')]]),
    ("NY: TommyFX chorus-typer, synth-strykere", "Juno-60 (to BBD-er i motfase, målt av pendragon-andyh), Dimension D (fire knapper, Florian Anwanders tabell) og en strykeensemble, ved siden av dagens chorus. Alle like sterke, full mix, uten romklang.",
     [(f"TommyFX-chorus-synth-{i}", m) for i, m in [('dry', 'Tørr'), ('chorus', 'Dagens chorus'), ('juno1', 'Juno I'), ('juno2', 'Juno II'), ('juno12', 'Juno I+II'), ('dim1', 'Dimension 1'), ('dim2', 'Dimension 2'), ('dim3', 'Dimension 3'), ('dim4', 'Dimension 4'), ('ensemble', 'Ensemble')]]),
    ("NY: TommyFX chorus-typer, Rhodes", "Juno-60 (to BBD-er i motfase, målt av pendragon-andyh), Dimension D (fire knapper, Florian Anwanders tabell) og en strykeensemble, ved siden av dagens chorus. Alle like sterke, full mix, uten romklang.",
     [(f"TommyFX-chorus-rhodes-{i}", m) for i, m in [('dry', 'Tørr'), ('chorus', 'Dagens chorus'), ('juno1', 'Juno I'), ('juno2', 'Juno II'), ('juno12', 'Juno I+II'), ('dim1', 'Dimension 1'), ('dim2', 'Dimension 2'), ('dim3', 'Dimension 3'), ('dim4', 'Dimension 4'), ('ensemble', 'Ensemble')]]),
    ("NY: Hele bandet i TommyRompler, med GM-fyll", "Main A fra to arranger-styles i JJazzLab, alle stemmene: trommene er dine REVO-kit, resten er Discord GM-banken (fri, CC0/CC BY) valgt etter hva keyboard-stemmen er (bass, gitar, kor ...). Midlertidig fyll til stemmene er samplet; uten romklang.",
     [(f"TommyRompler-gm-{st}", st) for st in ("CountryFolkBallad", "Live8Beat")]),
    ("NY: Keyboard-trommer i TommyRompler", "To arranger-styles fra JJazzLab (Main D og Fill In AA, fire takter), spilt av TommyRompler med XG-adressene og trommeoppsettets nivåer: dine REVO-kit (PopDrumKit og PopPercKit). Bare trommene ennå; de andre stemmene venter på en GM-lydbank.",
     [(f"TommyRompler-{st}-{p}", f"{st}, {n}") for st in ("CountryFolkBallad", "Live8Beat") for p, n in (("main-last", "Main D"), ("fill", "Fill In AA"))]),
    ("NY: Upright-piano i vår egen sampler", "Samme MIDI gjennom tre frie samplesett, i vår nye sampler, like sterke, uten romklang. «Spill»: akkorder med pedal og en melodi. «Anslag»: en skala som slås hardere og hardere. Kawai er det TommyPiano bruker i dag.",
     [(f"TommyRompler-upright-{i}", n) for i, n in (("kw", "Kawai (FreePats), 2 lag"), ("vsco1", "VSCO Upright Nr. 1, 3 lag, 2 veksler"), ("vscoplayer", "VSCO Upright Piano, 3 lag"))]),
    ("I NATT: TommyFX, modulasjon på Rhodes", "Den ferdige pluginen, ikke prototypen. Alle like sterke. Ekkoet er 1/8 punktert ved 120 bpm, ping-pong.",
     [(f"TommyFX-mod-rhodes-{i}", n) for i, n in (("dry", "Tørr"), ("chorus", "Chorus"), ("flanger", "Flanger"), ("phaser", "Phaser"), ("tremolo", "Tremolo"), ("autopan", "Auto-pan"), ("delay", "Delay"))]),
    ("TommyFX, Clavinet: wah med mer kropp", "Wah-en åpner seg etter hvor hardt du slår. A er den fra i natt. B og C: alt under 400 Hz går utenom wah-en, C slipper i tillegg mer av det under båndet gjennom. D: som C, og toppen i wah-en er halvparten så skarp (ca. +7 dB i stedet for +13). Alle like sterke.",
     [(f"TommyFX-mod-clav-{i}", n) for i, n in (("dry", "Tørr"), ("wah", "A: wah fra i natt"), ("wah-b", "B: bunnen utenom"), ("wah-c", "C: bunnen utenom, mer under båndet"), ("wah-d", "D: som C, mykere topp (valgt)"), ("phaser", "Phaser"))]),
    ("I NATT: TommyFX, de sju klangene på flygel", "Standardinnstillinger: lengde 40 %, nivå 25 %. Klangene er jevnet ut til omtrent samme styrke.",
     [(f"TommyFX-hall-piano-{i}", n) for i, n in (("dry", "Tørr"), ("cathedral", "Cathedral"), ("guitarhall", "Guitar Hall"), ("verbity", "Verbity"), ("plate140", "Plate 140"), ("plate240", "Plate 240"), ("platea", "Plate A"), ("woodroom", "Wood Room"))]),
    ("I NATT: TommyFX på trommer", "90sGuitarPop. Hør etter basstromma: med lavkutt 200 Hz holder den seg utenfor klangen, med 20 Hz går den inn.",
     [(f"TommyFX-drums-{i}", n) for i, n in (("dry", "Tørr"), ("hall-lowcut200", "Cathedral, lavkutt 200 Hz"), ("hall-lowcut20", "Cathedral, lavkutt 20 Hz"), ("comp", "Kompressor 60 %"), ("eq-presence", "EQ: +4 dB ved 3,5 kHz"))]),
    ("NY: Trommer fra ekte stiler", "«Keyboardet» er et opptak av den ekte varen, med sin egen romklang. «Feil sett» er Revo-utgaven på StandardKit: da blir hi-hat til surdo og scratch.",
     [(f"Drumstil-{g}-{i}", f"{name}: {n}") for g, name in (("gitar", "90sGuitarPop"), ("shuffle", "LovelyShuffle"), ("piano", "ChartPianoShuffle"))
      for i, n in (("kbd", "keyboardet selv"), ("revo", "TommyDrums, PopDrumKit"), ("std", "gammel utgave, StandardKit"), ("feil", "feil sett"))]),
    ("TommyDrums: testgroove", "Et enkelt mønster skrevet for testen, ikke fra en stil.", [("TommyDrums-127-8-73", "PopDrumKit"), ("TommyDrums-127-0-0", "StandardKit")]),
    ("NY: Master, rockelåt", "Alle er like sterke her, så du hører klangen og ikke volumet. Hør etter stortromma og bassen.", [(f"FX-master-bv-{i}", n) for i, n in CHAINS]),
    ("NY: Master, akustisk låt", "Det samme på en låt med piano og akustiske gitarer.", [(f"FX-master-ww-{i}", n) for i, n in CHAINS]),
    ("NY: Klang i rockelåten", "Trommer og bass er uten. Klangen er løftet til 15 dB under resten, mye mer enn i den ferdige miksen, for at forskjellene skal høres.", [(f"FX-klang-bv-{i}", n) for i, n in SONG_VERBS]),
    ("NY: Klang i den akustiske låten", "Som over. Pianoet har sitt eget rom.", [(f"FX-klang-ww-{i}", n) for i, n in SONG_VERBS]),
    ("NY: Klang på flygel", "Airwindows-klanger, stilt til samme styrke og omtrent samme lengde (ca. 2 sekunder, rommet ca. 0,7).", [(f"FX-klang-piano-{i}", n) for i, n in VERBS]),
    ("NY: Klang på Rhodes", "Det samme med Rhodes Mark I.", [(f"FX-klang-rhodes-{i}", n) for i, n in VERBS]),
    ("NY: Modulasjon og delay på Rhodes", "«Vår» er en ny prototype der alle deler én LFO.",
     [(f"FX-mod-rhodes-{i}", n) for i, n in (("dry", "Tørt"), ("chorus", "Chorus, vår"), ("chorus-sc", "Chorus, StereoChorus"), ("chorus-ce", "Chorus, ChorusEnsemble"), ("flanger", "Flanger, vår"),
                                            ("phaser", "Phaser, vår"), ("tremolo", "Tremolo, vår"), ("tremolo-aw", "Tremolo, Airwindows"), ("autopan", "Autopan, vår"), ("delay", "Delay i takt, vår"))]),
    ("NY: Wah og phaser på Clavinet", "Wah-en åpner seg etter hvor hardt du slår.", [(f"FX-mod-clav-{i}", n) for i, n in (("dry", "Tørt"), ("wah", "Wah, vår"), ("phaser", "Phaser, vår"))]),
    ("TommyPiano: samplet i sin helhet", "Flygelet har 16 anslagsnivåer og nå resonans i de åpne strengene. Uprightet er et Kawai med 2 nivåer.", [("TommyGrand-salamander_full", "Salamander Grand"), ("TommyGrand-upright_full", "Upright Piano"), ("TommyGrand-cp80", "Electric Grand CP80")]),
    ("TommyPiano: lett upright", "Bare anslaget er samplet. Brukes til honky-tonk og filt.", [("TommyGrand-upright", "Upright Light")]),
    ("TommyEPiano: elpiano", "Fysiske modeller. Clavineten har samplet anslag.",
     [("TommyEPiano-mark1", "Rhodes Mark I"), ("TommyEPiano-mark2", "Rhodes Mark II"), ("TommyEPiano-mark5", "Rhodes Mark V"), ("TommyEPiano-mark7", "Rhodes Mark 7"),
      ("TommyEPiano-mark8", "Rhodes Mark 8"), ("TommyEPiano-sparkletop", "Rhodes Sparkle Top"), ("TommyEPiano-wurli", "Wurlitzer 200A"),
      ("TommyEPiano-pianet", "Hohner Pianet T"), ("TommyEPiano-clavinet", "Hohner Clavinet D6")]),
    ("TommyEPiano: FM-piano", "Nye. FM-syntese som i DX7 og TX816, med egne stemmer.",
     [("TommyEPiano-fm_dx", "FM Piano DX"), ("TommyEPiano-fm_tx", "FM Piano TX"), ("TommyEPiano-fm_bells", "FM Piano Bells")]),
    ("TommyOrgan: orgel", "Modellerte tonehjul. Et orgel har ikke anslag, så volumet er likt uansett hvor hardt du slår.",
     [("TommyOrgan-tonewheel", "Tonewheel Organ"), ("TommyOrgan-restored", "Restored Organ"), ("TommyOrgan-worn", "Worn Organ")]),
    ("TommyOrgan: combo- og teaterorgel", "Nye. Registreringene er våre egne, med effektene på.",
     [(f"TommyOrgan-preset{i}", n) for i, n in ((16, "Combo Vox"), (17, "Combo Vox Vibrato"), (18, "Combo Farfisa"), (19, "Organ A Go Go"), (20, "Theatre Tibia"), (21, "Theatre Full"), (22, "Theatre Soft"))]),
    ("TommyOrgan: før og nå", "Før: setBfrees rotor. Nå: Leslie-modell og kabinettforsterker i hvert preset (LazyWheel, unntatt teaterorgelet).",
     [(f"TommyOrgan-{w}preset{i}", f"{n}, {'før' if w else 'nå'}") for i, n in ((0, "Ballad"), (1, "Jazz Trio"), (3, "Gospel Shout"), (5, "Rock"), (9, "Soul"), (12, "All Bars Out")) for w in ("old-", "")]),
    ("TommyEPiano: Rhodes og FM i lag", "Nytt, tenkt for GalaxyEP.", [("TommyEPiano-preset41", "Galaxy EP"), ("TommyEPiano-rhodes_fm", "Uten effekter")]),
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
                for kind, text in (("", "Spill" if file.startswith(("Leslie", "FX", "TommyDrums", "TommyFX", "TommyRompler", "Drumstil")) else "Akkorder"), ("-touch", "Anslag" if file.startswith("TommyRompler") else "Anslag og pedal")) if (folder / f"{file}{kind}.wav").is_file())
            if buttons:
                rows.append(f'<div class="row"><b>{html.escape(name)}</b>{buttons}</div>')
        if rows:
            out.append(f"<h2>{html.escape(heading)}</h2><p>{html.escape(about)}</p>" + "".join(rows))
    return f"""<!DOCTYPE html><html lang="no"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Tommy-instrumentene</title><style>{STYLE}</style></head><body><main><h1>Tommy-instrumentene</h1>
<p>Effektprøvene står først. Instrumentene under er uten romklang og effekter, bortsett fra orgelets roterende høyttaler. Bytter du instrument mens det spiller, fortsetter det nye på samme sted, så du kan sammenligne direkte.</p>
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
