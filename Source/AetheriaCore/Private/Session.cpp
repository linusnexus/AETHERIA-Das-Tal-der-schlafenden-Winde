#include "Aether/Session.h"
#include "Aether/Layout.h"
#include <cstdio>
#include <random>

namespace aether {
using namespace layout;

const char* const Session::kSlots[4] = {"auto", "platz1", "platz2", "platz3"};
static const std::string kPad = "Gamepad_";
bool Session::down(Do d) const { const Binding& b = o.bind(d); return (!b.a.empty() && held.count(b.a)) || (!b.b.empty() && held.count(b.b)) || (!b.pad.empty() && held.count(b.pad)); }
bool Session::hit(const InputState& in, Do d) const { const Binding& b = o.bind(d); for (const std::string& k : in.press) if (k == b.a || k == b.b || k == b.pad) return !k.empty(); return false; }

void Session::start(bool withAO, const Game* world) { if (world) g = *world; else g.init(withAO); blank = g.save(); s.init(g); std::string t; if (files.read && files.read("optionen", t)) o.load(t); if (o.netId.empty()) { std::random_device rd; char b[24]; std::snprintf(b, sizeof b, "%08x%08x", unsigned(rd()), unsigned(rd())); o.netId = b; saveOptions(); } slots(); toTitle(); }
void Session::enter() { // Figuren und Darstellung auf den neuen Stand setzen
	for (Player& p : g.players) { p.used = p.ready = false; } local = g.addPlayer(userId, userName); Player& P = g.players[size_t(local)]; P.ready = true; P.in = {}; P.holdUse = false; g.events.clear(); P.m.events.clear(); fresh(); net.restarted(*this);
}
void Session::fresh() { Player& P = g.players[size_t(local)]; s = Show{}; s.init(g); s.cam.reset(P.m); s.cam.yaw = P.m.yaw; const bool c = hud.compass; const NetInfo n = hud.net; const int pk = hud.pick; const uint32_t out = hud.outside; hud = Hud{}; hud.compass = c; hud.net = n; hud.pick = pk; hud.outside = out; slots(); ++epoch; saveT = playT = 0; castWas = castHeld = sprintOn = strikeOn = heavyOn = strikeHeld = false; skillOn = 0; P.lock = {}; P.fin = {}; flick = lockRest = 0;
}
void Session::enterGuest(int index, V3 at, float yaw) { // leere Welt, eigener Platz; der Stand folgt
	g.load(blank); g.players.clear(); for (int i = 0; i <= index; ++i) { Player p; p.used = p.ready = i == index; g.players.push_back(std::move(p)); } local = index; g.authority = false; g.fauna.clear(); g.intro = false; Player& P = g.players[size_t(index)]; P.name = o.name; P.m.teleport(at, yaw); g.events.clear();
}
void Session::welcomed() { fresh(); title = false; fade = 1; after = 0; }
void Session::toTitle() { if (net.role == Net::Guest && net.ready) { net.leave(*this); return; } /* leave ruft toTitle danach selbst auf */ if (net.role != Net::Solo) net.leave(*this); g.authority = true; g.load(blank); g.players.clear(); enter(); title = true; g.hour = 7.4f; g.wet = .6f; g.intro = false; hud.open(Page::Title); hud.net = {}; }
void Session::newGame() { g.load(blank); g.players.clear(); enter(); title = false; g.intro = true; g.introT = 0; g.wet = 1; }
void Session::slots() { static const char* nm[4] = {"Automatisch gesichert", "Platz 1", "Platz 2", "Platz 3"}; hud.saves.clear(); for (int i = 0; i < 4; ++i) { SaveInfo q; q.slot = kSlots[i]; q.name = nm[i]; std::string t; if (files.read && files.read(q.slot, t) && !t.empty()) { q.used = true; q.ok = Game::summary(t, q.text); } hud.saves.push_back(q); } }
bool Session::save(const std::string& slot) { if (!files.write || title) return false; const bool ok = files.write(slot, g.save()); saveT = 0; slots(); return ok; }
bool Session::load(const std::string& slot) {
	std::string t, err; if (!files.read || !files.read(slot, t)) { hud.toast("Dieser Spielstand ist nicht lesbar."); return false; } if (!Game::summary(t, err)) { hud.toast("Dieser Spielstand ist beschädigt."); return false; } g.players.clear(); if (!g.load(t, &err)) { hud.toast(err); if (g.players.empty()) enter(); return false; } enter(); title = false; g.intro = false; return true;
}
void Session::saveOptions() { if (files.write) files.write("optionen", o.save()); }

// LT ist am Controller Umschalttaste: Solange sie gehalten wird, heisst eine dort belegte Taste Gamepad_LT_... Losgelassen wird unter dem Namen, unter dem gedrueckt wurde.
void Session::layer(InputState& in) {
	static const std::string lt = "Gamepad_LeftTrigger"; if (in.lost) { shift = false; as.clear(); late.clear(); } for (const std::string& k : in.press) shift |= k == lt; const bool on = shift && (!hud.modal() || hud.capture);
	if (on) for (std::string& k : in.press) if (k != lt && k.rfind(kPad, 0) == 0) { const std::string q = kPadLayer + k.substr(kPad.size()); if (hud.capture || o.layered(q)) { as[k] = q; k = q; } }
	for (std::string& k : in.release) { if (k == lt) shift = false; if (const auto i = as.find(k); i != as.end()) { const std::string q = i->second; as.erase(i); k = q; } }
	if (hud.capture) in.press.erase(std::remove(in.press.begin(), in.press.end(), lt), in.press.end()); // beim Belegen wartet die Umschalttaste auf ihre zweite Taste
}
// Ziel festhalten, wechseln, loslassen. Wahr, solange eines gehalten wird
bool Session::aimAt(const InputState& in, float dt, bool free, FoeView& foe) {
	Player& P = g.players[size_t(local)]; const V3 eye = s.cam.out.p, look = s.cam.aimDir(); lockRest = std::max(0.f, lockRest - dt); flick = flick * std::exp(-9.f * dt) + in.mouse.x * o.sens; const float sx = in.right.x; if (std::fabs(sx) < .4f) lockFree = true;
	if (hud.build || hud.telescope || title || g.introLocks()) { P.lock = {}; return false; }
	if (free && hit(in, Do::Lock)) { if (P.lock.on()) { P.lock = {}; said.push_back({"loslassen", {}, .22f, 1.5f, true}); } else { P.lock = g.pickFoe(local, eye, look); P.lockLost = 0; if (P.lock.on()) said.push_back({"faden.fest", {}, .34f, 1.6f, true}); else s.cam.recenter(); } flick = 0; lockRest = .25f; lockFree = false; }
	if (!g.lockTick(local, dt, eye, look)) return false;
	if (free && lockRest <= 0) { const int side = std::fabs(flick) > 80 ? (flick > 0 ? 1 : -1) : lockFree && std::fabs(sx) > .7f ? (sx > 0 ? 1 : -1) : 0; if (side) { flick = 0; lockRest = .25f; lockFree = false; if (const FoeRef q = g.pickFoe(local, eye, look, side); q.on()) { P.lock = q; P.lockLost = 0; said.push_back({"faden.fest", {}, .26f, 1.9f, true}); } } }
	return g.foe(P.lock, foe);
}

HudInput Session::hudInput(const InputState& in, float dt) {
	HudInput h; h.pad = pad; h.cursor = in.cursor; h.cursorMoved = in.cursorMoved && !pad; h.typed = in.typed; const bool m = hud.modal(); int dx = 0, dy = 0; auto is = [&](const char* k) { return held.count(k) != 0; };
	if (is("Up") || is("Gamepad_DPad_Up") || in.left.y > .55f) dy = -1; if (is("Down") || is("Gamepad_DPad_Down") || in.left.y < -.55f) dy = 1; if (is("Left") || is("Gamepad_DPad_Left") || in.left.x < -.55f) dx = -1; if (is("Right") || is("Gamepad_DPad_Right") || in.left.x > .55f) dx = 1; if (in.typed.empty()) { if (down(Do::Forward) && !is("Up")) dy = -1; if (down(Do::Back) && !is("Down")) dy = 1; if (down(Do::Left) && !is("Left")) dx = -1; if (down(Do::Right) && !is("Right")) dx = 1; }
	if (dx != repX || dy != repY) { repX = dx; repY = dy; rep = .38f; h.dx = dx; h.dy = dy; } else if (dx || dy) { rep -= dt; if (rep <= 0) { rep += .085f; h.dx = dx; h.dy = dy; } }
	for (const std::string& k : in.press) { h.key = k; if (k == "MouseScrollUp") h.wheel += 1; if (k == "MouseScrollDown") h.wheel -= 1; if (k == "Enter" || k == "Gamepad_FaceButton_Bottom") h.ok = true; if (k == "LeftMouseButton" && m) h.click = true; if (k == "Gamepad_FaceButton_Right" || (k == "RightMouseButton" && m)) h.back = true; if (k == "BackSpace") h.erase = true; } h.held = is("LeftMouseButton");
	if (in.typed.empty() && (hit(in, Do::Jump) || (m && hit(in, Do::Use)))) h.ok = true; if (!m && !hud.build) h.ok = false; const bool scroll = m && h.wheel != 0;
	h.use = hit(in, Do::Use); h.pause = hit(in, Do::Pause) || (m && std::find(in.press.begin(), in.press.end(), "Escape") != in.press.end()); h.journal = hit(in, Do::Journal) && in.typed.empty(); h.build = hit(in, Do::Build); h.compass = hit(in, Do::Compass); h.next = hit(in, Do::PowerNext) && !scroll; h.prev = hit(in, Do::PowerPrev) && !scroll; h.map = hit(in, Do::Map) && in.typed.empty(); h.bag = hit(in, Do::Bag) && in.typed.empty(); h.rotate = hit(in, Do::Rotate); h.undo = hit(in, Do::Undo); h.remove = hit(in, Do::Remove); h.tint = hit(in, Do::Glide);
	if (m) { static const char* const nav[] = {"Up", "Down", "Left", "Right", "Gamepad_DPad_Up", "Gamepad_DPad_Down", "Gamepad_DPad_Left", "Gamepad_DPad_Right"}; for (const char* k : nav) if (h.key == k) h.journal = h.build = h.compass = h.next = h.prev = h.undo = h.remove = h.map = h.bag = false; for (const std::string& k : in.press) { h.next |= k == "Gamepad_RightShoulder"; h.prev |= k == "Q" || k == "Gamepad_LeftShoulder"; } } // Wer blaettert, schliesst nicht
	if (hud.build) { if (hud.annexView() && h.wheel != 0) h.next = h.prev = false; h.ok = (hit(in, Do::Cast) || std::find(in.press.begin(), in.press.end(), "LeftMouseButton") != in.press.end()) && !pad; if (pad) { h.dx = h.dy = 0; } } return h;
}
void Session::apply(const Order& ord) { if (net.role != Net::Guest) { g.order(local, ord); return; } Player& P = g.players[size_t(local)]; net.order(ord); // was man an sich selbst sieht, wartet nicht auf die Leitung
	if (ord.k == Ord::Use) { P.emote = 1; if (ord.s.rfind("sitz.", 0) == 0) g.sitDown(local, ord.s); std::vector<Interact> buf; const Interact* b = g.best(local, buf); if (b && b->id == ord.s && b->hold && b->enabled) { P.holdUse = true; P.holdId = ord.s; } } if (ord.k == Ord::Release) { P.holdUse = false; P.holdId.clear(); } if (ord.k == Ord::Select && (P.cast.st == Cast::Idle || P.cast.st == Cast::Recover)) P.cast.sel = Power(ord.n); }
void Session::requests() {
	std::vector<HostReq> r; r.swap(hud.req); for (const HostReq& q : r) switch (q.k) {
	case HostReq::New: after = 1; break; case HostReq::Load: after = 2; afterSlot = q.s; break; case HostReq::ToTitle: after = 3; if (!title && hud.net.role != 2) save("auto"); break;
	case HostReq::Save: hud.toast(save(q.s) ? "Gespeichert." : "Speichern hat nicht geklappt. Ist die Festplatte voll?"); break;
	case HostReq::Options: saveOptions(); break; case HostReq::Leave: net.leave(*this); break; case HostReq::Join: if (!title) { save("auto"); const std::string a = hud.address; toTitle(); hud.open(Page::Coop); hud.address = a; } hud.net.busy = true; sys.push_back(q); break;
	case HostReq::Quit: if (!title && hud.net.role != 2) save("auto"); if (net.role != Net::Solo) net.leave(*this); saveOptions(); sys.push_back(q); break; default: sys.push_back(q); break; }
	if (after && fade >= 1) { const int a = after; after = 0; if (a == 1) newGame(); else if (a == 2) load(afterSlot); else if (net.role == Net::Guest) net.leave(*this); else toTitle(); }
}

void Session::frame(float dt, const InputState& raw, float w, float h) {
	dt = clampf(dt, 1e-4f, .1f); InputState in = raw; layer(in); if (in.lost) held.clear(); for (const std::string& k : late) held.erase(k); late.clear();
	for (const std::string& k : in.press) { held.insert(k); pad = k.rfind(kPad, 0) == 0; } for (const std::string& k : in.release) if (std::find(in.press.begin(), in.press.end(), k) != in.press.end()) late.push_back(k); else held.erase(k); // ein kurzer Tipp gilt ein Bild lang
	for (const char* k : {"MouseScrollUp", "MouseScrollDown"}) held.erase(k); if (in.touch) { touch = pad = true; } else { const bool stick = len(in.left) > .4f || len(in.right) > .4f; if (stick) pad = true; else if (len(in.mouse) > 2 || in.cursorMoved) pad = false; if (stick || !in.press.empty() || len(in.mouse) > 2 || in.cursorMoved) touch = false; }
	Player& P = g.players[size_t(local)]; HudInput hi = hudInput(in, dt); const bool was = hud.modal(), talking = hud.lines() > 0, buildWas = hud.build; if (g.introLocks() && !in.press.empty() && !was) { apply({Ord::Skip, "", 0, {}, 0}); hi = HudInput{}; hi.pad = pad; }
	fade = clampf(fade + (after ? 4.5f : -2.2f) * dt, 0, 1); hud.tick(g, s, o, local, hi, dt, w, h); if (fade > .001f) hud.ui.rect(0, 0, w, h, srgb(0x07090c, fade)); requests(); Player& Q = g.players[size_t(local)]; (void)P;
	std::vector<Order> ord; ord.swap(hud.orders); for (const Order& q : ord) apply(q); s.ghost = hud.build ? hud.ghost : Ghost{};
	const bool free = !hud.modal() && !was && !g.introLocks() && !title && !after, build = hud.build, tele = hud.telescope;
	// Handlung und Kraft
	if (free && !build && !buildWas && !talking && !tele && hit(in, Do::Use) && !hud.useId.empty()) apply({Ord::Use, hud.useId, hud.useId == "bespannung.weben" ? -1 : 0, {}, 0}); if (Q.holdUse && (!down(Do::Use) || !free)) apply({Ord::Release, "", 0, {}, 0});
	if (free && !build && !tele && (hit(in, Do::PowerNext) || hit(in, Do::PowerPrev))) { const int n = int(Power::Count); int k = int(Q.cast.sel); const int st = hit(in, Do::PowerNext) ? 1 : n - 1; do k = (k + st) % n; while (!g.hasPower(local, Power(k))); apply({Ord::Select, "", k, {}, 0}); }
	// Blick
	FoeView foe; const bool lock = aimAt(in, dt, free, foe); CamInput ci; ci.shot = hud.shot; ci.title = title; ci.build = hud.annexView(); ci.telescope = tele; ci.eye = hud.eyeView(); if (ci.eye && s.ghost.on) annexEye(g, s.ghost, ci.eye, ci.eyeAt, ci.eyeTo); else ci.eye = 0; if (free) { const float fk = tele ? .22f : 1.f, sg = o.invertY ? -1.f : 1.f; auto curve = [](float x) { return x * std::fabs(x); }; ci.yaw = (in.mouse.x * .0021f + curve(in.right.x) * 2.9f * dt) * o.sens * fk; ci.pitch = (in.mouse.y * .0021f + curve(in.right.y) * 2.1f * dt) * o.sens * fk * sg; ci.zoom = (float(down(Do::ZoomOut)) - float(down(Do::ZoomIn))) * dt * .8f * (tele ? -1.f : 1.f); if (ci.build || tele) for (const std::string& k : in.press) ci.zoom += (k == "MouseScrollDown" ? .06f : k == "MouseScrollUp" ? -.06f : 0.f) * (tele ? -1.f : 1.f); if (pad && ci.build) ci.zoom += (float(down(Do::Dive)) - float(down(Do::Sprint))) * dt * .7f; if (pad && tele) ci.zoom += in.left.y * dt * .7f; if (lock) ci.yaw = 0; }
	// Bewegung
	V2 st = in.left; if (len(st) < .16f) st = {}; st.x += float(down(Do::Right)) - float(down(Do::Left)); st.y += float(down(Do::Forward)) - float(down(Do::Back)); if (len(st) > 1) st = st * (1.f / len(st)); if (!free) st = {}; if (hit(in, Do::Sprint)) sprintOn = !sprintOn; if (len(st) < .1f) sprintOn = false;
	if (ci.build) { if (!ci.eye) ci.pan = st; st = {}; } if (tele) st = {}; MoveInput mi; mi.stick = st; mi.wish = rot(qYaw(s.cam.yaw), V3{st.y, st.x, 0}); mi.look = s.cam.aimDir(); const bool act = free && !ci.build && !tele; mi.sprint = act && (o.toggleSprint || pad ? sprintOn : down(Do::Sprint)); mi.walk = act && down(Do::Walk); mi.jump = act && hit(in, Do::Jump); mi.jumpHeld = act && down(Do::Jump); mi.glide = act && !build && hit(in, Do::Glide); mi.drop = act && hit(in, Do::Drop); mi.dive = act && down(Do::Dive); if (mi.jump) quietT = 0; if (lock && !mi.sprint) mi.face = norm(flat(foe.p - Q.m.p), yawDir(Q.m.yaw));
	const bool fight = act && !build && Q.fight.down <= 0; auto hold = [&](Do d, bool& on) { const bool tap = fight && hit(in, d); on = tap || (on && fight && down(d)); return tap; }; /* Was in einem Menue gedrueckt wurde, schlaegt danach nicht zu */ strikePress = hold(Do::Strike, strikeOn); strikeHeld = strikeOn; wavePress = fight && hit(in, Do::Wave); FightIn fi; fi.strike = strikePress; fi.strikeHeld = strikeOn; fi.heavy = hold(Do::Heavy, heavyOn); fi.heavyHeld = heavyOn; fi.block = fight && hit(in, Do::Block); fi.blockHeld = fight && down(Do::Block); fi.wave = wavePress; fi.potion = fight && hit(in, Do::Potion); fi.swap = fight && hit(in, Do::Swap); for (int i = 0; i < 4; ++i) { bool on = skillOn >> i & 1; if (hold(Do(int(Do::Skill1) + i), on)) fi.skill = int8_t(i); skillOn = uint8_t((skillOn & ~(1 << i)) | (on ? 1 << i : 0)); } fi.skillHeld = skillOn; mi.dash = fight && hit(in, Do::Dash) && (Q.m.grounded() || Q.m.mode == Move::Air);
	{ // Lichtkrug: halten zeigt die Bahn, loslassen wirft, ein Hieb bricht ab
		const bool dn = fight && down(Do::Toss); if (dn && !tossWas) { const char* no = g.tossWhy(local); tossArm = !no; if (no && *no) hud.toast(no); } if (!fight || strikePress || fi.heavy || fi.block) { if (tossArm) { strikePress = strikeOn = heavyOn = false; fi = FightIn{}; } tossArm = false; } tossGo = tossArm && !dn && tossWas; if (!dn) tossArm = false; tossWas = dn; Q.toss.aim = tossArm && g.tossWhy(local) == nullptr; }
	castHeld = act && !build && !tossArm && !Q.fight.busy() && Q.fight.charge < .1f && down(Do::Cast); const bool castDown = castHeld && !castWas; castWas = castHeld; castPress = castDown;
	if (paused()) { s.cues.clear(); return; } // Die Welt haelt an, das Bild bleibt stehen
	// Spiel
	Q.in = mi; move = mi; Q.fin = fi; Q.eye = s.cam.out.p; Q.aim = lock ? norm(foe.aim - Q.eye, s.cam.aimDir()) : s.cam.aimDir(); if (tossGo) { const V3 at = g.tossTarget(local); if (net.role != Net::Guest) g.order(local, {Ord::Toss, "", 0, at, 0}); else if (g.toss(local, at)) net.order({Ord::Toss, "", 0, at, 0}); tossGo = false; } for (Player& q : g.players) if (q.ready) q.m.events.clear(); std::vector<GameEvent> early; early.swap(g.events); net.before(*this, dt); if (net.role == Net::Guest && !net.ready) { g.events.clear(); } if (castHeld || castDown || Q.cast.st != Cast::Idle || Q.cast.swinging) g.castInput(local, castDown, castHeld, dt); if (net.role != Net::Guest) g.peaceful = o.peaceful; if (still()) { std::vector<GameEvent> now; now.swap(g.events); g.events = std::move(early); g.events.insert(g.events.end(), now.begin(), now.end()); for (const GameEvent& e : g.events) hud.event(g, e, local); s.tick(g, local, dt, ci, o); for (const Cue& c : s.cues) hud.cue(c, s); g.events.clear(); return; } if (!title) g.fightInput(local, strikePress, strikeHeld, wavePress, dt); const size_t own = g.events.size(); if (title) { const double hr = g.hour; g.tick(dt); g.hour = float(hr); } else g.tick(dt); if (net.role == Net::Guest) g.events.resize(own); /* Weltereignisse meldet der Gastgeber */ g.events.insert(g.events.begin(), early.begin(), early.end());
	bool mile = false; for (const GameEvent& e : g.events) { if (e.kind == EvKind::Sound && e.a.size() == 7 && e.a.rfind("glocke", 0) == 0) g.ringBell(e.a[6] - '1'); if (!title) hud.event(g, e, local); mile |= e.kind == EvKind::Step || e.kind == EvKind::Upgrade; } s.tick(g, local, dt, ci, o); s.cues.insert(s.cues.end(), said.begin(), said.end()); said.clear(); if (!title) for (const Cue& c : s.cues) hud.cue(c, s); net.after(*this, dt); g.events.clear();
	if (!title && hud.net.role != 2) { saveT += dt; playT += dt; quietT += dt; if (mile && saveT > 20) saveT = std::max(saveT, 176.f); if (saveT > 180 && Q.m.grounded() && quietT > .5f && !g.intro) save("auto"); }
}

} // namespace aether
