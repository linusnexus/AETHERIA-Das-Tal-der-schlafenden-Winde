// Zeigerstich: Bronze und Tuerkis, acht Klingenbeine, ein Rumpf ohne Beine obenauf, der Schwanz ein Uhrzeiger
#include "Baukasten.h"

namespace aether { using namespace bau;
std::unique_ptr<WardenLook> zeigerstichLook(int i) { static const Aussehen a = [] { Aussehen q; q.wesen = Wesen::Eisen; q.haut = Stoff::Bronze; q.ruestung = Stoff::Bronze; q.farbe = ton(0x6e4f2a); q.zweite = ton(0xb08a48); q.glut = {.35f, 1.f, .85f}; q.kopf = Kopf::Maske; q.horn = Horn::Stier; q.behang = {Behang::Zahnraeder, Behang::Ketten, Behang::Ohne}; q.saat = 57; q.laeufe = 4; q.klingen = true; q.stachel = true; q.reiter = true; q.glieder = 11; q.bauch = .35f; q.dick = 1.05f; q.rechts = Waffe::Lanze; return q; }(); return lang(i, a); }
} // namespace aether
