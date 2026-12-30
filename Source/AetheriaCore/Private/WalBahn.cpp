// Bahn und Form des Himmelswals. Beides ist reine Rechnung: dieselbe Zeit gibt auf jedem Rechner dieselbe Lage.
#include "Aether/Wal.h"

namespace aether {
// ------------------------------------------------------------------ Form
static float kurve(const float (*k)[2], int n, float x) { // glatt durch die Stuetzwerte, x faellt
	if (x >= k[0][0]) return k[0][1]; if (x <= k[n - 1][0]) return k[n - 1][1]; int i = 0; while (x < k[i + 1][0]) ++i; const auto st = [&](int a) { if (a <= 0 || a >= n - 1) return 0.f; const float d0 = (k[a][1] - k[a - 1][1]) / (k[a][0] - k[a - 1][0]), d1 = (k[a + 1][1] - k[a][1]) / (k[a + 1][0] - k[a][0]); return d0 * d1 <= 0 ? 0.f : 2 * d0 * d1 / (d0 + d1); };
	const float h = k[i + 1][0] - k[i][0], t = (x - k[i][0]) / h, t2 = t * t, t3 = t2 * t; return k[i][1] * (2 * t3 - 3 * t2 + 1) + h * st(i) * (t3 - 2 * t2 + t) + k[i + 1][1] * (3 * t2 - 2 * t3) + h * st(i + 1) * (t3 - t2);
}
WalForm walForm(float x) {
	static const float B[][2] = {{34, .05f}, {33.6f, 1.5f}, {32, 3.5f}, {29, 5.5f}, {24, 7.2f}, {17, 8.2f}, {9, 8.55f}, {1, 8.55f}, {-6, 8.2f}, {-13, 6.9f}, {-19, 5.1f}, {-25, 3.4f}, {-31, 2.f}, {-34, 1.5f}};
	static const float O[][2] = {{34, -6.2f}, {33.6f, -4.9f}, {32, -3.4f}, {29, -2.f}, {24, -.8f}, {17, -.2f}, {9, 0}, {1, .1f}, {-6, 0}, {-13, -.5f}, {-19, -1.3f}, {-25, -2.3f}, {-31, -3.2f}, {-34, -3.5f}};
	static const float U[][2] = {{34, -6.4f}, {33.6f, -8.2f}, {32, -10.3f}, {29, -12.4f}, {24, -14.6f}, {17, -16.4f}, {9, -17.2f}, {1, -16.8f}, {-6, -15.3f}, {-13, -12.6f}, {-19, -9.8f}, {-25, -7.4f}, {-31, -5.6f}, {-34, -5.1f}};
	return {kurve(B, 14, x), kurve(O, 14, x), kurve(U, 14, x)};
}
static float bogen(float a, float n) { return std::pow(std::max(0.f, 1 - std::pow(a, n)), 1 / n); } // Oberseite breit und flach, Bauch rund
static float moos(float x, float y) { // sanfte Buckel auf dem Ruecken, unter Haus und Weg flacher, zum Rand hin nichts
	const float rand = smooth(17.5f, 12.f, x) * smooth(-19.f, -11.f, x) * smooth(6.6f, 4.4f, std::fabs(y)), haus = smooth(1.2f, 3.6f, std::max(std::fabs(x + 2.f) - 2.4f, std::fabs(y - 2.8f) - 1.6f)); if (rand <= 0) return 0;
	return rand * mix(.05f, 1.f, haus) * (.17f * std::sin(x * .58f + 1.1f) * std::sin(y * .71f + .5f) + .10f * std::sin(x * 1.05f - y * .83f + 2.f) + .10f);
}
V3 walHaut(float x, float w) {
	const WalForm f = walForm(x); const float s = std::sin(w), c = std::cos(w), m = f.o - (f.o - f.u) * .42f, n = c > 0 ? 2.9f : 2.2f, h = c > 0 ? f.o - m : m - f.u; // Winkel des Kreises auf den Umriss gezogen
	const float k = 1 / std::pow(std::pow(std::fabs(s), n) + std::pow(std::fabs(c), n), 1 / n); return {x, f.b * s * k, m + h * c * k + (c > 0 ? moos(x, f.b * s * k) : 0.f)};
}
float walOben(float x, float y) { const WalForm f = walForm(x); const float m = f.o - (f.o - f.u) * .42f; return m + (f.o - m) * bogen(std::min(1.f, std::fabs(y) / std::max(.01f, f.b)), 2.9f) + moos(x, y); }
static float blatt(float u, float dick) { return dick * 2.6f * (std::sqrt(std::max(0.f, u)) * .55f - .42f * u - .13f * u * u * u); } // Dicke laengs der Sehne, 0 vorn .. 1 hinten
V3 walFlosse(int seite, float s, float w) {
	const float y = 7.4f + 21.2f * s, vorn = 15.2f - 2.2f * s - 9.5f * s * s + .32f * std::sin(s * 34.f) * smooth(.12f, .3f, s) * (1 - .5f * s), tief = mix(7.4f, 5.6f, smooth(0, .3f, s)) * std::sqrt(std::max(0.f, 1 - std::pow(s, 2.6f))) + .05f, z = -10.6f - 1.6f * s + 1.1f * s * s;
	const float u = .5f - .5f * std::cos(w), d = blatt(u, mix(1.5f, .55f, std::sqrt(s)) * std::min(1.f, tief / 2.4f)); return {vorn - tief * u, y * float(seite), z + (w < kPi ? d : -d) - .5f * (u - .4f)};
}
V3 walFluke(float s, float w) {
	const float a = std::fabs(s), y = 11.2f * s, vorn = -31.6f - 7.2f * std::pow(a, 1.25f), kerbe = 1.5f * std::exp(-sqr(a / .09f)), tief = (6.4f * std::pow(std::max(0.f, 1 - std::pow(a, 2.2f)), .62f) + .06f) - kerbe * .9f, u = .5f - .5f * std::cos(w), d = blatt(u, mix(1.5f, .28f, std::sqrt(a)) * std::min(1.f, tief / 2.f));
	return {vorn - tief * u, y, -4.25f + .5f * a * a + (w < kPi ? d : -d)};
}

// ------------------------------------------------------------------ Bahn: geschlossener Spline, gleichmaessig abgefahren
constexpr float kTempo = 4.4f;
#include "WalPunkte.inl"
struct Weg { // kubischer B-Spline mit Bogenlaenge; ab und bis in Abschnitten zwischen den Stuetzpunkten
	std::vector<V3> p; bool zu = false; std::vector<float> s; int fein = 48; float L = 0;
	const V3& at(int i) const { const int n = int(p.size()); return p[size_t(zu ? ((i % n) + n) % n : std::clamp(i, 0, n - 1))]; }
	V3 ort(double u) const { const int i = int(std::floor(u)); const float t = float(u - i), t2 = t * t, t3 = t2 * t, m = 1 - t; return at(i - 1) * (m * m * m / 6) + at(i) * ((3 * t3 - 6 * t2 + 4) / 6) + at(i + 1) * ((-3 * t3 + 3 * t2 + 3 * t + 1) / 6) + at(i + 2) * (t3 / 6); }
	void mess(int a, int b) { von = a; s.assign(1, 0); double sum = 0; V3 q = ort(a); for (int i = 1; i <= (b - a) * fein; ++i) { const V3 r = ort(a + double(i) / fein); sum += dist(q, r); q = r; s.push_back(float(sum)); } L = s.back(); }
	double stelle(float l) const { const size_t i = size_t(std::clamp<ptrdiff_t>(std::upper_bound(s.begin(), s.end(), l) - s.begin(), 1, ptrdiff_t(s.size()) - 1)); return von + (double(i - 1) + double(clampf((l - s[i - 1]) / std::max(1e-5f, s[i] - s[i - 1]), 0, 1))) / fein; }
	int von = 0;
};
struct Bahn {
	Weg himmel, tal; double T, ab, an, dauer; float v1; // an: Sekunde der Runde, in der er zurueck ist
	static constexpr double kRampe = 40;
	Bahn() {
		himmel.zu = true; himmel.p.assign(std::begin(kWalHimmel), std::end(kWalHimmel)); const int n = int(himmel.p.size()); himmel.mess(0, n); T = double(himmel.L) / kTempo; ab = double(himmel.s[size_t(kWalAb * himmel.fein)]) / kTempo; an = double(himmel.s[size_t(kWalAn * himmel.fein)]) / kTempo;
		for (int i = -1; i <= 2; ++i) tal.p.push_back(himmel.at(kWalAb + i)); for (const V3& q : kWalTal) tal.p.push_back(q); for (int i = -1; i <= 2; ++i) tal.p.push_back(himmel.at(kWalAn + i)); tal.mess(1, int(tal.p.size()) - 3); // an beiden Enden dieselben vier Stuetzpunkte: der Uebergang ist nicht zu merken
		dauer = an - ab + T * std::max(1., std::round((double(tal.L) / kTempo - (an - ab)) / T)); v1 = kTempo + float((double(tal.L) - kTempo * dauer) / (dauer - kRampe));
	}
	float weg(double t) const { // gefahrene Laenge ueber dem Tal: Tempo laeuft sanft auf v1 und zurueck
		const auto rampe = [](double x) { x = std::clamp(x / kRampe, 0., 1.); return kRampe * (x * x * x - x * x * x * x * .5); }; // Integral der weichen Stufe
		const double d = v1 - kTempo; double s = kTempo * t + d * (rampe(t) + std::max(0., t - kRampe)); if (t > dauer - kRampe) s -= d * ((t - (dauer - kRampe)) - (kRampe * .5 - rampe(dauer - t))); return float(s);
	}
};
static const Bahn& bahn() { static const Bahn b; return b; }
double walRunde() { return bahn().T; } double walAb() { return bahn().ab; } double walTalzeit() { return bahn().dauer; }
static float welle(double t, double per, double ph = 0) { return float(std::sin((t / per - std::floor(t / per) + ph) * 6.283185307179586)); }
float walStoss(double t) { const float p = float(t - std::floor(t / double(kWalStoss)) * double(kWalStoss)); if (p < kWalStossLen) return smooth(0, .35f, p) * smooth(kWalStossLen, kWalStossLen - 1.1f, p); return p > kWalStoss - kWalVorher ? -(p - kWalStoss + kWalVorher) / kWalVorher : 0; }
float walSchlag(double t) { const double u = t / double(kWalSchlag); return float(u - std::floor(u)); }

FahrtLage walLage(double t, int tal, bool hoch) {
	const Bahn& B = bahn(); const double weg0 = tal > 0 ? double(tal - 1) * B.T + B.ab : 0; const auto unten = [&](double z) { return tal > 0 && z >= weg0 && z < weg0 + B.dauer; };
	const auto stelle = [&](double d) { const double z = std::max(0., t + d); if (unten(z)) return B.tal.ort(B.tal.stelle(clampf(B.weg(z - weg0), 0, B.tal.L))); return B.himmel.ort(B.himmel.stelle(clampf(float(z - std::floor(z / B.T) * B.T) * kTempo, 0, B.himmel.L))); };
	const auto wohin = [&](double d) { return norm(stelle(d + .8) - stelle(d - .8), {1, 0, 0}); }; 
	V3 p = stelle(0); const V3 f = wohin(0); const float krumm = wrapPi(yawOf(wohin(5)) - yawOf(wohin(-5))) * .1f; // rad je Sekunde
	if (hoch && unten(t)) p.z += 32.f * smooth(262.f, 205.f, p.z); p.z += .55f * welle(t, 23) + .25f * welle(t, double(kWalSchlag), .30); p.x += .4f * welle(t, 41); 
	FahrtLage l; const float nick = std::asin(clampf(f.z, -.4f, .4f)) * .5f + .012f * welle(t, double(kWalSchlag), .05), roll = clampf(krumm * 1.1f, -.055f, .055f) + .010f * welle(t, 29); l.x = {p, (qYaw(yawOf(f)) * qPitch(nick) * qRoll(-roll)).normalized()};
	const float kraft = .85f + .15f * welle(t, 97); for (int i = 1; i < kFahrtK; ++i) { const float q = float(i) / float(kFahrtK - 1); l.schwanz[i] = kraft * 2.3f * std::pow(q, 1.35f) * welle(t, double(kWalSchlag), -.16 * double(q)); l.flosse[i] = kraft * (3.1f * std::pow(q, 1.4f) * welle(t, double(kWalSchlag), .42 - .14 * double(q)) + .5f * q); }
	return l;
}
} // namespace aether
