"""Echte Touch- und Mausereignisse gegen die Bedienoberflaeche ohne 3D-Renderer."""
from pathlib import Path
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from threading import Thread
from shutil import which
from playwright.sync_api import sync_playwright

root = Path(__file__).resolve().parents[1] / 'out/web'
with ThreadingHTTPServer(('127.0.0.1', 0), partial(SimpleHTTPRequestHandler, directory=str(root))) as server, sync_playwright() as p:
    Thread(target=server.serve_forever, daemon=True).start()
    browser = p.chromium.launch(executable_path=which('chromium'))
    page = browser.new_page(has_touch=True, viewport={'width': 390, 'height': 844})
    page.route('**/spiel/spiel.js', lambda r: r.fulfill(content_type='text/javascript', body="""
        import {controls} from './steuerung.js';
        window.saved = [];
        window.read = controls(w => saved.push(w), () => message.textContent='');
        document.getElementById('status').textContent='Wind · Klinge fehlt';
        document.getElementById('power').textContent='Wind';
        deck.hidden=true;
    """))
    page.goto(f'http://127.0.0.1:{server.server_port}/spiel/')
    page.wait_for_function('!!window.read')
    cdp = page.context.new_cdp_session(page)

    def touch(kind, *points):
        cdp.send('Input.dispatchTouchEvent', dict(type='touch'+kind, touchPoints=[
            dict(id=i, x=x, y=y) for i, (x,y) in enumerate(points)]))

    def read():
        return page.evaluate('read()')

    for w,h in [(390,844),(844,390),(320,568)]:
        page.set_viewport_size(dict(width=w,height=h))
        assert page.locator('#pad button:visible').count() == 8
        assert page.evaluate("""[...document.querySelectorAll('button,#stick')].every(b=>{
            const r=b.getBoundingClientRect();return r.left>=0&&r.right<=innerWidth&&r.bottom<=innerHeight&&r.top>=0
        })""")
        stick = page.locator('#stick').bounding_box()
        left = (stick['x']+stick['width']/2,stick['y']+10)
        hit = page.locator('[data-bit="1"]').bounding_box()
        right = (hit['x']+25,hit['y']+20)
        touch('Start', left)
        touch('Start', left,right)
        args = read()
        assert args[1] > .8 and args[6] == args[7] == 1, args
        touch('End')
        assert read()[7:] == [0,1]
        touch('Start',(150,140))
        touch('Move',(184,120))
        assert read()[2] > 0
        touch('Cancel')
        page.tap('#save')
        page.tap('#load')
        assert page.evaluate('saved.splice(0)') == [True,False]
        page.screenshot(path=str(root.parent / f'touch-{w}.png'))
    page.set_viewport_size(dict(width=1280,height=720))
    for key,bit in [('v',2),('ControlLeft',4),('f',8),('q',16),('g',32),('Space',64),('e',128)]:
        page.keyboard.press(key)
        assert read()[6:] == [bit,0,bit]
    page.mouse.click(200,200,button='right')
    assert read()[6:] == [1,0,1]
    assert page.locator('#bindings kbd:visible').count() == 13
    page.screenshot(path=str(root.parent / 'tastatur.png'))
    browser.close()
    server.shutdown()
