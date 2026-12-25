// Sprechfahnen: Wer an jemandem vorbeigeht, hoert einen Satz. Er passt zu Wetter, Stunde, Arbeit und dem, was geschehen ist, und nie zweimal kurz hintereinander.
#include "Aether/Talk.h"
#include "Aether/Show.h"
#include "ViewJson.h"

namespace aether {
using Words = std::vector<const char*>;
static const std::map<std::string, Words>& own() { // je Person etwas, das nur sie sagt
	static const std::map<std::string, Words> w = {
		{"Yuna", {"Da zupft ein Faden an dir. Links.", "Rot gehört an den Drachen, nicht an die Hose.", "Wenn du Garn siehst: Es fehlt mir."}},
		{"Aurel", {"Klopf auf Holz. Aber nicht auf dieses.", "Gerade ist, was gerade hält.", "Wer sägt, hat recht. Bis zum letzten Zentimeter."}},
		{"Mira", {"Kein Brief für dich. Heute.", "Ich kenne eine Abkürzung. Deine.", "Schuhe geputzt? Hier merkt man es noch."}},
		{"Nilo", {"Schau, wie hoch!", "Wetten, meiner fliegt weiter?", "Ich bin nicht müde. Ich gähne nur laut."}},
		{"Fenja", {"Elf, zwölf … jetzt hab ich mich verzählt.", "Du hast heute siebenmal geblinzelt.", "Dreiundvierzig Stufen. Es waren immer zweiundvierzig."}},
		{"Ilda", {"Finger weg, der ist noch weich.", "Lehm lügt nie. Krüge schon.", "Heiss von innen, kalt von aussen. Wie Aurel."}},
		{"Ragna", {"Sie beissen. Also leise.", "Der See hat heute schlechte Laune. Ich mag das."}}, {"Corvin", {"Vorsicht, Splitt.", "Der Stein da? Der wollte hierhin."}}, {"Elin", {"Nicht drauftreten, das ist ein Netz.", "Noch vier Knoten. Es sind immer vier."}},
		{"Mattis", {"Das dritte schwimmt bestimmt.", "Hast du eine Lärche gesehen? Eine gerade?"}}, {"Oda", {"Setz dich, ich war gerade beim besten Teil.", "Das ist gelogen. Aber schön gelogen."}}, {"Hanne", {"Erst saubere Hände, dann weisse Wäsche.", "Blau hält. Rot rennt davon."}},
		{"Veit", {"Mehl kommt durch jede Naht.", "Hörst du? Sie läuft rund. Ausnahmsweise."}}, {"Rosa", {"Riech mal. Nein, nicht das.", "Gegen Heimweh hilft Minze. Ein wenig."}}, {"Kilian", {"Stämme zählt man am Klang.", "Trocken ist nur, wer am Ufer bleibt."}},
		{"Berta", {"Der Käse reift. Ich auch.", "Löcher kosten nichts. Der Rest schon."}}, {"Caelia", {"Nicht giessen. Hier trinkt alles Licht.", "Sie blüht nur, wenn niemand wartet."}}, {"Lucan", {"Ein Stern fehlt. Ich komme noch dahinter.", "Tagsüber sind sie auch da. Nur höflicher."}},
		{"Isaura", {"Nichts anfassen. Auch die Luft nicht.", "Glas vergisst keine Finger."}}, {"Theon", {"Der Tempel ist offen. Er war nie zu.", "Leise gehen. Es hallt sonst bis morgen."}}, {"Miriel", {"Das war ein Fis. Vielleicht.", "Die Harfe ist verstimmt. Ich auch, ein bisschen."}},
		{"Vesna", {"Jede Laterne hat einen Namen.", "Hinter dir wird es heller. Danke."}}, {"Rurik", {"Nicht essen. Der schaut nur freundlich.", "Pilze mögen Geduld und schlechte Witze."}}, {"Ilka", {"Kopf runter, sie üben noch.", "Sie hängen nicht. Sie ruhen verkehrt herum."}},
		{"Kasimir", {"Das schreibe ich auf.", "Seite vierhundertzwölf. Du kommst zweimal vor."}}, {"Morwen", {"Es knirscht nur, wenn es stimmt.", "Noch eine Fläche. Dann sieht er dich an."}}, {"Selma", {"Frisch ist alles vor acht.", "Das ist kein Mehl. Das ist Fleiss."}},
		{"Jorin", {"Eine Schindel noch. Das sage ich seit Mittag.", "Von oben hast du einen Wirbel."}}, {"Tove", {"Ruhig gehen, sie sind heute empfindlich.", "Zehntausend Mitbewohnerinnen. Keine wäscht ab."}}, {"Bruno", {"Hast du ein Schaf gesehen? Weiss, vier Beine.", "Zählen macht müde. Berufskrankheit."}},
		{"Lina", {"Steh kurz still, du bist auf meiner Karte.", "Der Weg war gestern kürzer. Ich habe gemessen."}}, {"Matteo", {"Weide biegt sich. Leute auch.", "Ein Korb ist ein Loch mit Rand."}},
	}; return w;
}
static const Words* atWork(Act a) {
	static const std::map<Act, Words> w = {
		{Act::Weave, {"Drüber, drunter. Drüber, drunter.", "Nicht reden, ich zähle."}}, {Act::Work, {"Hält. Meistens.", "Gleich fertig. Seit gestern."}}, {Act::Repair, {"Reich mir … nein, hab schon.", "Wer hat das gebaut? Ach. Ich."}}, {Act::Saw, {"Weg da, Späne!", "Zweimal messen. Einmal fluchen."}},
		{Act::Sit, {"Ich sitze nicht. Ich warte.", "Der Platz neben mir ist frei."}}, {Act::Look, {"Siehst du das auch?", "Von hier sind auch die Sorgen kleiner."}}, {Act::Play, {"Du bist dran!", "Nicht gucken! Doch, jetzt!"}}, {Act::Hang, {"Wäsche weiss immer, wann es regnet.", "Klammer im Mund, Moment."}},
		{Act::Talk, {"Und dann sagt er … ach, du bist es.", "Wir reden nicht über dich. Nicht nur."}}, {Act::Read, {"Psst. Gerade wird es spannend.", "Noch eine Seite."}}, {Act::Turn, {"Nicht pusten, sonst wackelt er."}}, {Act::Dine, {"Mit vollem Mund grüsst man nicht.", "Es reicht für zwei. Knapp."}},
		{Act::Dig, {"Rüben hören alles. Red leise.", "Unten ist die Erde noch warm."}}, {Act::Crank, {"Dreht sich. Ich mich auch bald."}}, {Act::Soak, {"Nur die Füsse. Sonst komme ich nie mehr heraus."}},
	}; const auto q = w.find(a); return q == w.end() ? nullptr : &q->second;
}
std::string barkFor(const Game& g, int npc, int pl, uint32_t seed) {
	if (npc < 0 || npc >= int(g.npcs.size()) || pl < 0 || pl >= int(g.players.size())) return {}; const Npc& n = g.npcs[size_t(npc)]; const Player& P = g.players[size_t(pl)]; const Facts& f = g.f; if (n.act == Act::Sleep) return {};
	std::vector<std::pair<const char*, int>> all; int sum = 0; auto put = [&](const Words& w, int k) { for (const char* t : w) { all.push_back({t, k}); sum += k; } }; const float h = g.hour; const int v = n.folk() >= 0 ? folkDefs()[size_t(n.folk())].village : -1; const bool deep = n.m.p.z < -60, high = n.m.p.z > 236, valley = !deep && !high; (void)v;
	// Was gerade auffaellt, geht vor
	if (P.m.mode == Move::Glide) put({"Kopf einziehen, von oben kommt wer!", "Runter ist leicht. Sanft ist schwer."}, 9); if (P.m.mode == Move::Climb) put({"Es gibt eine Treppe.", "Das sieht unnötig aus. Mach weiter."}, 9); if (P.m.mode == Move::Swim) put({"Kalt, gell?", "Drüben ist es flacher."}, 9); if (P.m.mode == Move::Sit) put({"Bleib ruhig sitzen.", "So gefällst du mir. Langsam."}, 5);
	if (P.in.sprint && len(flat(P.m.v)) > 5.f) put({"Langsam! Hier wohnen Hühner.", "Brennt es?", "Grüss mir die nächste Ecke."}, 6); if (g.hasBlade(pl) && P.fight.light < float(g.maxLight()) * .5f) put({"Du verlierst Licht. Setz dich hin.", "So lasse ich dich nicht weiter. Doch. Aber ungern."}, 9); if (P.soak > .3f) put({"Du riechst nach Warmbad. Ich bin nicht neidisch."}, 5);
	if (valley && g.rain > .35f) put({"Nass wird man hier gratis.", "Stell dich unter, es kostet nichts.", "Der Bach freut sich. Ich nicht.", "Das ist kein Regen. Das ist Besuch."}, 5); else if (valley && g.wet > .75f && g.time > 60) put({"Achtung, die Bohlen sind glatt.", "Jetzt riecht alles nach Lärche."}, 2); if (g.flash > .3f && valley) put({"Das war nah."}, 12);
	// Die eigene Stimme und die Arbeit
	if (const auto q = own().find(n.name); q != own().end()) put(q->second, 4); if (n.arrived) if (const Words* w = atWork(n.act)) put(*w, 2);
	// Was im Tal geschehen ist
	if (f.has("glocke.1") && !f.has("glocke.3")) put({"Hast du sie gehört? Die Glocke?", "Seit der Glocke schlafe ich besser."}, 1); if (f.has("himmelsband")) put({"Man könnte meinen, der Himmel sei geflickt."}, 1); if (f.has("a.gondel") && valley) put({"Die Gondel quietscht. Ich mag das."}, 1);
	if (f.has("nyxar.besiegt")) put({deep ? "Es ist hell hier unten. Man sieht jetzt den Staub." : "Der Berg schnarcht nicht mehr."}, 2); if (f.has("aurelion.befreit")) put({"Das Licht ist wärmer geworden. Findest du nicht?"}, 1); if (f.has("fest") && valley) put({"Von der Tafel ist noch Käse übrig."}, 1);
	// Die Stunde. Im Himmel und in der Tiefe gibt es keine
	if (deep) put({"Hier unten grüsst man leise.", "Die Laterne nicht schwenken, bitte.", "Oben Wetter? Unten Ruhe."}, 1); else if (high) put({"Gib acht, wohin du trittst. Und worauf.", "Hier oben fällt nichts herunter. Fast nichts."}, 1);
	else if (h < 5 || h > 21.5f) put({"Um diese Zeit? Du?", "Leise. Die Kinder schlafen."}, 2); else if (h < 10) put({"Morgen. Vorsicht, Tau.", "Schon wach? Ich nicht."}, 1); else if (h < 14) put({"Mahlzeit.", "Um diese Zeit arbeitet nur der Schatten."}, 1); else if (h < 17.5f) put({"Na, wohin so eilig?", "Du bist auch überall."}, 1); else put({"Feierabend. Fast.", "Das Licht ist jetzt am schönsten."}, 1);
	if (sum <= 0) return {}; int r = int((seed * 2654435761u >> 8) % uint32_t(sum)); for (const auto& q : all) if ((r -= q.second) < 0) return q.first; return {};
}

void Barks::tick(const Game& g, const Show& s, int pl, bool quiet, float dt) {
	near_.resize(g.npcs.size()); const Player& P = g.players[size_t(pl)]; const V3 cam = s.cam.out.p; const double T = g.time; if (P.fight.hurt < 5.f || P.fight.busy() || P.fight.down > 0) quiet = true;
	for (size_t i = 0; i < g.npcs.size(); ++i) {
		const Npc& n = g.npcs[i]; const float d = dist(n.m.p, P.m.p); if (d > 9.f) { near_[i] = 0; continue; } if (quiet || near_[i] || d > 5.4f || i >= s.npVisible.size() || !s.npVisible[i] || n.talk > 0 || T < hushed || now.size() >= 2) continue;
		if (const auto l = last.find(int(i)); l != last.end() && T - l->second < 80) continue; const V3 head = n.m.p + V3{0, 0, 1.5f * n.height}, v = head - cam; const float l = len(v); if (l > .4f && g.world.col.ray(cam, v * (1 / l), l - .3f, true).hit) continue; // wer hinter einer Wand steht, redet nicht mit einem
		uint32_t& k = turn[int(i)]; std::string t; for (int tries = 0; tries < 6 && t.empty(); ++tries) { t = barkFor(g, int(i), pl, uint32_t(i) * 7919u + 104729u * ++k + uint32_t(int(g.day)) * 31u); if (t.empty()) break; const uint32_t id = uint32_t(std::hash<std::string>{}(t)); if (told.count(id)) t.clear(); else { if (told.size() > 40) told.clear(); told.insert(id); } }
		near_[i] = 1; if (t.empty()) continue; last[int(i)] = T; hushed = T + 6; now.push_back({int(i), t, 0, 1.5f + .062f * float(Talk::glyphs(t)), head + V3{0, 0, .42f}, 0, ++ids});
	}
	for (Bark& b : now) { // die Fahne haengt am Kopf und verblasst mit dem Abstand
		b.t += dt; const Npc& n = g.npcs[size_t(b.npc)]; const V3 h = size_t(b.npc) < s.np.size() && s.npVisible[size_t(b.npc)] ? s.np[size_t(b.npc)].j.head.p + V3{0, 0, .46f * n.height} : n.m.p + V3{0, 0, 1.95f * n.height}; b.p = b.t < dt * 1.5f ? h : damp(b.p, h, 14, dt); const float d = dist(cam, b.p); if (quiet || n.talk > 0) b.life = std::min(b.life, b.t + .25f);
		b.k = damp(b.k, smooth(0, .22f, b.t) * (1 - smooth(b.life - .3f, b.life, b.t)) * (1 - smooth(9, 12, d)), 16, dt);
	}
	std::erase_if(now, [](const Bark& b) { return b.t > b.life + .2f; });
}

std::string barksJson(const Barks& B, const Show& s, float w, float h) {
	const CamState& c = s.cam.out; const float tx = std::tan(rad(viewFov(c.fov, w, h)) * .5f), ty = tx * h / std::max(1.f, w); const V3 f = rot(c.q, {1, 0, 0}), r = rot(c.q, {0, 1, 0}), u = rot(c.q, {0, 0, 1}); Json j; j.open('[');
	for (const Bark& b : B.now) { const V3 v = b.p - c.p; const float z = dot(v, f); if (z < .3f || b.k < .01f) continue; const float x = .5f + .5f * dot(v, r) / (z * tx), y = .5f - .5f * dot(v, u) / (z * ty); if (x < -.1f || x > 1.1f || y < -.1f || y > 1.1f) continue; j.open('{').put("nr", b.id).put("x", x, 4).put("y", y, 4).put("k", b.k, 3).put("m", len(v), 1).put("text", b.text).close('}'); }
	return j.close(']').s;
}
} // namespace aether
