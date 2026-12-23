// Attrappe der Unreal-Umgebung fuer die HLSL-Pruefung: nur die Namen, die AetherUnreal.ush und die Custom-Knoten benutzen.
struct FMaterialPixelParameters { float4 SvPosition; };
#ifdef VERTEX
#endif
float DDX(float v) { return ddx(v); } float2 DDX(float2 v) { return ddx(v); } float3 DDX(float3 v) { return ddx(v); }
float DDY(float v) { return ddy(v); } float2 DDY(float2 v) { return ddy(v); } float3 DDY(float3 v) { return ddy(v); }
struct FView { float4 BufferSizeAndInvSize; float4 ViewSizeAndInvSize; float OneOverPreExposure; };
static const FView View = { float4(1920, 1080, 1.0 / 1920, 1.0 / 1080), float4(1920, 1080, 1.0 / 1920, 1.0 / 1080), 1.0 };
Texture2D FakeScene : register(t0); SamplerState FakeSampler : register(s0);
float4 SceneTextureLookup(float2 UV, int Id, bool Filtered) { return FakeScene.SampleLevel(FakeSampler, UV, 0) + Id; }
float2 GetDefaultSceneTextureUV(FMaterialPixelParameters P, uint Id) { return P.SvPosition.xy * View.BufferSizeAndInvSize.zw; }
float2 GetViewportUV(FMaterialPixelParameters P) { return P.SvPosition.xy * View.ViewSizeAndInvSize.zw; }
