// Direkte Uebergabe an three.js. Zeiger gelten nur waehrend des Aufrufs.
#include "Aether/Show.h"
#include "Aether/Realm.h"
#include "bild_aus.h"
#include "klang_aus.h"
#include <emscripten.h>
#include <cmath>
#include <cstdint>
#include <vector>
using namespace aether;

namespace {
Game g;
Show s;
Options options;
std::string prompt, dialog, saved, feedback;
Frame bildF; float bildB = 1280, bildH = 720; // Bild fuer den neuen Zeichner (Web/bild), 0 x 0: nicht bauen
struct Packed {
    V3 p;
    float u, v;
    int8_t n[4];
    uint8_t c[4];
};
static_assert(sizeof(Packed) == 28);
uint8_t byte(float x) { return uint8_t(clampf(x * 255 + .5f, 0, 255)); }
uint8_t color(float x) { return byte(std::sqrt(x) * .8f); }

EM_JS(void, upload, (const char* id, int mat, const void* v, int nv, const void* i, int ni, const void* inst, int n), {
    Module.mesh(UTF8ToString(id), mat, HEAPU8.slice(v, v + nv * 28),
        HEAPU32.slice(i >>> 2, (i >>> 2) + ni),
        n ? HEAPF32.slice(inst >>> 2, (inst >>> 2) + n * 12) : null);
});
void mesh(const char* id, int mat, const Mesh& m, const std::vector<float>& inst = {}) {
    if (m.i.empty()) return;
    static std::vector<Packed> vertices;
    vertices.clear();
    vertices.reserve(m.v.size());
    for (const auto& v : m.v) vertices.push_back({v.p, v.u, v.v,
        {int8_t(v.n.x * 127), int8_t(v.n.y * 127), int8_t(v.n.z * 127), 0},
        {color(v.c.r), color(v.c.g), color(v.c.b), byte(v.c.a)}});
    upload(id, mat, vertices.data(), vertices.size(), m.i.data(), m.i.size(), inst.data(), inst.size() / 12);
}
void geo(const Geo& a, const std::vector<float>& inst = {}) {
    for (int k = 0; k < int(Mat::Count); ++k) mesh(a.id.c_str(), k, a.m[k], inst);
}
void lights(const std::vector<Light>& ls) {
    for (const auto& l : ls) EM_ASM({
        Module.lights.push([$0,$1,$2,$3,$4,$5,$6,$7,$8]);
    }, l.p.x,l.p.y,l.p.z,l.c.r,l.c.g,l.c.b,l.radius,l.power,l.indoor ? 2 : int(l.nightOnly));
}
void actors() {
    Geo combined;
    auto put = [&](const Geo& a, Xf x) {
        for (size_t k = 0; k < size_t(Mat::Count); ++k)
            if (!a.m[k].empty()) combined.m[k].append(a.m[k], x);
    };
    auto figure = [&](const Figure& f) { Geo a; f.build(a); put(a, {f.origin, {}}); };
    if (!s.cam.hideLocal) figure(s.pl[0]);
    for (size_t i = 0; i < s.np.size(); ++i)
        if (s.npVisible[i] && dist(g.npcs[i].m.p, s.cam.out.p) < 90) figure(s.np[i]);
    for (size_t i = 0; i < g.world.dyn.size(); ++i)
        if (s.dynOn[i]) put(g.world.dyn[i].geo, s.dynX[i]);
    for (const Part& p : s.parts) for (auto x : p.at) put(p.geo, x);
    Geo fx, solid;
    s.fx.build(g, s.pl, s.cam.out, fx);
    put(fx, {s.fx.origin, {}});
    s.fx.solids(g, solid);
    geo(combined); geo(solid); geo(s.canal); geo(s.night); geo(g.buildGeo);
    lights(s.lights);
}
void worldNets() { // feste Netze der Welt an Module.mesh und Module.lights
    const World& w = g.world;
    for (const auto& a : w.geos) geo(a);
    for (const auto& a : w.chunks) geo(a);
    for (size_t k = 0; k < w.protos.size(); ++k) {
        const auto& a = w.protos[k];
        std::vector<float> data;
        for (const auto& i : (a.id.find("gras") != std::string::npos ? w.grass : w.inst)) {
            if (i.proto != k) continue;
            const auto& p = i.x.p;
            const auto& q = i.x.q;
            data.insert(data.end(), {p.x,p.y,p.z,i.scale,q.x,q.y,q.z,q.w,i.tint.r,i.tint.g,i.tint.b,1.f});
        }
        if (!data.empty()) geo(a, data);
    }
    for (const auto& a : w.sheets) mesh(a.id.c_str(), a.fall ? 100 : int(Mat::Water), a.m);
    mesh("wasser", int(Mat::Water), w.water);
    mesh("fall", 100, w.fall);
    mesh("wolkenmeer", int(Mat::Cloud), w.cloudSea);
    lights(w.lights);
}
}

