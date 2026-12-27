#include "Aether/Region.h"
#include "Aether/Session.h"
#include "Aether/HeroStage.h"
#include "Aether/Layout.h"
#include <cstdio>
#include <random>

namespace aether {
using namespace layout;

const char* const Session::kSlots[4] = {"auto", "platz1", "platz2", "platz3"};
static const std::string kPad = "Gamepad_", kFinger = "Finger_";
bool Session::down(Do d) const { const Binding& b = o.bind(d); return (!b.a.empty() && held.count(b.a)) || (!b.b.empty() && held.count(b.b)) || (!b.pad.empty() && held.count(b.pad)) || (touch && held.count(kFinger + b.key)); }
bool Session::hit(const InputState& in, Do d) const { const Binding& b = o.bind(d); for (const std::string& k : in.press) if (k == b.a || k == b.b || k == b.pad || (touch && k.size() > kFinger.size() && k.compare(kFinger.size(), std::string::npos, b.key) == 0 && k.rfind(kFinger, 0) == 0)) return !k.empty(); return false; }

void Session::start(bool withAO, const Game* world) { if (world) { if (world != &g) g = *world; } else g.init(withAO); blank = g.save(); s.init(g); std::string t; if (files.read && files.read("optionen", t)) o.load(t); if (o.netId.empty()) { std::random_device rd; char b[24]; std::snprintf(b, sizeof b, "%08x%08x", unsigned(rd()), unsigned(rd())); o.netId = b; saveOptions(); } slots(); toTitle(); }
void Session::enter() { // Figuren und Darstellung auf den neuen Stand setzen
	for (Player& p : g.players) { p.used = p.ready = false; } local = g.addPlayer(userId, userName); Player& P = g.players[size_t(local)]; P.ready = true; P.in = {}; P.holdUse = false; g.events.clear(); P.m.events.clear(); fresh(); net.restarted(*this);
}
void Session::fresh() { Player& P = g.players[size_t(local)]; const double clock = s.stg.clock; const bool staged = s.staged; s = Show{}; s.staged = staged; s.init(g); s.stg.clock = clock; /* der Zeichner rechnet mit Zeiten dieser Uhr weiter */ s.cam.reset(P.m); s.cam.yaw = P.m.yaw; const bool c = hud.compass; const NetInfo n = hud.net; const int pk = hud.pick; const uint32_t out = hud.outside; const bool plan = hud.outBuild; const float hs = hud.scale; hud = Hud{}; hud.outside = out; hud.outBuild = plan; hud.scale = hs; hud.compass = c; hud.net = n; hud.pick = pk; slots(); ++epoch; saveT = playT = 0; castWas = castHeld = sprintOn = strikeOn = strikeHeld = tossArm = false; P.lock = {}; flick = lockRest = 0;
}
void Session::enterGuest(int index, V3 at, float yaw) { // leere Welt, eigener Platz; der Stand folgt
	g.load(blank); g.players.clear(); for (int i = 0; i <= index; ++i) { Player p; p.used = p.ready = i == index; g.players.push_back(std::move(p)); } local = index; g.authority = false; g.fauna.clear(); g.intro = false; Player& P = g.players[size_t(index)]; P.name = o.name; P.m.teleport(at, yaw); g.events.clear();
}
void Session::welcomed() { fresh(); title = false; fade = 1; after = 0; if (!o.hero.empty()) net.order({Ord::Mod, "held.bild." + o.hero, o.heroStart, {}, 0}); } // der Gastgeber prueft und legt es ab
void Session::toTitle() { hero.shut(); if (net.role == Net::Guest && net.ready) { net.leave(*this); return; } /* leave ruft toTitle danach selbst auf */ if (net.role != Net::Solo) net.leave(*this); g.authority = true; g.load(blank); g.players.clear(); enter(); title = true; g.hour = 18.4f; g.wet = .6f; g.intro = false; hud.open(Page::Title); hud.net = {}; }
void Session::newGame(const HeroDraft* d) { hero.shut(); g.load(blank); g.players.clear(); enter(); title = false; if (d) { heroKeep(g.f, userId, d->look, d->start); g.players[size_t(local)].name = d->name; } g.intro = true; g.introT = 0; g.wet = 1; g.mod.rpg.settle(g, local); }
void Session::slots() { static const char* nm[4] = {"Automatisch gesichert", "Platz 1", "Platz 2", "Platz 3"}; hud.saves.clear(); for (int i = 0; i < 4; ++i) { SaveInfo q; q.slot = kSlots[i]; q.name = nm[i]; std::string t; if (files.read && files.read(q.slot, t) && !t.empty()) { q.used = true; q.ok = Game::summary(t, q.text); } hud.saves.push_back(q); } }
bool Session::save(const std::string& slot) { if (!files.write || title) return false; const bool ok = files.write(slot, g.save()); saveT = 0; slots(); return ok; }
bool Session::load(const std::string& slot) {
	std::string t; if (!files.read || !files.read(slot, t)) { hud.toast("Dieser Spielstand ist nicht lesbar."); return false; } return loadText(t);
}
bool Session::loadText(const std::string& t) {
	std::string err; if (!Game::summary(t, err)) { hud.toast("Dieser Spielstand ist beschädigt."); return false; } std::vector<Player> was; was.swap(g.players); if (!g.load(t, &err)) { was.swap(g.players); hud.toast(err); return false; } /* ein kaputter Stand veraendert nichts, das Spiel geht weiter */ hero.shut(); std::string name; if (heroKnown(g.f, userId)) for (const Player& p : g.players) if (p.id == userId) name = cleanName(p.name, ""); enter(); if (!name.empty()) g.players[size_t(local)].name = o.name = name; title = false; g.intro = false; g.mod.rpg.settle(g, local); return true;
}
void Session::named() { if (!title && !o.name.empty() && net.role != Net::Guest && heroKnown(g.f, userId)) g.players[size_t(local)].name = o.name; }

// ------------------------------------------------------------------ Baukasten
bool Session::needsHero(const std::string& slot) const { // nur wo es die Seite gibt und Koerper und Kleider geladen sind; sonst beginnt das Spiel wie bisher
	if (!hud.isOut(Page::Hero) || !heroReady() || net.role != Net::Solo) return false; if (slot.empty()) return true; std::string t, info; return files.read && files.read(slot, t) && Game::summary(t, info) && !heroIn(t, userId);
}
void Session::studio(const std::string& slot) {
	toTitle(); oldSlot = slot; HeroDraft d; d.look = playerHero(0); if (!slot.empty() && !o.hero.empty()) { HeroLook l; if (readHero(o.hero, l)) d.look = l; } d.name = o.name == "Reisende" ? std::string() : cleanName(o.name, ""); if (const int b = g.doorIndex("weberei.balkon"); b >= 0) { g.doorWant[size_t(b)] = 0; g.doorOpen[size_t(b)] = 0; } /* sonst steht das Türblatt vor der Kamera; danach wird ohnehin neu geladen */ std::random_device rd; hero.open(!slot.empty(), d, uint32_t(rd())); if (d.name.empty() && hero.old) hero.now.name = hero.base.name = heroName(uint32_t(rd()), d.look.body[Shape8::Geschlecht]); hud.open(Page::Hero);
}
void Session::studioDone() { // hinter schwarzem Bild
	const HeroStudio::End how = hero.end; HeroDraft d = hero.now; const std::string slot = oldSlot; const bool old = hero.old; if (how == HeroStudio::End::Title || how == HeroStudio::End::None) { toTitle(); return; } if (how == HeroStudio::End::Later) d = {playerHero(0), {}, o.name}; clampHero(d.look); clampStart(d.start); d.name = cleanName(d.name, old ? "Reisende" : heroDefs()[size_t(hero.pick)].name);
	if (how == HeroStudio::End::Take) { o.hero = packHero(d.look); o.heroStart = packStart(d.start); o.name = d.name; saveOptions(); } if (!old) { newGame(&d); return; }
	std::string t; if (!files.read || !files.read(slot, t)) { toTitle(); hud.toast("Dieser Spielstand ist nicht lesbar."); return; } const std::string neu = heroPatch(t, userId, d.name, d.look, d.start); std::string info; if (!Game::summary(neu, info) || !loadText(neu)) { if (!loadText(t)) toTitle(); return; } // zur Not geht es ohne Held weiter, der Stand bleibt heil
	bool own = false; for (const char* k : kSlots) own |= slot == k; if (own && files.write) files.write(slot, neu); else save(kSlots[0]); slots(); // damit er nur einmal gefragt wird
}
void Session::saveOptions() { if (files.write) files.write("optionen", o.save()); }

HudInput Session::hudInput(const InputState& in, float dt) {
	HudInput h; h.pad = pad; h.touch = touch; h.cursor = in.cursor; h.cursorMoved = in.cursorMoved && !pad; h.typed = in.typed; const bool m = hud.modal(); int dx = 0, dy = 0; auto is = [&](const char* k) { return held.count(k) != 0; };
	if (is("Up") || is("Gamepad_DPad_Up") || in.left.y > .55f) dy = -1; if (is("Down") || is("Gamepad_DPad_Down") || in.left.y < -.55f) dy = 1; if (is("Left") || is("Gamepad_DPad_Left") || in.left.x < -.55f) dx = -1; if (is("Right") || is("Gamepad_DPad_Right") || in.left.x > .55f) dx = 1; if (in.typed.empty()) { if (down(Do::Forward) && !is("Up")) dy = -1; if (down(Do::Back) && !is("Down")) dy = 1; if (down(Do::Left) && !is("Left")) dx = -1; if (down(Do::Right) && !is("Right")) dx = 1; }
	if (dx != repX || dy != repY) { repX = dx; repY = dy; rep = .38f; h.dx = dx; h.dy = dy; } else if (dx || dy) { rep -= dt; if (rep <= 0) { rep += .085f; h.dx = dx; h.dy = dy; } }
	for (const std::string& k : in.press) { h.key = k; if (k == "MouseScrollUp") h.wheel += 1; if (k == "MouseScrollDown") h.wheel -= 1; if (k == "Enter" || k == "Gamepad_FaceButton_Bottom") h.ok = true; if (k == "LeftMouseButton" && m) h.click = true; if (k == "Gamepad_FaceButton_Right" || (k == "RightMouseButton" && m)) h.back = true; if (k == "BackSpace") h.erase = true; } h.held = is("LeftMouseButton");
	if (in.typed.empty() && (hit(in, Do::Jump) || (m && hit(in, Do::Use)))) h.ok = true; if (!m && !hud.build) h.ok = false; const bool scroll = m && h.wheel != 0;
	h.use = hit(in, Do::Use) || (hud.build && !m && std::find(in.press.begin(), in.press.end(), "LeftMouseButton") != in.press.end()); h.pause = hit(in, Do::Pause) || (m && std::find(in.press.begin(), in.press.end(), "Escape") != in.press.end()); h.journal = hit(in, Do::Journal) && in.typed.empty(); h.map = hit(in, Do::Map) && in.typed.empty(); h.bag = hit(in, Do::Bag) && in.typed.empty(); h.build = hit(in, Do::Build); h.compass = hit(in, Do::Compass); h.next = hit(in, Do::PowerNext) && !scroll; h.prev = hit(in, Do::PowerPrev) && !scroll; h.rotate = hit(in, Do::Rotate); h.undo = hit(in, Do::Undo); h.remove = hit(in, Do::Remove); h.tint = hit(in, Do::Glide);
	if (m) { static const char* const nav[] = {"Up", "Down", "Left", "Right", "Gamepad_DPad_Up", "Gamepad_DPad_Down", "Gamepad_DPad_Left", "Gamepad_DPad_Right"}; for (const char* k : nav) if (h.key == k) h.journal = h.map = h.bag = h.build = h.compass = h.next = h.prev = h.undo = h.remove = false; } // Wer blaettert, schliesst nicht
	if (hud.build) { if (hud.annexView() && h.wheel != 0) h.next = h.prev = false; h.ok = hit(in, Do::Cast) && !pad; if (pad) { h.dx = h.dy = 0; } } return h;
}
void Session::apply(const Order& ord) { if (net.role != Net::Guest) { g.order(local, ord); return; } Player& P = g.players[size_t(local)]; net.order(ord); // was man an sich selbst sieht, wartet nicht auf die Leitung
	if (ord.k == Ord::Use && ord.s.rfind("portal.", 0) == 0) for (size_t i = 0; i < portals().size(); ++i) if (const PortalDef& p = portals()[i]; ord.s.substr(7) == p.id && portalBuilt(int(i)) && regionOpen(g.f, p.region)) { g.fern.vorab = fernAt(p.to); g.fern.vorabT = 0; } // der Gastgeber bringt uns hinueber, den Ort bauen wir selbst
	if (ord.k == Ord::Use) { P.emote = 1; if (ord.s.rfind("sitz.", 0) == 0) g.sitDown(local, ord.s); std::vector<Interact> buf; const Interact* b = g.best(local, buf); if (b && b->id == ord.s && b->hold && b->enabled) { P.holdUse = true; P.holdId = ord.s; } } if (ord.k == Ord::Release) { P.holdUse = false; P.holdId.clear(); } if (ord.k == Ord::Select && (P.cast.st == Cast::Idle || P.cast.st == Cast::Recover)) P.cast.sel = Power(ord.n); }
void Session::requests() {
	std::vector<HostReq> r; r.swap(hud.req); for (const HostReq& q : r) switch (q.k) {
	case HostReq::New: after = 1; break; case HostReq::Load: after = 2; afterSlot = q.s; break; case HostReq::ToTitle: after = 3; if (!title && hud.net.role != 2) save("auto"); break;
	case HostReq::Save: hud.toast(save(q.s) ? "Gespeichert." : "Speichern hat nicht geklappt. Ist die Festplatte voll?"); break;
	case HostReq::Options: saveOptions(); break; case HostReq::Leave: net.leave(*this); break; case HostReq::Join: if (!title) { save("auto"); const std::string a = hud.address; toTitle(); hud.open(Page::Coop); hud.address = a; } hud.net.busy = true; sys.push_back(q); break;
	case HostReq::Quit: if (!title && hud.net.role != 2) save("auto"); if (net.role != Net::Solo) net.leave(*this); saveOptions(); sys.push_back(q); break; default: sys.push_back(q); break; }
	if (after && fade >= 1) { const int a = after; after = 0; if (a == 1) { if (needsHero({})) studio(); else newGame(); } else if (a == 2) { if (needsHero(afterSlot)) studio(afterSlot); else load(afterSlot); } else if (a == 4) studioDone(); else if (net.role == Net::Guest) net.leave(*this); else toTitle(); }
}

// Ziel festhalten, wechseln, loslassen. Wahr, solange eines gehalten wird
bool Session::aimAt(const InputState& in, float dt, bool free, LockView& foe) {
	Player& P = g.players[size_t(local)]; const V3 eye = s.cam.out.p, look = s.cam.aimDir(); lockRest = std::max(0.f, lockRest - dt); flick = flick * std::exp(-9.f * dt) + in.mouse.x * o.sens; const float sx = in.right.x; if (std::fabs(sx) < .4f) lockFree = true;
	auto say = [&](const char* id, float vol, float pitch) { Cue c; c.id = id; c.vol = vol; c.pitch = pitch; c.flat = true; said.push_back(c); };
	if (hud.build || hud.telescope || title || g.introLocks()) { P.lock = {}; return false; }
	if (free && hit(in, Do::Lock)) { if (P.lock.on()) { P.lock = {}; say("loslassen", .22f, 1.5f); } else { P.lock = lockPick(g, local, eye, look); if (P.lock.on()) say("faden.fest", .34f, 1.6f); else s.cam.recenter(); } flick = 0; lockRest = .25f; lockFree = false; }
	if (!lockTick(g, local, dt, eye, look)) return false;
	if (free && lockRest <= 0) { const int side = std::fabs(flick) > 80 ? (flick > 0 ? 1 : -1) : lockFree && std::fabs(sx) > .7f ? (sx > 0 ? 1 : -1) : 0; if (side) { flick = 0; lockRest = .25f; lockFree = false; if (const Lock q = lockPick(g, local, eye, look, side); q.on()) { P.lock = q; say("faden.fest", .26f, 1.9f); } } }
	return lockView(g, P.lock, foe);
}

void Session::frame(float dt, const InputState& in, float w, float h) {
	dt = clampf(dt, 1e-4f, .1f); if (in.lost) { held.clear(); late.clear(); } for (const std::string& k : late) held.erase(k); late.clear(); for (const std::string& k : in.press) { held.insert(k); pad = k.rfind(kPad, 0) == 0; } for (const std::string& k : in.release) if (std::find(in.press.begin(), in.press.end(), k) != in.press.end()) late.push_back(k); else held.erase(k); // ein kurzer Tipp gilt ein Bild lang
	 for (const char* k : {"MouseScrollUp", "MouseScrollDown"}) held.erase(k); if (in.touch) { touch = true; pad = false; } else { const bool stick = len(in.left) > .4f || len(in.right) > .4f; if (stick) pad = true; else if (len(in.mouse) > 2 || in.cursorMoved) pad = false; if (stick || !in.press.empty() || len(in.mouse) > 2 || in.cursorMoved) touch = false; }
	g.ich = local; Player& P = g.players[size_t(local)]; HudInput hi = hudInput(in, dt); const bool was = hud.modal(), talking = hud.lines() > 0, buildWas = hud.build; if (g.introLocks() && !in.press.empty() && !was) { apply({Ord::Skip, "", 0, {}, 0}); hi = HudInput{}; hi.pad = pad; }
	const bool reist = !title && g.fernReist(local); if (reist && !g.fernDa(P.m.p)) fade = 1; wegT = reist ? wegT + dt : 0; fade = clampf(fade + (after || reist ? 4.5f : -2.2f) * dt, 0, 1); hud.tick(g, s, o, local, hi, dt, w, h); if (fade > .001f) { hud.ui.rect(0, 0, w, h, srgb(0x07090c, fade)); if (wegT > .8f && g.fern.wird != Fern::Kein) { const float x = w * .5f - 110, y = h * .56f, a = smooth(.8f, 1.2f, wegT); hud.ui.rect(x, y, 220, 2, srgb(0x3a4250, a)); hud.ui.rect(x, y, 220 * g.fern.fortschritt(), 2, srgb(0xd9d2c0, a)); hud.ui.text("Der Weg spannt sich", w * .5f, y - 30, 16, srgb(0xd9d2c0, a), 1); } } /* dauert es laenger, laeuft ein Faden mit */ requests(); if (hero.on) { hero.tick(dt, o.reduced); if (hud.page != Page::Hero && !after) { hero.shut(); g.hour = 18.4f; } else if (hero.end != HeroStudio::End::None && !after) after = 4; } Player& Q = g.players[size_t(local)]; (void)P;
	std::vector<Order> ord; ord.swap(hud.orders); for (const Order& q : ord) apply(q); s.ghost = hud.build ? hud.ghost : Ghost{};
	const bool free = !hud.modal() && !was && !g.introLocks() && !title && !after, build = hud.build, tele = hud.telescope;
	// Handlung und Kraft
	if (free && !build && !buildWas && !talking && !tele && hit(in, Do::Use) && !hud.useId.empty()) apply({Ord::Use, hud.useId, hud.useId == "bespannung.weben" ? -1 : 0, {}, 0}); if (Q.holdUse && (!down(Do::Use) || !free)) apply({Ord::Release, "", 0, {}, 0});
	if (free && !build && !tele && !(pad && down(Do::Block)) && (hit(in, Do::PowerNext) || hit(in, Do::PowerPrev))) { const int n = int(Power::Count); int k = int(Q.cast.sel); const int st = hit(in, Do::PowerNext) ? 1 : n - 1; do k = (k + st) % n; while (!g.hasPower(local, Power(k))); apply({Ord::Select, "", k, {}, 0}); }
	// Blick
	LockView foe; const bool lock = aimAt(in, dt, free, foe); { const Lock& L = g.players[size_t(local)].lock; Foe t; t.kind = L.kind; t.id = L.id; hud.feed.lock = lock ? t.key() : 0; hud.feed.part = L.part; }
	CamInput ci; ci.title = title; CamState still; if (hero.on) { still = hero.view(w, h); ci.fixed = &still; const float want = studioLight(hero.light).hour; g.hour = o.reduced || fade > .95f ? want : damp(g.hour, want, 2.6f, dt); g.wet = .15f; } s.studio = hero.on ? &hero : nullptr; ci.build = hud.annexView(); ci.talk = title ? -1 : hud.partner(g, local); ci.frage = ci.talk >= 0 && hud.page == Page::Talk; ci.telescope = tele; ci.eye = hud.eyeView(); if (ci.eye && s.ghost.on) annexEye(g, s.ghost, ci.eye, ci.eyeAt, ci.eyeTo); else ci.eye = 0; if (free) { const float slow = tele ? .22f : 1.f, sg = o.invertY ? -1.f : 1.f; auto curve = [](float x) { return x * std::fabs(x); }; ci.yaw = (in.mouse.x * .0021f + curve(in.right.x) * 2.9f * dt) * o.sens * slow; ci.pitch = (in.mouse.y * .0021f + curve(in.right.y) * 2.1f * dt) * o.sens * slow * sg; ci.zoom = (float(down(Do::ZoomOut)) - float(down(Do::ZoomIn))) * dt * .8f * (tele ? -1.f : 1.f); if (ci.build || tele) for (const std::string& k : in.press) ci.zoom += (k == "MouseScrollDown" ? .06f : k == "MouseScrollUp" ? -.06f : 0.f) * (tele ? -1.f : 1.f); if (pad && ci.build) ci.zoom += (float(down(Do::Dive)) - float(down(Do::Sprint))) * dt * .7f; if (pad && tele) ci.zoom += in.left.y * dt * .7f; } if (lock) ci.yaw = 0; // seitlich heisst jetzt: anderes Ziel
	// Bewegung
	V2 st = in.left; if (len(st) < .16f) st = {}; st.x += float(down(Do::Right)) - float(down(Do::Left)); st.y += float(down(Do::Forward)) - float(down(Do::Back)); if (len(st) > 1) st = st * (1.f / len(st)); if (!free) st = {}; if (hit(in, Do::Sprint)) sprintOn = !sprintOn; if (len(st) < .1f) sprintOn = false;
	if (ci.build) { if (!ci.eye) ci.pan = st; st = {}; } if (tele) st = {}; MoveInput mi; mi.stick = st; mi.wish = rot(qYaw(s.cam.yaw), V3{st.y, st.x, 0}); mi.look = s.cam.aimDir(); const bool act = free && !ci.build && !tele; mi.sprint = act && (o.toggleSprint || pad ? sprintOn : down(Do::Sprint)); mi.walk = act && down(Do::Walk); mi.jump = act && hit(in, Do::Jump); mi.jumpHeld = act && down(Do::Jump); mi.glide = act && !build && hit(in, Do::Glide); mi.drop = act && hit(in, Do::Drop); mi.dive = act && down(Do::Dive); if (lock && !mi.sprint) mi.face = norm(flat(foe.p - Q.m.p), yawDir(Q.m.yaw)); if (mi.jump) quietT = 0;
	const bool fight = act && !build && Q.fight.down <= 0; const bool bare = !g.armed(local) && g.hasPower(local, Q.cast.sel); /* ohne Waffe wirkt die Hiebtaste die Kraft */ fk = {}; fk.block = fight && down(Do::Block); fk.heavyHeld = fight && down(Do::Heavy); fk.heavy = fight && hit(in, Do::Heavy); const bool hieb = fight && hit(in, Do::Strike); strikeOn = hieb || (strikeOn && fight && down(Do::Strike)); const bool taste = strikeOn; /* was in einem Menue gedrueckt wurde, schlaegt danach nicht zu */ strikeHeld = taste && !bare; strikePress = hieb && !bare; fk.skill = !fight ? 0 : hit(in, Do::Skill1) ? 1 : hit(in, Do::Skill2) ? 2 : hit(in, Do::Wave) ? 3 : 0; if (pad && fk.block && (strikePress || fk.heavy || hit(in, Do::Cast))) { fk.skill = strikePress ? 1 : fk.heavy ? 2 : 3; strikePress = fk.heavy = false; } /* am Pad: Block halten und schlagen, schwer schlagen oder wirken */ if (fight && !Q.fight.busy() && (hit(in, Do::Swap) || (pad && fk.block && hit(in, Do::PowerNext)))) apply({Ord::Mod, "tasche.hand", 0, {}, 0}); mi.dash = fight && hit(in, Do::Dash) && (Q.m.grounded() || Q.m.mode == Move::Air);
	{ // Lichtkrug: halten zeigt die Bahn, loslassen wirft, ein Hieb bricht ab
		const bool dn = fight && down(Do::Toss); if (dn && !tossWas) { const char* no = g.tossWhy(local); tossArm = !no; if (no && *no) hud.toast(no); } if (!fight || hieb) { if (tossArm) strikePress = false; tossArm = false; } tossGo = tossArm && !dn && tossWas; if (!dn) tossArm = false; tossWas = dn; Q.toss.aim = tossArm && g.tossWhy(local) == nullptr; }
	castHeld = act && !build && !tossArm && !(pad && fk.block) && !Q.fight.busy() && Q.fight.charge < .1f && (down(Do::Cast) || (bare && taste && !tossWas)); const bool castDown = castHeld && !castWas; castWas = castHeld; castPress = castDown;
	frageT = hud.page == Page::Talk ? frageT + dt : 0; if (paused()) { s.cues.clear(); return; } // Die Welt haelt an, das Bild bleibt stehen
	s.chat = !title && hud.lines() > 0; // solange der Text offen steht, tritt die Musik zurueck
	// Spiel
	Q.guide = o.guide;
	Q.in = mi; move = mi; Q.eye = s.cam.out.p; Q.aim = lock ? norm(foe.aim - Q.eye, s.cam.aimDir()) : s.cam.aimDir(); if (tossGo) { const V3 at = g.tossTarget(local); if (net.role != Net::Guest) g.order(local, {Ord::Toss, "", 0, at, 0}); else if (g.toss(local, at)) net.order({Ord::Toss, "", 0, at, 0}); tossGo = false; } for (Player& q : g.players) if (q.ready) q.m.events.clear(); std::vector<GameEvent> early; early.swap(g.events); net.before(*this, dt); if (net.role == Net::Guest && !net.ready) { g.events.clear(); } if (castHeld || castDown || Q.cast.st != Cast::Idle || Q.cast.swinging) g.castInput(local, castDown, castHeld, dt); if (net.role != Net::Guest) g.peaceful = o.peaceful; if (!title) { fk.light = strikePress; fk.lightHeld = strikeHeld; g.fightKeys(local, fk, dt); } const size_t own = g.events.size(); if (title) { const double hr = g.hour; g.tick(dt); g.hour = float(hr); } else g.tick(dt); if (net.role == Net::Guest) g.events.resize(own); /* Weltereignisse meldet der Gastgeber */ g.events.insert(g.events.begin(), early.begin(), early.end());
	bool mile = false; for (const GameEvent& e : g.events) { if (e.kind == EvKind::Sound && e.a.size() == 7 && e.a.rfind("glocke", 0) == 0) g.ringBell(e.a[6] - '1'); if (!title) hud.event(g, e, local); mile |= e.kind == EvKind::Step || e.kind == EvKind::Upgrade; } s.tick(g, local, dt, ci, o); s.cues.insert(s.cues.end(), said.begin(), said.end()); said.clear(); if (!title) for (const Cue& c : s.cues) hud.cue(c, s); net.after(*this, dt); g.events.clear();
	if (!title && hud.net.role != 2) { saveT += dt; playT += dt; quietT += dt; if (mile && saveT > 20) saveT = std::max(saveT, 176.f); if (saveT > 180 && Q.m.grounded() && quietT > .5f && !g.intro) save("auto"); }
}

} // namespace aether
