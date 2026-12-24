"""Browser-Test des gebauten Kerns und der IndexedDB in einem eigenen Profil."""
from pathlib import Path
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from functools import partial
from shutil import which
from threading import Thread
from playwright.sync_api import sync_playwright

root = Path(__file__).resolve().parents[1] / 'out' / 'web'
handler = partial(SimpleHTTPRequestHandler, directory=str(root))
with ThreadingHTTPServer(('127.0.0.1', 0), handler) as server, sync_playwright() as p:
    Thread(target=server.serve_forever, daemon=True).start()
    browser = p.chromium.launch(executable_path=which('chromium'))
    page = browser.new_page()
    page.goto(f'http://127.0.0.1:{server.server_port}/')
    page.on('console', lambda msg: print(msg.text, flush=True))
    page.evaluate("""async () => {
        const {slot} = await import('/spiel/speicher.js');
        const {prepare, start: init} = await import('/spiel/start.js');
        const {core, light} = await prepare();
        if (!light) throw Error('Vorberechnetes Licht fehlt');
        let triangles = 0;
        core.mesh = (name, mat, vertices, indices) => { triangles += indices.length / 3; };
        core.lights = [];
        init(core, light);
        if (!triangles || !core.lights.length) throw Error('Leere Welt');
        const step = (forward, use = false) => {
            const ptr = core._frame(1/60, 0, forward, 0, 0, 0, use) >>> 2;
            return Array.from(core.HEAPF32.subarray(ptr + 17, ptr + 20));
        };
        const distance = (a,b) => Math.hypot(...a.map((v,i) => v-b[i]));
        const start = step(0);
        core._frame(1/60, 0, 0, 0, 0, 0, 0, 1, 1, 0);
        if (core._bladeGlow() !== -1 || !core.UTF8ToString(core._feedbackText()).includes('Klinge'))
            throw Error('Hinweis beim Hieb ohne Klinge fehlt');
        if (!core.UTF8ToString(core._powerName())) throw Error('Kraft fehlt');
        core._frame(1/60, 0, 0, 0, 0, 0, 0, 2, 0, 3);
        if (!core.UTF8ToString(core._feedbackText()).includes('Klinge'))
            throw Error('Hinweis zur Lichtwelle fehlt');
        for (let i = 0; i < 140; ++i) {
            step(1);
            if (!core.UTF8ToString(core._hint()).includes('Yuna')) continue;
            const atYuna = step(0, true);
            const lines = core.UTF8ToString(core._lines());
            if (distance(atYuna, start) < 1 || !lines.includes('Yuna')) throw Error('Kein Dialog');
            console.log(lines);
            await slot(core.UTF8ToString(core._saveGame()));
            for (let j = 0; j < 50; ++j) step(-1);
            if (distance(step(0), atYuna) < .5) throw Error('Kein Positionswechsel');
            const save = await slot();
            if (!save || !core.ccall('loadGame', 'number', ['string'], [save]))
                throw Error('Laden fehlgeschlagen');
            if (distance(step(0), atYuna) > .3) throw Error('Falsche Position');
            console.log('Lärchenfall, Bewegung, Yuna, IndexedDB und Rückkehr geprüft.');
            return;
        }
        throw Error('Yuna nicht erreicht');
    }""")
    browser.close()
    server.shutdown()
