#include "Unreal.h"
#include "Shim.h"

const FVector FVector::ZeroVector; const FVector2D FVector2D::ZeroVector; const FQuat FQuat::Identity; const FTransform FTransform::Identity; const FKey EKeys::AnyKey(TEXT("AnyKey"));
UEngine* GEngine = nullptr; static FOutputDevice gLog; FOutputDevice* GLog = &gLog; static FTexture gWhite; FTexture* GWhiteTexture = &gWhite;
namespace shim {
	std::string narrow(const char16_t* s, size_t n) { std::string o; for (size_t i = 0; i < n; ++i) { uint32 c = s[i]; if (c >= 0xD800 && c < 0xDC00 && i + 1 < n) c = 0x10000 + ((c - 0xD800) << 10) + (uint32(s[++i]) - 0xDC00); if (c < 0x80) o += char(c); else if (c < 0x800) { o += char(0xC0 | (c >> 6)); o += char(0x80 | (c & 63)); } else if (c < 0x10000) { o += char(0xE0 | (c >> 12)); o += char(0x80 | ((c >> 6) & 63)); o += char(0x80 | (c & 63)); } else { o += char(0xF0 | (c >> 18)); o += char(0x80 | ((c >> 12) & 63)); o += char(0x80 | ((c >> 6) & 63)); o += char(0x80 | (c & 63)); } } return o; }
	std::u16string wide(const char* s) { std::u16string o; for (const auto* p = reinterpret_cast<const uint8*>(s); *p;) { uint32 c = *p++; int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0; if (n) c &= uint32(0x3F >> n); while (n-- && *p) c = (c << 6) | (*p++ & 63); if (c >= 0x10000) { c -= 0x10000; o += char16_t(0xD800 + (c >> 10)); o += char16_t(0xDC00 + (c & 1023)); } else o += char16_t(c); } return o; }
	std::set<const void*> alive; std::vector<UObject*> doomed; void doom(UObject* o) { doomed.push_back(o); }
	void sweep() { std::vector<UObject*> d; d.swap(doomed); std::sort(d.begin(), d.end()); d.erase(std::unique(d.begin(), d.end()), d.end()); for (UObject* o : d) delete o; }
	std::map<std::string, UObject*> assets; std::string saved, root; std::vector<std::string> log; bool focus = true; int loss = 0; std::vector<std::function<void()>> mail; uint32 rnd = 1; int sent = 0, lost = 0;
	void post(bool safe, APlayerController* from, std::function<void(APlayerController*)> f) { ++sent; rnd = rnd * 1664525u + 1013904223u; if (!from->twin || (!safe && int((rnd >> 16) % 100) < loss)) { ++lost; return; } TWeakObjectPtr<APlayerController> to(from->twin); mail.push_back([to, f] { if (APlayerController* c = to.Get()) f(c); }); }
	void pump() { std::vector<std::function<void()>> m; m.swap(mail); for (auto& q : m) q(); }
}
UObject::UObject() { shim::alive.insert(this); } UObject::~UObject() { shim::alive.erase(this); }
void ShimLog(const FString& t) { shim::log.push_back(t.utf8()); }
FString FPaths::ProjectDir() { return FString(shim::wide((shim::root + "/").c_str())); } FString FPaths::ProjectSavedDir() { return FString(shim::wide((shim::saved + "/").c_str())); } FString FPaths::ProjectContentDir() { return FString(shim::wide((shim::root + "/Content/").c_str())); }
bool FFileHelper::LoadFileToArray(TArray<uint8>& out, const TCHAR* f) { FILE* h = fopen(FString(f).utf8().c_str(), "rb"); if (!h) return false; int c; while ((c = fgetc(h)) != EOF) out.Add(uint8(c)); fclose(h); return true; }
bool FFileHelper::SaveArrayToFile(const TArray<uint8>& in, const TCHAR* f) { const std::filesystem::path p(FString(f).utf8()); std::error_code e; std::filesystem::create_directories(p.parent_path(), e); FILE* h = fopen(p.c_str(), "wb"); if (!h) return false; const bool ok = fwrite(in.GetData(), 1, size_t(in.Num()), h) == size_t(in.Num()); fclose(h); return ok; }
bool IFileManager::Move(const TCHAR* to, const TCHAR* from, bool, bool, bool, bool) { std::error_code e; std::filesystem::rename(FString(from).utf8(), FString(to).utf8(), e); return !e; }
bool FPackageName::DoesPackageExist(const FString& p) { return shim::assets.count(p.utf8()) > 0; } bool FApp::HasFocus() { return shim::focus; }
UObject* shim_load(const FString& path) { std::string s = path.utf8(); s = s.substr(0, s.rfind('.')); const auto i = shim::assets.find(s); return i == shim::assets.end() ? nullptr : i->second; }
UPackage* CreatePackage(const TCHAR* n) { UPackage* p = new UPackage(); p->name = FName(n); return p; }
void FAssetRegistryModule::AssetCreated(UObject* o) { shim::assets[o->outer->name.s.utf8()] = o; }
void AddShaderSourceDirectoryMapping(const FString&, const FString&) {}
UMaterial* UMaterial::GetDefaultMaterial(EMaterialDomain) { static UMaterial* m = new UMaterial(); return m; }
UMaterialInstanceDynamic* UMaterialInstanceDynamic::Create(UMaterialInterface* p, UObject* o) { auto* m = NewObject<UMaterialInstanceDynamic>(o); m->parent = p; return m; }
void UMaterialInstanceDynamic::SetScalarParameterValue(FName n, float x) { if (!std::isfinite(x)) { fprintf(stderr, "Parameter %s ist keine Zahl\n", n.s.utf8().c_str()); abort(); } f[n.s.utf8()] = x; } void UMaterialInstanceDynamic::SetVectorParameterValue(FName n, FLinearColor x) { if (!std::isfinite(x.R + x.G + x.B + x.A)) { fprintf(stderr, "Parameter %s ist keine Zahl\n", n.s.utf8().c_str()); abort(); } v[n.s.utf8()] = x; }
void UStaticMesh::finish() { if (!desc.attributes || desc.groups.size() != size_t(mats.Num())) abort(); for (size_t i = 0; i < desc.groups.size(); ++i) if (!(desc.groups[i] == mats[int32(i)].MaterialSlotName)) abort(); double r = 0; for (const FVector& p : desc.p) r = std::max(r, p.Size()); b.SphereRadius = r; for (int32 i : desc.tri) if (i < 0 || size_t(i) >= desc.vert.size()) abort(); }
bool UStaticMesh::BuildFromMeshDescriptions(const TArray<const FMeshDescription*>& d, const FBuildMeshDescriptionsParams& p) { if (d.Num() != 1 || !p.bFastBuild || p.PerLODOverrides.Num() != 1) return false; desc = *d[0]; finish(); built = true; return true; }
void UStaticMesh::Build(bool, TArray<FText>*) { if (src.Num() != 1) abort(); finish(); baked = true; }
void UActorComponent::RegisterComponent() { if (registered) abort(); registered = true; }
void USynthComponent::Start() { int32 r = 48000; NumChannels = 1; if (!Init(r)) return; rate = r; on = true; }
void UKismetProceduralMeshLibrary::GenerateBoxMesh(FVector r, TArray<FVector>& v, TArray<int32>& t, TArray<FVector>& n, TArray<FVector2D>&, TArray<FProcMeshTangent>&) { // nur die Oberseite; von aussen im Uhrzeigersinn wie in Unreal (linkshaendig)
	v = {FVector(-r.X, r.Y, r.Z), FVector(r.X, r.Y, r.Z), FVector(r.X, -r.Y, r.Z), FVector(-r.X, -r.Y, r.Z)}; for (int i = 0; i < 4; ++i) n.Add(FVector(0, 0, 1)); t = {0, 1, 3, 1, 2, 3}; }
