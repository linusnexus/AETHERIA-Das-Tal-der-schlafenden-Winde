// Stuecke der Garderobe: je Datei ein paar Funktionen, eine Zeile je Stueck in List.cpp
#pragma once
#include "Build.h"

namespace aether { namespace wear {
void hemd(WearKit&, const WearArgs&); void kittel(WearKit&, const WearArgs&); void pullover(WearKit&, const WearArgs&); void wams(WearKit&, const WearArgs&); void robe(WearKit&, const WearArgs&); void fliegerjacke(WearKit&, const WearArgs&);
void hose(WearKit&, const WearArgs&); void pluderhose(WearKit&, const WearArgs&); void rock(WearKit&, const WearArgs&);
void stiefel(WearKit&, const WearArgs&); void windsohlen(WearKit&, const WearArgs&); void wickelschuhe(WearKit&, const WearArgs&);
void umhang(WearKit&, const WearArgs&); void wollmuetze(WearKit&, const WearArgs&); void strohhut(WearKit&, const WearArgs&); void handschuhe(WearKit&, const WearArgs&);
void guertel(WearKit&, const WearArgs&); void schaerpe(WearKit&, const WearArgs&); void tasche(WearKit&, const WearArgs&); void kartenrolle(WearKit&, const WearArgs&); void gleitergurt(WearKit&, const WearArgs&); void schal(WearKit&, const WearArgs&); void armband(WearKit&, const WearArgs&); void schuerze(WearKit&, const WearArgs&);

void bluse(WearKit&, const WearArgs&); void weste(WearKit&, const WearArgs&); void koller(WearKit&, const WearArgs&); void fischerjacke(WearKit&, const WearArgs&); void mantel(WearKit&, const WearArgs&); void rockkurz(WearKit&, const WearArgs&); void bergstiefel(WearKit&, const WearArgs&); void fellstiefel(WearKit&, const WearArgs&); void sandalen(WearKit&, const WearArgs&); void fingerlinge(WearKit&, const WearArgs&); void armriemen(WearKit&, const WearArgs&); void guertelbreit(WearKit&, const WearArgs&); void umhangkurz(WearKit&, const WearArgs&); void schulterumhang(WearKit&, const WearArgs&); void pelzkragen(WearKit&, const WearArgs&); void stirnband(WearKit&, const WearArgs&);

void rankenhemd(WearKit&, const WearArgs&); void blattwams(WearKit&, const WearArgs&); void mondmantel(WearKit&, const WearArgs&); void laubumhang(WearKit&, const WearArgs&); void spitzstiefel(WearKit&, const WearArgs&); void brustwickel(WearKit&, const WearArgs&); void hornkoller(WearKit&, const WearArgs&); void riemenrock(WearKit&, const WearArgs&); void schulterfell(WearKit&, const WearArgs&); void zahnkette(WearKit&, const WearArgs&); // Volk.cpp
void schuppenwams(WearKit&, const WearArgs&); void bergmantel(WearKit&, const WearArgs&); void eisenstiefel(WearKit&, const WearArgs&); void runengurt(WearKit&, const WearArgs&); void grubenkappe(WearKit&, const WearArgs&); void ohrringe(WearKit&, const WearArgs&); void ohrranken(WearKit&, const WearArgs&); void stirnreif(WearKit&, const WearArgs&); void nasenring(WearKit&, const WearArgs&);

inline Cloth tuch(Fabric f, Col c, float thick = .0022f) { Cloth k; k.f = f; k.c = c; k.thick = thick; return k; }
inline Cloth muster(Cloth k, const WearArgs& a, Motif m, Yarn y) { k.m = a.motif == Motif::Count ? m : a.motif; k.y = a.yarn == Yarn::Count ? y : a.yarn; return k; }
inline const Col kLeder = hex(0x6b4932), kMessing = hex(0xd0a24e), kRot = hex(0xc63f26);
void zotteln(WearKit& k, const std::vector<Pin>& at, float L, float b, Col c); // Haarbuendel auf Pelz, fallen gegen up
void kragen(WearKit& k, float stand, float fall, float spitz, float vorn, const Cloth& c, const Border& b); // Umlegekragen: Steg am Hals, Fall auf die Schultern, vorn offen
Border saum(float roll = .012f, uint8_t tags = kEveryEdge); Border kordel(Col c, float r, uint8_t tags, float roll = .012f); Border band(float w, const Cloth& c, uint8_t tags, float roll = .010f);
} }
