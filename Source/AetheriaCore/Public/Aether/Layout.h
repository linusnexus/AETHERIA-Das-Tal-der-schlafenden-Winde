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
constexpr V3 kLetters{3.f, 36.45f, 24.72f}; // Schnur mit den Briefen, quer unter der Decke der Lagerhalle
constexpr V3 kStore{3.f, 37.f, 22.2f};
constexpr V3 kCarp{-19.f, 27.f, 21.3f};
constexpr V3 kHome{-4.f, 58.f, 25.6f};
constexpr V3 kTower{165.f, -125.f, 126.f};
constexpr V3 kSquare{4.f, 21.f, 21.9f};
constexpr V3 kPool{86.f, 0.f, 22.f};
constexpr V3 kStall{-3.5f, 17.5f, 21.76f}; constexpr float kStallYaw = 2.356f; // Marktstand am Dorfplatz, die Kundschaft steht auf der Seite -Y
constexpr V3 kLure{55.f, -19.2f, 23.28f}; // Feuerstelle am Erlenrain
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
// Suedufer: Toepferei (Ofenhaus um 180 Grad gedreht, Tuer nach Westen), Flaschenofen, Lehmgrube am Bach
constexpr V3 kPott{15.f, -13.f, 21.5f};
constexpr float kPottF1 = 3.f;                 // Trockenboden und Kammer
constexpr V3 kBath{-8.8f, -13.6f, 20.35f};       // Badehaus westlich des Suedwegs, Bodenhoehe innen
constexpr V3 kKiln{6.4f, -9.6f, 21.5f};
constexpr float kKilnR = 2.05f, kKilnTop = 6.3f;
constexpr V3 kKilnMouth{7.5f, -7.7f, 22.05f};  // Schuerloch, zeigt zum Dorf
constexpr V3 kClay{13.2f, -2.9f, 19.9f};
constexpr V3 kThrow{15.55f, -10.35f, 21.5f};   // Toepferscheibe am Nordfenster
// Oberhalb des Lagers: Erdkeller im Hang und Garten
constexpr V3 kKeller{5.5f, 50.6f, 25.3f};
constexpr V3 kTrough{5.5f, 52.75f, 25.95f};    // Eistrog
constexpr V3 kBeet{13.6f, 48.2f, 25.6f};
constexpr V3 kKiteGrotto{113.7f, 13.9f, 28.75f}; // Drachen im Gitter
constexpr V3 kGateMid{114.5f, 15.3f, 28.4f};
constexpr V3 kUpA{22.f, 14.f, 24.f}, kUpB{150.f, -118.f, 150.f}; // Aufwind Dorf -> Turm
// Alter Saeumerstollen durch die Felswand: Mund am Talboden, Seilkammer mit Kluft, Wetterschleuse, Treppenschacht aufs Hochplateau
constexpr float kAdZ = 23.6f;                      // Sohle vom Mund bis zum Schacht
constexpr V3 kAdMouth{98.6f, -17.f, kAdZ}, kAdRub{102.4f, -17.1f, kAdZ}, kAdHall{112.7f, -17.5f, kAdZ}, kAdGate{122.4f, -17.5f, kAdZ};
constexpr float kRiftW = 109.2f, kRiftE = 116.2f, kRiftWater = 17.6f; // Kanten der Kluft und Wasserspiegel darin
constexpr V3 kShaftC{129.f, -17.5f, kAdZ};
constexpr float kShaftR = 6.f, kShaftTop = 71.6f, kStairIn = 4.3f;     // Halbmesser, Oberkante, innerer Rand der Treppe
constexpr float kCloudSea = -14.f;
constexpr float kWorldR = 285.f;
// Volumenbereich (echtes 3D-Gelaende) um Felswand und Grotte
constexpr float kVolX0 = 80.f, kVolX1 = 140.f, kVolY0 = -30.f, kVolY1 = 40.f;
}
