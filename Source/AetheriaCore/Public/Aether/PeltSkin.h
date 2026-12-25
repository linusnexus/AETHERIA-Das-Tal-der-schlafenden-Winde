// Vom Fellkoerper (Pelt) und beliebigen starren Teilen zum SkinMesh: einmal je Art gebaut, danach gehen je Bild nur Knochen hinueber.
// Der alte Weg (Pelt::skin und fur, je Bild ein Netz) bleibt fuer Unreal, Vorschau und Tests.
#pragma once
#include "Aether/Pelt.h"
#include "Aether/Skin.h"

namespace aether {
// Fassungen (look) der Teile aus Mat::Fur, Vertrag mit Web/bild/haut/*.glsl. Eigene Fassungen ab 8
enum PeltLookId : uint8_t { kLookCard = 0 /* uv nach FurUv */, kLookPelt = 1 /* Haut unter dem Fell, uv = Strich mal Haarlaenge, siehe peltStroke */ };
AETHERIACORE_API V2 peltStroke(V3 n, V3 f, float len);  // Strich f in der Ebene quer zu n, gemessen von der nach hinten gestrichenen Richtung; im Browser strich() in haut/tier.glsl

struct AETHERIACORE_API SkinMaker { // sammelt Teile je Stufe, gleiche Stoffe und Fassungen werden zu einem Bereich
	using Weigh = std::function<BoneMix(size_t k, const Vertex& q)>; using Draw = std::function<void(const std::vector<Xf>& pose, Geo& out)>; using Move = std::function<int(size_t k, int bone)>;
	std::shared_ptr<SkinMesh> m; int loose = 0; // loose: Punkte aus rigid, die an mehreren Knochen haengen (sollte 0 sein)
	SkinMaker(const std::string& id, const std::string& skin);
	int bone(const std::string& name, int parent, Xf rest); int bones() const { return int(m->bones.size()); }
	void stage(float upTo);                                                     // naechste Stufe, gilt bis zu diesem Abstand
	void add(Mat mat, uint8_t look, const Mesh& g, const Weigh& w); void add(const Geo& g, uint8_t look, const Weigh& w);
	void rigid(const Draw& draw, uint8_t look = 0, const Move& to = nullptr);   // zeichnet zweimal, in Ruhe und mit auseinandergezogenen Knochen: so verraet jeder Punkt selbst, wem er gehoert
	void pelt(const Pelt& P, int step, uint8_t look = kLookPelt); void tufts(const Pelt& P, float share, float wide, FurUv kind = FurUv::Tuft, uint8_t look = kLookCard); // Knochen des Fells muessen vorn stehen, bone k = joint k
	std::shared_ptr<const SkinMesh> done();
private:
	struct Bin { Mat mat; uint8_t look; std::vector<uint32_t> i; }; std::vector<Bin> bins; void close(); std::vector<uint32_t>& bin(Mat mat, uint8_t look);
};
inline BoneMix onBone(int b) { BoneMix m; m.b[0] = uint8_t(b); return m; }
BoneMix twoBones(int a, int b, float t); // t: Anteil von b, der staerkere steht vorn
// Fellkoerper als Netz: Haut und Bueschel in denselben Abstaenden wie bisher (9, 22, 62 mal size). trim haengt je Stufe Augen, Hoerner, Pfoten an; near: 0 nah
AETHERIACORE_API std::shared_ptr<const SkinMesh> peltSkin(const Pelt& P, const std::string& id, const std::string& skin, float size = 1, FurUv kind = FurUv::Tuft, const std::function<void(SkinMaker&)>& extra = nullptr, const std::function<void(SkinMaker&, int near_)>& trim = nullptr);
} // namespace aether
