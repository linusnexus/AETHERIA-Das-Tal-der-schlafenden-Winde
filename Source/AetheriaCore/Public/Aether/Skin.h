// Koerper mit Knochen und starre Teile: Das Netz liegt einmal auf der Grafikkarte, je Bild gehen nur Lagen hinueber.
// Tests und alte Vorschau zeichnen denselben Koerper mit skinTo als gewoehnliches Geo.
#pragma once
#include "Aether/Mesh.h"
#include <memory>

namespace aether {
constexpr int kSkinBones = 160; // hoechstens so viele Knochen je Koerper

struct SkinVertex { V3 p, n; float u = 0, v = 0; Col c; uint8_t b[4] = {0, 0, 0, 0}; float w[4] = {1, 0, 0, 0}; }; // Ruhelage, Gewichte zusammen 1
struct SkinBone { std::string name; int parent = -1; Xf rest; };                                                   // rest: Lage in Koerperkoordinaten, nicht zum Elternknochen
struct SkinPart { Mat mat = Mat::Skin; uint32_t first = 0, count = 0; uint8_t look = 0; };                         // Bereich in i; look: Fassung in der eigenen Hautdatei, 0 gewoehnlich
struct SkinLod { std::vector<SkinVertex> v; std::vector<uint32_t> i; std::vector<SkinPart> parts; float upTo = 1e9f; }; // upTo: gilt bis zu diesem Abstand in Metern
struct AETHERIACORE_API SkinMesh {
	std::string id, skin;               // skin: Datei Web/bild/haut/<skin>.glsl mit eigener Oberflaeche, leer = nur das Material
	std::vector<SkinBone> bones; std::vector<SkinLod> lod; float radius = 1; V3 mid; // Kugel um den Koerper in Ruhelage
	int bone(const std::string& name) const { for (size_t k = 0; k < bones.size(); ++k) if (bones[k].name == name) return int(k); return -1; }
	size_t triangles(int stage = 0) const { return stage >= 0 && size_t(stage) < lod.size() ? lod[size_t(stage)].i.size() / 3 : 0; }
	std::vector<Xf> restPose() const { std::vector<Xf> p; for (const SkinBone& b : bones) p.push_back(b.rest); return p; }
	const char* fault() const;          // nullptr: in Ordnung, sonst was nicht stimmt (Gewichte, Knochen, Bereiche, NaN)
	void bound();                       // rechnet radius und mid aus lod[0]
};
struct PropMesh { std::string id, skin; std::vector<Geo> lod; std::vector<float> upTo; float radius = 1; V3 mid; void bound(); }; // starres Teil: Waffe, Geschoss, Arenastueck

struct BoneM { float m[12]; }; // drei Zeilen (rx ry rz t): fuehrt aus der Ruhelage in die Welt
AETHERIACORE_API BoneM boneM(const Xf& pose, const Xf& rest, V3 scale = {1, 1, 1});
inline V3 at(const BoneM& b, V3 p) { const float* m = b.m; return {m[0] * p.x + m[1] * p.y + m[2] * p.z + m[3], m[4] * p.x + m[5] * p.y + m[6] * p.z + m[7], m[8] * p.x + m[9] * p.y + m[10] * p.z + m[11]}; }

struct BodyFx { // Zustand der Oberflaeche in diesem Bild
	Col tint{1, 1, 1, 1};               // a: Deckung, darunter loest sich der Koerper koernig auf
	float glow = 0, flash = 0 /* Trefferblitz 0..1 */, frost = 0, burn = 0, wet = 0, dissolve = 0 /* 0..1 zerfaellt von unten */, rim = 0; Col rimC{1, 1, 1, 1};
	float arg[4] = {0, 0, 0, 0};        // frei fuer die eigene Hautdatei: Glut in den Rissen, Abschnitt, Takt ...
	bool shadow = true;
};
struct BodyCall { std::shared_ptr<const SkinMesh> mesh; std::vector<Xf> pose; std::vector<V3> scale; BodyFx f; uint32_t key = 0; bool bent = false; BoneM bend; }; // fertige Lage eines Koerpers, bis die Buehne ihn abholt; bend: danach noch alles so verformen (flach auf den Boden, schrumpfen)
struct PropCall { std::shared_ptr<const PropMesh> mesh; Xf x; V3 scale{1, 1, 1}; BodyFx f; uint32_t key = 0; };
struct Handed { std::vector<BodyCall> body; std::vector<PropCall> prop; void clear() { body.clear(); prop.clear(); } }; // was der bisherige Kern in einem Bild an die Buehne uebergibt
struct BodyDraw { int mesh = -1; uint32_t bone0 = 0, bones = 0, key = 0; BodyFx f; V3 mid; float radius = 1; }; // key: wer das ist, fuer Nachbilder und Bewegung zum vorigen Bild
struct PropDraw { int mesh = -1; BoneM m; uint32_t key = 0; BodyFx f; };

AETHERIACORE_API void skinTo(const SkinMesh& s, const std::vector<Xf>& pose, int stage, V3 origin, Geo& out, const std::vector<V3>* scale = nullptr); // haengt an, Eckpunkte relativ zu origin
} // namespace aether
