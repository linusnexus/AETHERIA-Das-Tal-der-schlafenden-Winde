// Massgebliche Orte von Laerchenfall. Welt, Quest, Wasser, Bewohner und Tests lesen dieselben Werte.
#pragma once
#include "Aether/Math.h"

namespace aether::layout {
// Weberei: Ursprung = Mitte Erdgeschoss. Vier Ebenen.
constexpr V3 kMill{28.f, 25.f, 22.6f};
constexpr float kMillHX = 5.f, kMillHY = 4.f;
constexpr float kMillF1 = 2.9f, kMillF2 = 5.8f, kMillF3 = 8.5f; // Wohnen, Webstube, Dachboden (relativ)
constexpr V3 kWheel{29.f, 19.85f, 24.1f};
constexpr float kWheelR = 2.4f;
constexpr V3 kStore{3.f, 37.f, 22.2f};
constexpr V3 kCarp{-19.f, 27.f, 21.3f};
constexpr V3 kHome{-4.f, 58.f, 25.6f};
constexpr V3 kTower{165.f, -125.f, 126.f};
constexpr V3 kSquare{4.f, 21.f, 21.9f};
constexpr V3 kPool{86.f, 0.f, 22.f};
constexpr V3 kLedge{98.f, 1.f, 28.f};
constexpr V3 kGrotto{121.f, 5.f, 28.f};
constexpr V3 kSluice{114.5f, 14.f, 28.f};
constexpr V3 kLake{185.f, 35.f, 72.5f};
constexpr float kLakeR = 21.f;
constexpr V3 kKiteTree{17.f, 13.5f, 21.2f};
constexpr V3 kPlot{-22.f, 50.f, 24.2f};  // vorgeschlagener Bauplatz
constexpr V3 kTestField{-37.f, 24.f, 20.6f}; // Experimentierfeld
constexpr V3 kSummit{222.f, 95.f, 150.f}, kPeakN{-70.f, 195.f, 104.f}, kPeakS{-85.f, -190.f, 98.f};
constexpr float kTopT = 12.f, kNorthH = 4.4f, kTopN = 2 * kNorthH, kTopS = 10.f; // Galeriehoehen der drei Glockentuerme
constexpr V2 kChime[3] = {{2.9f, 215.f}, {2.1f, 262.f}, {2.45f, 215.f}};             // Klangsteine im Klangturm: Radius, Winkel in Grad
constexpr V3 kField{18.5f, 40.f, 23.4f};       // Flachsfeld hinter dem Lager
constexpr V3 kKiteGrotto{113.7f, 13.9f, 28.75f}; // Drachen im Gitter
constexpr V3 kGateMid{114.5f, 15.3f, 28.4f};
constexpr V3 kUpA{22.f, 14.f, 24.f}, kUpB{150.f, -118.f, 150.f}; // Aufwind Dorf -> Turm
constexpr float kCloudSea = -14.f;
constexpr float kWorldR = 285.f;
// Volumenbereich (echtes 3D-Gelaende) um Felswand und Grotte
constexpr float kVolX0 = 80.f, kVolX1 = 140.f, kVolY0 = -30.f, kVolY1 = 40.f;
}
