// Menschenkoerper, Innenleben: die gelesene Koerperdatei (Tools/koerper/netz.py schreibt sie) und was die Teile voneinander brauchen.
#pragma once
#include "Aether/Body.h"
#include <cstring>
#include <functional>
#include <map>

namespace aether {
constexpr int kFaceChannels = 14; // blinkL blinkR open smile+ smile- brow+ brow- anger squint round worry teeth lookUp lookDown
enum BodyPartId { kPartSkin, kPartTongue, kPartTeeth, kPartLash, kPartTights, kPartSkirt, kPartCap, kPartCount };
struct BodyForm { std::string name; float step = 0; std::vector<uint16_t> at; std::vector<int16_t> d; };
struct BodyData {
	bool ok = false; uint32_t np = 0 /* Netzpunkte */, ne = 0 /* Zusatzpunkte */, nh = 0 /* Hautpunkte */, ab[kPartCount][2] = {};
	std::vector<V3> p; std::vector<uint16_t> mirror; std::vector<std::array<uint8_t, 4>> bone, weight;
	std::vector<uint32_t> skinTri[3], tongue, teeth, lash, shorts, band; std::vector<uint8_t> deck[3]; // deck: 1 unter der Hose, 2 unter dem Band, 4 Nagel, 8 Mundhoehle
	std::map<std::string, std::vector<uint8_t>> mask; std::vector<V2> card /* feste Gesichtskarte */; std::vector<float> hemShorts, hemBand; std::vector<uint16_t> near;
	std::vector<std::string> extra; std::vector<BodyForm> form; float mimic[kFaceChannels][kFaceBones][6] = {}; uint16_t anchor[kFaceBones][6] = {}; float headSize = .108f, lidOpen = .745f;
	BodySkin skin;
	int extraId(const char* n) const { for (size_t k = 0; k < extra.size(); ++k) if (extra[k] == n) return int(k); return -1; }
	int formId(const std::string& n) const { for (size_t k = 0; k < form.size(); ++k) if (form[k].name == n) return int(k); return -1; }
	const std::vector<uint8_t>& m(const char* n) const { static const std::vector<uint8_t> none; const auto it = mask.find(n); return it == mask.end() ? none : it->second; }
};
const BodyData& bodyData();
void volkForms(BodyData& D);  // haengt die gerechneten Formen der neuen Voelker und Unterkiefer+/- an (BodyVolk.cpp)
void bodyMeshClear(); // nach neuem Laden: gebaute Netze verwerfen
void bodyBlend(const BodyLook& l, std::vector<float>& w); // Anteil jeder Form der Datei fuer dieses Aussehen (BodyLook.cpp)
uint64_t bodyShapeKey(const BodyLook& l);                 // nur was die Gestalt bestimmt
const char* bodyRigName(int bone);                        // alle kRigBones
inline Xf xfInv(const Xf& a) { const Quat q = a.q.inv(); return {rot(q, -a.p), q}; }
inline Quat quatAxes(V3 X, V3 Z) { // Drehung mit +Z genau nach Z und +X moeglichst nach X
	Z = norm(Z); X = X - Z * dot(X, Z); if (len2(X) < 1e-10f) X = cross({0, 1, 0}, Z); if (len2(X) < 1e-10f) X = {1, 0, 0}; X = norm(X); const V3 Y = cross(Z, X);
	const float m00 = X.x, m10 = X.y, m20 = X.z, m01 = Y.x, m11 = Y.y, m21 = Y.z, m02 = Z.x, m12 = Z.y, m22 = Z.z, tr = m00 + m11 + m22; Quat q;
	if (tr > 0) { const float s = std::sqrt(tr + 1.f) * 2; q = {(m21 - m12) / s, (m02 - m20) / s, (m10 - m01) / s, .25f * s}; }
	else if (m00 > m11 && m00 > m22) { const float s = std::sqrt(1.f + m00 - m11 - m22) * 2; q = {.25f * s, (m01 + m10) / s, (m02 + m20) / s, (m21 - m12) / s}; }
	else if (m11 > m22) { const float s = std::sqrt(1.f + m11 - m00 - m22) * 2; q = {(m01 + m10) / s, .25f * s, (m12 + m21) / s, (m02 - m20) / s}; }
	else { const float s = std::sqrt(1.f + m22 - m00 - m11) * 2; q = {(m02 + m20) / s, (m12 + m21) / s, .25f * s, (m10 - m01) / s}; }
	return q.normalized();
}
} // namespace aether
