#include "Aether/Options.h"
#include <cstdlib>

namespace aether {

Options::Options() { resetKeys(); }
void Options::resetKeys() {
	keys = {{Do::Forward, "vor", "Vorwärts", "W", "Up", ""}, {Do::Back, "zurueck", "Rückwärts", "S", "Down", ""}, {Do::Left, "links", "Links", "A", "Left", ""}, {Do::Right, "rechts", "Rechts", "D", "Right", ""},
		{Do::Jump, "springen", "Springen / Windtritt", "SpaceBar", "", "Gamepad_FaceButton_Bottom"}, {Do::Sprint, "sprint", "Sprinten", "LeftShift", "", "Gamepad_LeftThumbstick"}, {Do::Walk, "gehen", "Gehen", "LeftAlt", "", ""}, {Do::Glide, "gleiter", "Gleiter öffnen / schliessen", "F", "", "Gamepad_FaceButton_Left"}, {Do::Drop, "loslassen", "Loslassen", "C", "", "Gamepad_FaceButton_Right", 2}, {Do::Dive, "tauchen", "Tauchen", "LeftControl", "", "Gamepad_RightThumbstick", 8},
		{Do::Use, "benutzen", "Benutzen / Sprechen", "E", "", "Gamepad_FaceButton_Top"}, {Do::Cast, "kraft", "Kraft wirken", "LeftMouseButton", "", "Gamepad_RightTrigger"}, {Do::PowerNext, "kraft.vor", "Nächste Kraft", "Q", "MouseScrollDown", "Gamepad_RightShoulder"}, {Do::PowerPrev, "kraft.zurueck", "Vorige Kraft", "Tab", "MouseScrollUp", "Gamepad_LeftShoulder"},
		{Do::Strike, "hieb", "Schwerthieb / halten: Wirbel", "RightMouseButton", "", "Gamepad_LeftTrigger", 1}, {Do::Dash, "windsprung", "Windsprung", "LeftControl", "ThumbMouseButton", "Gamepad_FaceButton_Right", 1}, {Do::Wave, "lichtwelle", "Lichtwelle", "V", "ThumbMouseButton2", "Gamepad_DPad_Down", 1}, {Do::Toss, "wurf", "Lichtkrug: halten zielt, loslassen wirft", "G", "", "Gamepad_RightThumbstick", 1},
		{Do::Build, "bauen", "Baumodus", "B", "", "Gamepad_DPad_Up"}, {Do::Journal, "tagebuch", "Tagebuch und Ausbau", "J", "", "Gamepad_DPad_Right"}, {Do::Rotate, "drehen", "Bauteil drehen", "R", "", "Gamepad_DPad_Left", 4}, {Do::Undo, "undo", "Rückgängig", "Z", "", "Gamepad_DPad_Down", 4}, {Do::Remove, "entfernen", "Entfernen", "X", "Delete", "Gamepad_LeftTrigger", 4}, {Do::ZoomIn, "zoom.rein", "Näher", "PageUp", "", ""}, {Do::ZoomOut, "zoom.raus", "Weiter weg", "PageDown", "", ""}, {Do::Compass, "kompass", "Kompass", "K", "", "Gamepad_Special_Left"}, {Do::Pause, "pause", "Menü", "Escape", "P", "Gamepad_Special_Right"}};
}
const std::vector<Options::Slider>& Options::sliders() {
	static const std::vector<Slider> s = {{"kamerawackeln", "Kamerawackeln", &Options::shake, 0, 1.5f, .1f}, {"unschaerfe", "Bewegungsunschärfe", &Options::motionBlur, 0, 1, .1f}, {"licht", "Lichtintensität der Effekte", &Options::light, .2f, 1.5f, .1f}, {"dichte", "Effektdichte", &Options::density, .2f, 1.5f, .1f}, {"empfindlich", "Blickempfindlichkeit", &Options::sens, .2f, 3, .1f}, {"sichtfeld", "Sichtfeld", &Options::fov, 60, 100, 2}, {"laut", "Gesamtlautstärke", &Options::master, 0, 1, .05f}, {"musik", "Musik", &Options::music, 0, 1, .05f}, {"klang", "Geräusche", &Options::sfx, 0, 1, .05f}, {"text", "Textgrösse", &Options::text, .8f, 1.6f, .1f}}; return s;
}
const std::vector<Options::Toggle>& Options::toggles() {
	static const std::vector<Toggle> t = {{"reduziert", "Reduzierte Bewegung", &Options::reduced}, {"yumkehren", "Blick vertikal umkehren", &Options::invertY}, {"kamerahilfe", "Kamera folgt automatisch", &Options::autoCam}, {"sprintumschalten", "Sprint umschalten statt halten", &Options::toggleSprint}, {"untertitel", "Klanghinweise als Text", &Options::subtitles}, {"friedlich", "Friedliche Nächte, ohne Nachtwesen", &Options::peaceful}}; return t;
}
std::string Options::rebind(Do d, int slot, const std::string& key) {
	auto ref = [&](Binding& b, int s) -> std::string& { return s == 0 ? b.a : s == 1 ? b.b : b.pad; }; std::string& mine = ref(keys[size_t(d)], slot); if (mine == key) return {}; std::string swapped;
	if (!key.empty()) for (Binding& b : keys) for (int s = 0; s < 3; ++s) if ((b.when & keys[size_t(d)].when) && ref(b, s) == key) { ref(b, s) = (s == 2) == (slot == 2) ? mine : std::string(); swapped = b.name; } mine = key; return swapped;
}
std::string Options::save() const {
	std::string o = "AETHERIA-OPTIONEN 1\n"; char b[64]; for (const Slider& s : sliders()) { std::snprintf(b, sizeof b, "%.3f", double(this->*s.v)); o += std::string("w ") + s.key + " " + b + "\n"; } for (const Toggle& t : toggles()) o += std::string("s ") + t.key + (this->*t.v ? " 1\n" : " 0\n"); for (const Binding& k : keys) o += std::string("t ") + k.key + " " + (k.a.empty() ? "-" : k.a) + " " + (k.b.empty() ? "-" : k.b) + " " + (k.pad.empty() ? "-" : k.pad) + "\n"; o += "h 0 " + (seen.empty() ? "-" : seen) + "\n"; { std::string q = name; for (char& c : q) if (c == ' ' || c == '\n') c = '_'; o += "n 0 " + (q.empty() ? "-" : q) + "\nk 0 " + (netId.empty() ? "-" : netId) + "\n"; } return o;
}
bool Options::load(const std::string& s) {
	if (s.rfind("AETHERIA-OPTIONEN 1", 0) != 0) return false; size_t i = s.find('\n'); if (i == std::string::npos) return true; ++i;
	while (i < s.size()) { size_t e = s.find('\n', i); if (e == std::string::npos) e = s.size(); std::vector<std::string> w; size_t p = i; while (p < e) { size_t q = s.find(' ', p); if (q == std::string::npos || q > e) q = e; if (q > p) w.push_back(s.substr(p, q - p)); p = q + 1; } i = e + 1; if (w.size() < 3) continue;
		if (w[0] == "h") seen = w[2] == "-" ? "" : w[2]; else if (w[0] == "n") { name = w[2] == "-" ? "" : w[2].substr(0, 24); for (char& c : name) if (c == '_') c = ' '; } else if (w[0] == "k") netId = w[2] == "-" ? "" : w[2].substr(0, 40); else if (w[0] == "w") { for (const Slider& q : sliders()) if (w[1] == q.key) { const float v = std::strtof(w[2].c_str(), nullptr); this->*q.v = std::isfinite(v) ? clampf(v, q.lo, q.hi) : (q.lo + q.hi) * .5f; } } else if (w[0] == "s") { for (const Toggle& q : toggles()) if (w[1] == q.key) this->*q.v = w[2] == "1"; } else if (w[0] == "t" && w.size() >= 5) { for (Binding& b : keys) if (w[1] == b.key) { b.a = w[2] == "-" ? "" : w[2]; b.b = w[3] == "-" ? "" : w[3]; b.pad = w[4] == "-" ? "" : w[4]; } } }
	return true;
}
std::string Options::keyLabel(const std::string& k) {
	static const char* n[][2] = {{"SpaceBar", "Leertaste"}, {"LeftShift", "Umschalt"}, {"RightShift", "Umschalt rechts"}, {"LeftControl", "Strg"}, {"LeftAlt", "Alt"}, {"LeftMouseButton", "Linke Maustaste"}, {"RightMouseButton", "Rechte Maustaste"}, {"MiddleMouseButton", "Mittlere Maustaste"}, {"ThumbMouseButton", "Daumentaste"}, {"ThumbMouseButton2", "Zweite Daumentaste"}, {"MouseScrollUp", "Mausrad auf"}, {"MouseScrollDown", "Mausrad ab"}, {"Escape", "Esc"}, {"Tab", "Tab"}, {"Enter", "Eingabe"}, {"Delete", "Entf"}, {"PageUp", "Bild auf"}, {"PageDown", "Bild ab"}, {"Up", "Pfeil hoch"}, {"Down", "Pfeil runter"}, {"Left", "Pfeil links"}, {"Right", "Pfeil rechts"}, {"Gamepad_FaceButton_Bottom", "A"}, {"Gamepad_FaceButton_Right", "B"}, {"Gamepad_FaceButton_Left", "X"}, {"Gamepad_FaceButton_Top", "Y"}, {"Gamepad_LeftThumbstick", "L3"}, {"Gamepad_RightThumbstick", "R3"}, {"Gamepad_RightTrigger", "RT"}, {"Gamepad_LeftTrigger", "LT"}, {"Gamepad_RightShoulder", "RB"}, {"Gamepad_LeftShoulder", "LB"}, {"Gamepad_DPad_Up", "Steuerkreuz hoch"}, {"Gamepad_DPad_Down", "Steuerkreuz runter"}, {"Gamepad_DPad_Left", "Steuerkreuz links"}, {"Gamepad_DPad_Right", "Steuerkreuz rechts"}, {"Gamepad_Special_Right", "Start"}, {"Gamepad_Special_Left", "Zurück"}}; for (const auto& e : n) if (k == e[0]) return e[1]; return k.empty() ? "–" : k;
}

} // namespace aether
