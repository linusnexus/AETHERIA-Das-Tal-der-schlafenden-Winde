// Rauschen wie Shaders/AetherCommon.ush, aber aus einer Tabelle: ein Texel traegt die vier Eckwerte einer Zelle, der Verlauf bleibt gerechnet (keine Treppen).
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
float AeNoise3(vec3 p) { vec3 i = floor(p), f = p - i; f = f * f * (3.0 - 2.0 * f); ivec2 c = ivec2(i.xy) + int(i.z) * ivec2(37, 17); return mix(AeZelle(c, f.xy), AeZelle(c + ivec2(37, 17), f.xy), f.z); }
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