ENetMode AActor::GetNetMode() const { return world ? world->mode : NM_Standalone; } UGameInstance* AActor::GetGameInstance() const { return world ? world->gi : nullptr; }
UGameInstance* UGameInstanceSubsystem::GetGameInstance() const { return dynamic_cast<UGameInstance*>(outer); } UWorld* UGameInstanceSubsystem::GetWorld() const { return GetGameInstance()->w; }
void APlayerController::ClientTravel(const FString& url, ETravelType, bool) { travelled = url.utf8(); }
void EKeys::GetAllKeys(TArray<FKey>& o) { for (const char* k : {"AnyKey", "W", "A", "S", "D", "E", "F", "Q", "R", "B", "C", "G", "J", "K", "M", "P", "V", "X", "Z", "One", "Two", "Three", "SpaceBar", "LeftShift", "LeftControl", "LeftAlt", "ThumbMouseButton", "ThumbMouseButton2", "PageUp", "PageDown", "Delete", "Enter", "Escape", "Up", "Down", "Left", "Right", "Tab", "BackSpace", "LeftMouseButton", "RightMouseButton", "MouseScrollUp", "MouseScrollDown", "Gamepad_FaceButton_Bottom", "Gamepad_LeftStick_Up"}) o.Add(FKey(shim::wide(k).c_str())); for (int kind = 1; kind < 6; ++kind) { FKey k(TEXT("Achse")); k.kind = kind; o.Add(k); } }
