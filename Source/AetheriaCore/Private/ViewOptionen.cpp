// Seite «optionen»: Regler, Schalter und Tasten fuer die Einstellungen. Aendern mit uiBefehl("option", "musik=0.7"), ("taste", "springen 0 SpaceBar"), ("tasten.neu", "")
#include "Aether/Session.h"
#include "ViewJson.h"

namespace aether {
bool viewOptionen(Session& s, Json& j) {
	const Options& o = s.o; j.open('{').put("name", o.name); j.key("regler").open('['); for (const auto* L : {&Options::sliders(), &Options::extraSliders()}) for (const Options::Slider& q : *L) j.open('{').put("id", q.key).put("n", q.name).put("v", double(o.*q.v), 3).put("von", double(q.lo), 3).put("bis", double(q.hi), 3).put("schritt", double(q.step), 3).close('}');
	j.close(']').key("schalter").open('['); for (const auto* L : {&Options::toggles(), &Options::extraToggles()}) for (const Options::Toggle& q : *L) j.open('{').put("id", q.key).put("n", q.name).put("an", o.*q.v).close('}');
	j.close(']').key("tasten").open('['); for (const Binding& b : o.keys) { j.open('{').put("id", b.key).put("n", b.name); const char* k[3] = {"a", "b", "pad"}; const std::string* v[3] = {&b.a, &b.b, &b.pad}; for (int i = 0; i < 3; ++i) if (!v[i]->empty()) j.put(k[i], Options::keyLabel(*v[i])); j.close('}'); } j.close(']').close('}'); return true;
}
} // namespace aether
