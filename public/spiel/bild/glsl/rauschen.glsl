// Rauschen wie Shaders/AetherCommon.ush, aber aus Tabellen: ein Texel traegt alle Eckwerte einer Zelle, der Verlauf bleibt gerechnet (keine Treppen).
// Um den Ursprung (Zellen bis +-RAUSCH_N/2, raeumlich +-RAUSCH_M/2) stehen dieselben Zahlen wie in Unreal, dahinter wiederholt sich die Tabelle: Flecken, Adern und Wege liegen am selben Ort.
// OHNE_TAFEL rechnet wie Unreal, nur zum Vergleichen.
#define float2 vec2
#define float3 vec3
#define float4 vec4
#define lerp mix
#define frac fract
#define saturate(x) clamp(x, 0.0, 1.0)
#define atan2(y, x) atan(y, x)
#ifdef ECKEN
#define fwidth(x) 0.0
#define ddx(x) 0.0
#define ddy(x) 0.0
#else
#define ddx dFdx
#define ddy dFdy
#endif
#include <AeMix>
#include <AeHash>
#include <AeHash3>
#ifdef OHNE_TAFEL
#include <AeNoise>
#include <AeNoise3>
#else
uniform sampler2D uRauschen; // RAUSCH_N x RAUSCH_N, RGBA8: (i,j) (i+1,j) (i,j+1) (i+1,j+1)
float AeZelle(ivec2 c, vec2 f) { vec4 h = texelFetch(uRauschen, c & ivec2(RAUSCH_N - 1), 0); vec2 m = mix(h.xz, h.yw, f.x); return mix(m.x, m.y, f.y); }
float AeNoise(vec2 p) { vec2 i = floor(p), f = p - i; return AeZelle(ivec2(i), f * f * (3.0 - 2.0 * f)); }
uniform highp usampler3D uRauschen3; // RAUSCH_M hoch 3, RGBA16UI: je Kanal eine Ecke wie oben, unteres Byte Schicht k, oberes k+1. Ein Zugriff statt acht Rechnungen
float AeNoise3(vec3 p) { vec3 i = floor(p), f = p - i; f = f * f * (3.0 - 2.0 * f); uvec4 t = texelFetch(uRauschen3, ivec3(i) & ivec3(RAUSCH_M - 1), 0); vec4 h = mix(vec4(t & 255u), vec4(t >> 8u), f.z) / 255.0; vec2 m = mix(h.xz, h.yw, f.x); return mix(m.x, m.y, f.y); }
#endif
#include <AeFbm3>
#include <AeFbm>
#include <AeStep>
#include <AeSight>
#include <AeLine>
#include <AeFine>
#include <AeSeam>
#include <AeBrush>
#include <AeGust>
#include <AePlates>
#include <AeAshCover>
#include <AeRift>
#include <AeKern>
#include <AeKernrauschen>
#include <AeKernfbm>
#include <AeLand>
#include <AeDrift>
#include <AeIceField>
#include <AeCrevasse>
#include <AeTrack>
#include <AeRootRun>
#include <AeReef>
#include <AePan>
#include <AeYardang>
#include <AeStoneRun>
#include <AeBog>
#include <AeRipple>
#include <AePebbles>
#include <AeTufts>
#include <AeBanked>
#include <AeLeaves>
#include <AeThorn>
#include <AeRampart>
#include <AeGlassPlate>
#include <AeGlassField>
#include <AeGully>
#include <AeShardRim>
