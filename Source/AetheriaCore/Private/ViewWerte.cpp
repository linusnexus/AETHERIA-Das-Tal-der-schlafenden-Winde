// Werte: vier Zahlen, ihr Gewinn je Punkt und die Aufschluesselung von Schaden, Leben und Schutz.
#include "Aether/ViewBag.h"
#include "ViewJson.h"

namespace aether::view {
void totalJson(Json& j, const char* k, const Total& t); void rowsJson(Json& j, const char* k, const std::vector<Row> (&why)[3]);

std::string statsJson(const Stats& s) {
	Json j; j.open('{').put("seite", "werte").put("name", s.name).put("stufe", s.level).put("ep", sat(s.xp), 3).key("erfahrung").open('[').num(s.xpNow).num(s.xpNeed).close(']').put("punkte", s.points).put("vergeben", s.spent).put("funken", s.sparks); totalJson(j, "jetzt", s.now); rowsJson(j, "warum", s.why);
	j.list("werte", s.stats, [&](const Stat& t) { j.open('{').put("id", t.id).put("name", t.name).put("text", t.text).put("zahl", t.n).list("gibt", t.gains, [&](const Gain& g) { j.open('{').put("name", g.name).put("einheit", g.unit).put("stellen", g.digits).list("v", g.v, [&](float v) { j.num(v, g.digits); }).close('}'); }).close('}'); });
	j.key("umlernen").open('{').put("preis", s.respec.cost).put("hier", s.respec.here).put("text", s.respec.text).close('}').close('}'); return j.s;
}

} // namespace aether::view