extern "C" {
// Beim Bau dieselbe Welt im selben WebAssembly-Modul mit voller Verdeckung erzeugen.
// Der Renderer uebernimmt genau ein Alpha-Byte je Eckpunkt.
EMSCRIPTEN_KEEPALIVE void bakeLight() {
    g.init(true);
    std::vector<uint8_t> light;
    for (const auto& a : g.world.geos)
        for (const auto& m : a.m)
            for (const auto& v : m.v) light.push_back(byte(v.c.a));
    EM_ASM({ Module.light = HEAPU8.slice($0, $0 + $1); }, light.data(), light.size());
}

EMSCRIPTEN_KEEPALIVE int start(const uint8_t* light, size_t size) {
    g.init(!light);
    if (light) {
        size_t offset = 0;
        for (auto& a : g.world.geos)
            for (auto& m : a.m)
                for (auto& v : m.v) {
                    if (offset >= size) return 0;
                    v.c.a = light[offset++] / 255.f;
                }
        if (offset != size) return 0;
    }
    g.addPlayer("spieler", "Du");
    s.init(g);
    bild::quelle(bildF, s.stg);
    klang::quelle(s, options);
    s.cam.reset(g.players[0].m);
    s.cam.yaw = 1.31f;
    worldNets();
    return 1;
}
EMSCRIPTEN_KEEPALIVE int visible(const char* name) { return s.geoVisible(g, name); }
EMSCRIPTEN_KEEPALIVE const float* frame(float dt, float x, float y, float dx, float dy, int jump, int use, int pressed, int held, int released) {
    auto& p = g.players[0];
    g.events.clear();
    p.m.events.clear();
    p.aim = s.cam.aimDir(); p.eye = s.cam.out.p;
    p.in = {}; p.in.look = p.aim; p.in.stick = {x,y}; p.in.jump = jump;
    p.in.wish = rot(qYaw(s.cam.yaw), V3{y,x,0}) * (1.f / std::max(1.f, std::sqrt(x*x+y*y)));
    std::vector<Interact> buf;
    const auto* action = g.best(0, buf);
    prompt = action ? action->label : "";
    if (use && action && action->enabled) g.use(0, action->id);
    // Bitfolge wie in Web/steuerung.js. Druck und Loslassen koennen im selben Bild liegen.
    constexpr int hit = 1, wave = 2, dash = 4, cast = 8, next = 16, toss = 32;
    feedback.clear();
    p.in.jumpHeld = held & 64;
    p.in.dash = (pressed & dash) && (p.m.grounded() || p.m.mode == Move::Air);
    if (pressed & next) {
        const int count = int(Power::Count);
        for (int i = 1; i <= count; ++i) {
            const int k = (int(p.cast.sel) + i) % count;
            if (g.hasPower(0, Power(k))) { g.order(0, {Ord::Select, "", k, {}, 0}); break; }
        }
    }
    if (pressed & toss) {
        const char* reason = g.tossWhy(0);
        if (reason) feedback = reason;
        p.toss.aim = !reason;
    }
    const bool cancel = p.toss.aim && (pressed & hit);
    if (p.toss.aim && !cancel && (released & toss))
        g.order(0, {Ord::Toss, "", 0, g.tossTarget(0), 0});
    if (cancel || !(held & toss)) p.toss.aim = false;
    const bool casting = !p.toss.aim && !p.fight.busy() && p.fight.charge < .1f;
    if (((pressed | held) & cast) || p.cast.st != Cast::Idle || p.cast.swinging)
        g.castInput(0, casting && (pressed & cast), casting && (held & cast), dt);
    if ((pressed & wave) && !g.hasBlade(0)) feedback = "Die Lichtwelle braucht eine Klinge aus der Zimmerei.";
    g.fightInput(0, !cancel && (pressed & hit), held & hit, pressed & wave, dt);
    g.tick(dt);
    for (const auto& e : g.events) if (e.kind == EvKind::Toast) feedback = e.a;
    for (const auto& e : g.events) if (e.kind == EvKind::Dialog) {
        if (!dialog.empty()) dialog += "\n";
        dialog += e.a + " · " + e.b;
    }
    CamInput in; in.yaw = dx; in.pitch = dy;
    s.chat = !dialog.empty();
    s.tick(g, 0, dt, in, options);
    klang::schritt(s);
    if (bildB > 0) bildF.build(g, s, 0, options, dt, bildB, bildH);
    const auto& c = s.cam.out;
    const V3 t = c.p + rot(c.q, {8,0,0}), sun = g.sunDir(), pos = p.m.p;
    const auto air = airAt(c.p, sun, g.hour, g.rain, g.cloud, g.eclipse(c.p));
    static float view[32];
    const float data[] = {c.p.x,c.p.y,c.p.z,t.x,t.y,t.z,c.fov,g.hour,g.rain,g.wet,air.over,
        float(g.time),s.exposure,s.under,sun.x,sun.y,sun.z,pos.x,pos.y,pos.z,
        air.heaven,air.abyss,air.veil,float(g.skyOpen()),s.sight.x,s.sight.y,s.sight.z,s.sightR,
        s.fx.push.x,s.fx.push.y,s.fx.push.z,s.fx.pushT};
    std::copy_n(data, 32, view);
    return view;
}
EMSCRIPTEN_KEEPALIVE void bildWelt() { worldNets(); } // noch einmal, wenn die Grafikkarte alles vergessen hat
EMSCRIPTEN_KEEPALIVE int bildSichtbar(const float* kaesten, int n, uint8_t* aus) { return bildF.seen(g, s, kaesten, n, aus); } // je Kasten lo, hi: 0 ausser Sicht oder sicher verdeckt
EMSCRIPTEN_KEEPALIVE void bildGroesse(float w, float h) { bildB = w; bildH = h; s.staged = w > 0; }
// Messseite (Web/bild/messen.html): Figur und Kamera an einen Ort stellen, oben mit erwachtem Himmel. Nur in einem Spiel benutzen, das nicht gespeichert wird
EMSCRIPTEN_KEEPALIVE void bildOrt(float x, float y, float z, float yaw, float pitch, float hour, float rain) {
    Mover& m = g.players[0].m; m = {}; m.p = {x, y, z}; m.yaw = yaw; g.hour = hour; g.rain = g.wet = rain; g.weather = rain > .1f ? Weather::Rain : Weather::Clear; g.weatherT = 300;
    if (z > 200) for (const char* k : {"glocke.5", "himmel.offen", "garten.blueht"}) g.f.set(k, 1);
    s.cam.reset(m); s.cam.yaw = yaw; s.cam.pitch = pitch;
}
EMSCRIPTEN_KEEPALIVE const char* feedbackText() { return feedback.c_str(); }
EMSCRIPTEN_KEEPALIVE const char* powerName() { return powerDef(g.players[0].cast.sel).name; }
EMSCRIPTEN_KEEPALIVE int bladeGlow() {
    return g.hasBlade(0) ? int(g.players[0].fight.glow * 100.f) : -1;
}
EMSCRIPTEN_KEEPALIVE void draw() { actors(); }
EMSCRIPTEN_KEEPALIVE const char* hint() { return prompt.c_str(); }
EMSCRIPTEN_KEEPALIVE const char* lines() { return dialog.c_str(); }
EMSCRIPTEN_KEEPALIVE void closeDialog() { dialog.clear(); }
EMSCRIPTEN_KEEPALIVE const char* saveGame() { saved = g.save(); return saved.c_str(); }
EMSCRIPTEN_KEEPALIVE int loadGame(const char* text) {
    if (!g.load(text)) return 0;
    g.addPlayer("spieler","Du");
    s.cam.reset(g.players[0].m);
    klang::quelle(s, options); // was eben noch klang, gehoert zum alten Stand
    dialog.clear();
    return 1;
}
}
