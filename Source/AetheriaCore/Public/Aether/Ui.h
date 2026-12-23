// Zeichenbefehle der Benutzeroberflaeche: Dreiecke und Textzeilen in Bildpunkten. Unreal und die Vorschau fuehren sie nur aus.
#pragma once
#include "Aether/Powers.h"

namespace aether {

struct UiVert { float x, y; Col c; };
struct UiCmd { int first = 0, count = 0; /* Dreiecke, wenn count > 0 */ std::string text; float x = 0, y = 0, size = 0; Col c; int align = 0; /* 0 links, 1 Mitte, 2 rechts */ bool bold = false; };

struct AETHERIACORE_API Ui {
	std::vector<UiVert> v; std::vector<UiCmd> cmd; float w = 1280, h = 720, s = 1; /* Massstab */ float alpha = 1;
	void begin(float W, float H, float textScale) { v.clear(); cmd.clear(); w = W; h = H; s = std::min(H / 1080.f, W / 1500.f) * textScale; alpha = 1; }
	static float width(const std::string& t, float size, bool bold = false); // aus den Masszahlen der mitgelieferten Schrift
	void tri(V2 a, V2 b, V2 c, Col col); void quad(V2 a, V2 b, V2 c, V2 d, Col col); void quad(V2 a, V2 b, V2 c, V2 d, Col ca, Col cb, Col cc, Col cd);
	void rect(float x, float y, float W, float H, Col c); void round(float x, float y, float W, float H, float r, Col c);
	void circle(V2 c, float r, Col col, int n = 28); void ring(V2 c, float r, float t, float a0, float a1, Col col, int n = 40);
	void line(V2 a, V2 b, float t, Col c); void stroke(const std::vector<V2>& p, float t, Col c, bool taper = false);
	void brush(float x, float y, float W, float H, uint32_t seed, Col c);          // Pinselzug als Unterlage
	void cloth(float x, float y, float W, float H, float a = .94f, bool hang = true); // Tuchbahn: Kettfaeden, Webkante, Fransen
	void thread(const std::vector<V2>& p, float t, Col c);                          // gezwirnter Faden
	void knot(V2 c, float r, Col col);
	void text(const std::string& t, float x, float y, float size, Col c, int align = 0, bool bold = false, bool shadow = false);
	float wrap(const std::string& t, float x, float y, float W, float size, Col c, float lead = 1.32f, bool draw = true, bool mid = false); // Hoehe
	float key(const std::string& label, float x, float y, float size, bool mid = false); // Taste, liefert die Breite
	void icon(Power p, V2 c, float r, Col col);
};
namespace ink { constexpr uint32_t Cloth = 0x1d323f, Deep = 0x101d26, Linen = 0xf1ede2, Dim = 0xa9b7b8, Red = 0xe0492c, Honey = 0xe9b358, Sage = 0xa9c394, Glacier = 0x8fcbd3; }
inline Col srgb(uint32_t x, float a = 1) { return {float(x >> 16 & 255) / 255.f, float(x >> 8 & 255) / 255.f, float(x & 255) / 255.f, a}; } // UI rechnet in Anzeigefarben

} // namespace aether
