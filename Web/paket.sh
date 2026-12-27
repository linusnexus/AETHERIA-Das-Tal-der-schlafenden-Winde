#!/usr/bin/env bash
# Nur fertige Dateien in das statische Vercel-Paket aufnehmen.
set -eu
cd "$(dirname "$0")/.."
for f in index.html kern.mjs kern.wasm licht.bin vorrat.bin koerper.bin licht.json tal.jpg spiel.js start.js steuerung.js finger.js speicher.js tafel.js bild/kette.js klang/klang.js klang/vorrat.js klang/arbeiter.js klang/rechner.mjs klang/rechner.wasm konto.js ui/ui.js ui/ui.css ui/anzeige.css ui/menue.css ui/da.js ui/anschluss.js ui/titel.js ui/karte.js ui/karte.css ui/kartenblatt.js ui/kartenarbeiter.js ui/karte.mjs ui/karte.wasm ui/staende.js ui/pause.js ui/einstellungen.js ui/gespraech.js ui/abspann.js ui/tagebuch.js ui/hueterbuch.js ui/saga.css ui/held.js ui/held.css ui/bauleiste.js ui/muster.js ui/bauen.css viewer.js three.core.js three.module.js; do
  test -s "out/web/spiel/$f" || { echo "Web/spiel.sh zuerst ausführen: $f fehlt" >&2; exit 1; }
done
target=$(mktemp -d out/vercel-XXXXXXXX)
mkdir "$target/public"
cp -R out/web/{bilder,schrift,Shaders,spiel} "$target/public/"
cp Tools/Preview/node_modules/three/LICENSE "$target/public/spiel/three-LICENSE.txt"
sed -e 's/Ein Aufbauspiel in Unreal Engine 5/Ein Aufbauspiel/' \
    -e '/<nav>/i\	<p><a href="/spiel/" style="display:inline-block;margin:.65em 0 .3em;padding:.55em 1.15em;background:var(--tinte);color:white;border-radius:.45em;font-weight:800;text-decoration:none">Lärchenfall spielen</a></p>\n	<p style="font-size:1.05rem">Testversion für Tastatur und Maus, Controller und Finger. Beim Start entsteht das ganze Tal neu, ein Balken zeigt, wie weit es ist. Spielstände bleiben in diesem Browser.</p>' \
    Web/index.html > "$target/public/index.html"
cat > "$target/vercel.json" <<'JSON'
{
  "framework": null,
  "buildCommand": "",
  "installCommand": "",
  "outputDirectory": "public",
  "trailingSlash": true,
  "headers": [
    {"source": "/spiel/kern.wasm", "headers": [{"key": "Content-Type", "value": "application/wasm"}]},
    {"source": "/spiel/kern.mjs", "headers": [{"key": "Content-Type", "value": "text/javascript"}]}
  ]
}
JSON
echo "$target"
