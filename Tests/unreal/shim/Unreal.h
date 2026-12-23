// Nachbau der Unreal-Teile, die Source/Aetheria benutzt. Damit laesst sich die Schicht ohne Engine streng uebersetzen und
// ausfuehren. Signaturen nach Epics Dokumentation; was dort fehlt, fehlt auch hier. Kein Ersatz fuer einen echten Build.
#pragma once
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <functional>
#include <future>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <thread>
#include <type_traits>
#include <vector>

using int8 = int8_t; using uint8 = uint8_t; using int16 = int16_t; using uint16 = uint16_t; using int32 = int32_t; using uint32 = uint32_t; using int64 = long long; using uint64 = unsigned long long; using TCHAR = char16_t; using ANSICHAR = char;
#define TEXT(x) u##x
#define MAX_uint32 0xffffffffu
#define UE_PI 3.1415926535897932f
// Makros, die Unreal ueberall sichtbar macht: der Kern darf keinen dieser Namen benutzen
#define PI (3.1415926535897932f)
#define HALF_PI (1.57079632679f)
#define INV_PI (0.31830988618f)
#define SMALL_NUMBER (1.e-8f)
#define KINDA_SMALL_NUMBER (1.e-4f)
#define BIG_NUMBER (3.4e+38f)
#define DELTA (0.00001f)
#define check(e) { if (!(e)) abort(); }
#define checkf(e, ...) { if (!(e)) abort(); }
#define verify(e) { if (!(e)) abort(); }
#define ensure(e) (!!(e))
#define LIKELY(x) (x)
#define UNLIKELY(x) (x)
#define IN
#define OUT
#define INDEX_NONE -1
#define UE_SMALL_NUMBER 1.e-8f
#define FORCEINLINE inline
#define PLATFORM_SOCKETSUBSYSTEM FName(TEXT("Fake"))
#define WITH_EDITOR 1
#define UPROPERTY(...)
#define UFUNCTION(...)
#define UCLASS(...)
#define USTRUCT(...)
#define AETHERIA_API
#define SHIM_JOIN2(a, b, c) a##b##c
#define SHIM_JOIN(a, b, c) SHIM_JOIN2(a, b, c)
#define GENERATED_BODY() SHIM_JOIN(CURRENT_FILE_ID, _, __LINE__)
#define IMPLEMENT_MODULE(c, n)
#define IMPLEMENT_PRIMARY_GAME_MODULE(c, n, s)
#define LOCTEXT(k, t) FText::FromString(TEXT(t))
#define UE_LOG(cat, level, fmt, ...) ShimLog(FString::Printf(fmt, ##__VA_ARGS__))

namespace shim { std::string narrow(const char16_t* s, size_t n); std::u16string wide(const char* s); }

// ---------------------------------------------------------------- Behaelter
template <class T> class TArray {
public:
	std::vector<std::conditional_t<std::is_same_v<T, bool>, uint8, T>> d;
	TArray() = default; TArray(std::initializer_list<T> l) : d(l) {} TArray(const TArray&) = default; TArray(TArray&&) noexcept = default; TArray& operator=(const TArray&) = default; TArray& operator=(TArray&&) noexcept = default;
	int32 Num() const { return int32(d.size()); } bool IsValidIndex(int32 i) const { return i >= 0 && i < Num(); }
	int32 Add(const T& x) { d.push_back(x); return Num() - 1; } int32 Add(T&& x) { d.push_back(std::move(x)); return Num() - 1; } int32 AddUnique(const T& x) { for (int32 i = 0; i < Num(); ++i) if (d[size_t(i)] == x) return i; return Add(x); }
	T& AddDefaulted_GetRef() { d.emplace_back(); return d.back(); } int32 AddDefaulted(int32 n = 1) { d.resize(d.size() + size_t(n)); return Num() - n; }
	void Append(const T* p, int32 n) { d.insert(d.end(), p, p + n); }
	void Reset(int32 = 0) { d.clear(); } void Empty(int32 = 0) { d.clear(); } void SetNum(int32 n) { d.resize(size_t(n)); } void SetNumUninitialized(int32 n) { static_assert(std::is_trivially_destructible_v<T>); d.resize(size_t(n)); } void SetNumZeroed(int32 n) { d.resize(size_t(n)); }
	T* GetData() { return d.data(); } const T* GetData() const { return d.data(); } T& Last() { return d.back(); }
	int32 Remove(const T& x) { const size_t n = d.size(); d.erase(std::remove(d.begin(), d.end(), x), d.end()); return int32(n - d.size()); }
	T& operator[](int32 i) { if (!IsValidIndex(i)) { fprintf(stderr, "TArray: Index %d von %d\n", i, Num()); abort(); } return d[size_t(i)]; } const T& operator[](int32 i) const { return const_cast<TArray*>(this)->operator[](i); }
	auto begin() { return d.begin(); } auto end() { return d.end(); } auto begin() const { return d.begin(); } auto end() const { return d.end(); }
	bool operator==(const TArray& o) const { return d == o.d; }
};
template <class T> class TArrayView { public: T* p; int32 n; TArrayView(T* P, int32 N) : p(P), n(N) {} };
template <class K, class V> struct TPair { K Key; V Value; };
template <class K, class V> class TMap {
public:
	std::vector<TPair<K, V>> d; V& Add(const K& k, const V& v) { if (V* f = Find(k)) { *f = v; return *f; } d.push_back({k, v}); return d.back().Value; }
	V* Find(const K& k) { for (auto& q : d) if (q.Key == k) return &q.Value; return nullptr; } const V* Find(const K& k) const { return const_cast<TMap*>(this)->Find(k); }
	int32 Remove(const K& k) { for (size_t i = 0; i < d.size(); ++i) if (d[i].Key == k) { d.erase(d.begin() + long(i)); return 1; } return 0; } void Reset() { d.clear(); } int32 Num() const { return int32(d.size()); }
	auto begin() const { return d.begin(); } auto end() const { return d.end(); }
};
template <class T> std::remove_reference_t<T>&& MoveTemp(T&& x) { static_assert(std::is_lvalue_reference_v<T> && !std::is_const_v<std::remove_reference_t<T>>, "MoveTemp auf const oder rvalue"); return static_cast<std::remove_reference_t<T>&&>(x); }

struct FMemory { static void Memzero(void* p, size_t n) { memset(p, 0, n); } };
struct FChar { static bool IsAlnum(TCHAR c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); } };

class FString {
public:
	std::u16string s; FString() = default; FString(const TCHAR* p) : s(p ? p : u"") {} explicit FString(const std::u16string& q) : s(q) {}
	const TCHAR* operator*() const { return s.c_str(); } int32 Len() const { return int32(s.size()); } bool IsEmpty() const { return s.empty(); } void Reset(int32 = 0) { s.clear(); } FString& AppendChar(TCHAR c) { s += c; return *this; }
	friend FString operator+(const FString& a, const FString& b) { return FString(a.s + b.s); } friend FString operator+(const TCHAR* a, const FString& b) { return FString(a + b.s); } friend FString operator+(const FString& a, const TCHAR* b) { return FString(a.s + b); }
	friend FString operator/(const FString& a, const FString& b) { return FString(a.s + (a.s.empty() || a.s.back() == u'/' ? u"" : u"/") + b.s); } friend FString operator/(const FString& a, const TCHAR* b) { return a / FString(b); }
	bool StartsWith(const TCHAR* p) const { return s.rfind(p, 0) == 0; } FString RightChop(int32 n) const { return FString(s.substr(std::min(s.size(), size_t(n)))); }
	bool Split(const FString& at, FString* l, FString* r) const { const size_t k = s.find(at.s); if (k == std::u16string::npos) return false; const FString L(s.substr(0, k)), R(s.substr(k + at.s.size())); if (l) *l = L; if (r) *r = R; return true; }
	template <class A> int32 ParseIntoArray(A& out, const TCHAR* at, bool cull = true) const { const std::u16string d(at); size_t a = 0; for (;;) { const size_t k = s.find(d, a); const std::u16string t = s.substr(a, k == std::u16string::npos ? k : k - a); if (!cull || !t.empty()) out.Add(FString(t)); if (k == std::u16string::npos) return out.Num(); a = k + d.size(); } }
	bool operator==(const FString& o) const { return s == o.s; } bool operator==(const TCHAR* o) const { return s == o; } bool operator<(const FString& o) const { return s < o.s; } bool Contains(const TCHAR* p) const { return s.find(p) != std::u16string::npos; }
	auto begin() { return s.begin(); } auto end() { return s.end(); } static FString ChrN(int32 n, TCHAR c) { return FString(std::u16string(size_t(n), c)); }
	template <class... A> static FString Printf(const TCHAR* f, A... a) { static_assert((std::is_trivially_copyable_v<A> && ...), "Printf braucht *Text"); return Format(f, a...); }
	std::string utf8() const { return shim::narrow(s.data(), s.size()); }
private:
	static FString Format(const TCHAR* f, ...) { std::u16string o; va_list v; va_start(v, f); for (; *f; ++f) { if (*f != u'%') { o += *f; continue; } std::string q = "%"; while (*++f && !strchr("sdfuXx%", int(*f))) q += char(*f); q += char(*f); if (*f == u'%') { o += u'%'; continue; } if (*f == u's') { o += va_arg(v, const TCHAR*); continue; } char b[64]; if (*f == u'f') snprintf(b, sizeof b, q.c_str(), va_arg(v, double)); else snprintf(b, sizeof b, q.c_str(), va_arg(v, int)); o += shim::wide(b); } va_end(v); return FString(o); }
};
struct FTCHARToUTF8 { std::string s; explicit FTCHARToUTF8(const TCHAR* p) : s(shim::narrow(p, std::char_traits<char16_t>::length(p))) {} const ANSICHAR* Get() const { return s.c_str(); } int32 Length() const { return int32(s.size()); } };
#define UTF8_TO_TCHAR(p) (shim::wide(p).c_str())
void ShimLog(const FString& t);
class FName { public: FString s; FName() = default; FName(const TCHAR* p) : s(p) {} bool operator==(const FName& o) const { return s == o.s; } };
class FText { public: FString s; static FText FromString(const FString& t) { FText q; q.s = t; return q; } static FText FromString(const TCHAR* t) { return FromString(FString(t)); } };

// ---------------------------------------------------------------- Mathematik
struct FMath {
	template <class T> static T Max(T a, T b) { return a > b ? a : b; } template <class T> static T Min(T a, T b) { return a < b ? a : b; } template <class T> static T Max3(T a, T b, T c) { return Max(a, Max(b, c)); } template <class T> static T Clamp(T v, T a, T b) { return v < a ? a : v > b ? b : v; } template <class T> static T Abs(T v) { return v < 0 ? -v : v; }
	static float Sqrt(float v) { return std::sqrt(v); } static float Pow(float a, float b) { return std::pow(a, b); } static float Log2(float v) { return std::log2(v); } static double Fmod(double a, double b) { return std::fmod(a, b); } static float FloorToFloat(float v) { return std::floor(v); } static int32 RoundToInt32(float v) { return int32(std::floor(v + .5f)); } static double RoundToDouble(double v) { return std::floor(v + .5); }
	template <class T> static T Lerp(const T& a, const T& b, float k) { return a + (b - a) * k; }
};
struct FRotator { double Pitch = 0, Yaw = 0, Roll = 0; };
struct FVector2D { double X = 0, Y = 0; FVector2D() = default; FVector2D(double x, double y) : X(x), Y(y) {} static double Distance(const FVector2D& a, const FVector2D& b) { return std::hypot(a.X - b.X, a.Y - b.Y); } static const FVector2D ZeroVector; };
struct FVector {
	double X = 0, Y = 0, Z = 0; FVector() = default; explicit FVector(double v) : X(v), Y(v), Z(v) {} FVector(double x, double y, double z) : X(x), Y(y), Z(z) {} static const FVector ZeroVector;
	FVector operator-(const FVector& o) const { return {X - o.X, Y - o.Y, Z - o.Z}; } FVector operator+(const FVector& o) const { return {X + o.X, Y + o.Y, Z + o.Z}; } FVector operator*(double k) const { return {X * k, Y * k, Z * k}; }
	static double DotProduct(const FVector& a, const FVector& b) { return a.X * b.X + a.Y * b.Y + a.Z * b.Z; } static FVector CrossProduct(const FVector& a, const FVector& b) { return {a.Y * b.Z - a.Z * b.Y, a.Z * b.X - a.X * b.Z, a.X * b.Y - a.Y * b.X}; } double Size() const { return std::sqrt(DotProduct(*this, *this)); }
	FVector GetSafeNormal(double tol = 1e-8, const FVector& zero = FVector::ZeroVector) const { const double n = DotProduct(*this, *this); return n < tol ? zero : *this * (1 / std::sqrt(n)); }
	FRotator Rotation() const { return {std::atan2(Z, std::hypot(X, Y)) * 57.29577951308232, std::atan2(Y, X) * 57.29577951308232, 0}; }
};
struct FVector4 { double X, Y, Z, W; FVector4(double x = 0, double y = 0, double z = 0, double w = 1) : X(x), Y(y), Z(z), W(w) {} };
struct FColor { uint8 B = 0, G = 0, R = 0, A = 0; FColor() = default; FColor(uint8 r, uint8 g, uint8 b, uint8 a = 255) : B(b), G(g), R(r), A(a) {} };
struct FLinearColor { float R = 0, G = 0, B = 0, A = 0; FLinearColor() = default; constexpr FLinearColor(float r, float g, float b, float a = 1.f) : R(r), G(g), B(b), A(a) {} explicit FLinearColor(const FColor& c) { auto f = [](uint8 v) { const float x = float(v) / 255.f; return x <= .04045f ? x / 12.92f : std::pow((x + .055f) / 1.055f, 2.4f); }; R = f(c.R); G = f(c.G); B = f(c.B); A = float(c.A) / 255.f; }
	FLinearColor operator+(const FLinearColor& o) const { return {R + o.R, G + o.G, B + o.B, A + o.A}; } FLinearColor operator-(const FLinearColor& o) const { return {R - o.R, G - o.G, B - o.B, A - o.A}; } FLinearColor operator*(float k) const { return {R * k, G * k, B * k, A * k}; } FLinearColor operator/(float k) const { return *this * (1 / k); }
	FColor ToFColor(bool srgb) const { auto f = [srgb](float v) { v = std::min(1.f, std::max(0.f, v)); if (srgb) v = v <= .0031308f ? v * 12.92f : 1.055f * std::pow(v, 1 / 2.4f) - .055f; return uint8(std::floor(v * 255.999f)); }; return {f(R), f(G), f(B), uint8(A * 255.999f)}; } };
struct FVector4f { float X, Y, Z, W; FVector4f(float x = 0, float y = 0, float z = 0, float w = 1) : X(x), Y(y), Z(z), W(w) {} FVector4f(const FLinearColor& c) : X(c.R), Y(c.G), Z(c.B), W(c.A) {} };
struct FQuat { double X = 0, Y = 0, Z = 0, W = 1; FQuat() = default; FQuat(double x, double y, double z, double w) : X(x), Y(y), Z(z), W(w) {} FQuat GetNormalized() const { const double n = std::sqrt(X * X + Y * Y + Z * Z + W * W); return {X / n, Y / n, Z / n, W / n}; } static const FQuat Identity;
	FVector RotateVector(const FVector& v) const { const FVector q(X, Y, Z), t = FVector::CrossProduct(q, v) * 2; return v + t * W + FVector::CrossProduct(q, t); }
	FRotator Rotator() const { const double s = Z * X - W * Y, yy = 2 * (W * Z + X * Y), yx = 1 - 2 * (Y * Y + Z * Z), k = 57.29577951308232; if (s < -.4999995) return {-90, std::atan2(yy, yx) * k, 0}; if (s > .4999995) return {90, std::atan2(yy, yx) * k, 0}; return {std::asin(2 * s) * k, std::atan2(yy, yx) * k, std::atan2(-2 * (W * X + Y * Z), 1 - 2 * (X * X + Y * Y)) * k}; } };
struct FTransform { FQuat Q; FVector T, S{1.0}; FTransform() = default; FTransform(const FQuat& q, const FVector& t, const FVector& s = FVector(1.0)) : Q(q), T(t), S(s) {} static const FTransform Identity; };
struct FBoxSphereBounds { FVector Origin, BoxExtent; double SphereRadius = 0; };

// ---------------------------------------------------------------- Zeiger, Aufgaben
template <class T> class TUniquePtr { public: std::unique_ptr<T> p; TUniquePtr() = default; TUniquePtr(std::nullptr_t) {} bool IsValid() const { return bool(p); } T* Get() const { return p.get(); } T* operator->() const { return p.get(); } T& operator*() const { return *p; } explicit operator bool() const { return bool(p); } void Reset() { p.reset(); } };
template <class T, class... A> TUniquePtr<T> MakeUnique(A&&... a) { TUniquePtr<T> q; q.p = std::make_unique<T>(std::forward<A>(a)...); return q; }
enum class ESPMode : uint8 { NotThreadSafe, ThreadSafe };
template <class T, ESPMode M = ESPMode::ThreadSafe> class TSharedPtr { public: std::shared_ptr<T> p; TSharedPtr() = default; template <class U> TSharedPtr(const TSharedPtr<U, M>& o) : p(o.p) {} bool IsValid() const { return bool(p); } explicit operator bool() const { return bool(p); } T* operator->() const { return p.get(); } T& operator*() const { return *p; } void Reset() { p.reset(); } };
template <class T, ESPMode M = ESPMode::ThreadSafe, class... A> TSharedPtr<T, M> MakeShared(A&&... a) { TSharedPtr<T, M> q; q.p = std::make_shared<T>(std::forward<A>(a)...); return q; }
template <class T> class TSharedRef { public: std::shared_ptr<T> p; T* operator->() const { return p.get(); } };
template <class T> class TFunction; template <class R, class... A> class TFunction<R(A...)> : public std::function<R(A...)> { public: using std::function<R(A...)>::function; };
template <class T> class TFuture { public: std::future<T> f; TFuture() = default; TFuture(std::future<T>&& q) : f(std::move(q)) {} bool IsValid() const { return f.valid(); } bool IsReady() const { return f.wait_for(std::chrono::seconds(0)) == std::future_status::ready; } void Wait() const { f.wait(); } };
enum class EAsyncExecution { TaskGraph, Thread, ThreadPool };
template <class F> auto Async(EAsyncExecution, F&& f) { return TFuture<decltype(f())>(std::async(std::launch::async, std::forward<F>(f))); }
template <class T> struct TObjectPtr { T* p = nullptr; TObjectPtr() = default; TObjectPtr(std::nullptr_t) {} TObjectPtr(T* q) : p(q) {} operator T*() const { return p; } T* operator->() const { return p; } T& operator*() const { return *p; } T* Get() const { return p; } };
template <class T> struct TSubclassOf { class UClass* c = nullptr; TSubclassOf() = default; TSubclassOf(UClass* q) : c(q) {} TSubclassOf(std::nullptr_t) {} operator UClass*() const { return c; } };
template <class T> struct TEnumAsByte { T v{}; TEnumAsByte() = default; TEnumAsByte(T q) : v(q) {} operator T() const { return v; } };

// ---------------------------------------------------------------- Objekte
class UClass { public: const char* name; std::function<class UObject*()> make; };
class FSubsystemCollectionBase {};
struct FObjectInitializer { static const FObjectInitializer& Get() { static FObjectInitializer o; return o; } };
class UObject { public: using ThisClass = UObject; UObject* outer = nullptr; FName name; bool dead = false; UObject(); virtual ~UObject(); UObject* GetOuter() const { return outer; } virtual class UWorld* GetWorld() const { return outer ? outer->GetWorld() : nullptr; } bool MarkPackageDirty() const { return true; } FString GetName() const { return name.s; } static UClass* StaticClass() { static UClass c{"UObject", nullptr}; return &c; } };
namespace shim { extern std::set<const void*> alive; void doom(UObject* o); void sweep(); inline UObject* spawnOuter = nullptr; } // alive: fuer schwache Zeiger
template <class T> struct TWeakObjectPtr { T* p = nullptr; TWeakObjectPtr() = default; TWeakObjectPtr(T* q) : p(q) {} TWeakObjectPtr& operator=(T* q) { p = q; return *this; } T* Get() const { return p && shim::alive.count(static_cast<const UObject*>(p)) && !p->dead ? p : nullptr; } };
class UPackage : public UObject {};
enum EObjectFlags { RF_NoFlags = 0, RF_Public = 1, RF_Standalone = 2 , RF_Transient = 0x40 }; inline EObjectFlags operator|(EObjectFlags a, EObjectFlags b) { return EObjectFlags(int(a) | int(b)); }
UPackage* CreatePackage(const TCHAR* n);
template <class T> T* NewObject(UObject* outer, FName name = FName(), EObjectFlags = RF_NoFlags) { T* o; if constexpr (std::is_constructible_v<T, const FObjectInitializer&>) o = new T(FObjectInitializer::Get()); else o = new T(); o->outer = outer; o->name = name; return o; }
UObject* shim_load(const FString& path);
template <class T> T* LoadObject(UObject*, const TCHAR* path) { return dynamic_cast<T*>(shim_load(FString(path))); }
template <class T, class F> T* Cast(F* o) { return o ? dynamic_cast<T*>(const_cast<std::remove_const_t<F>*>(o)) : nullptr; }

// ---------------------------------------------------------------- Dateien, Zeit, Ausgabe
struct FPaths { static FString ProjectDir(); static FString ProjectSavedDir(); static FString ProjectContentDir(); static bool FileExists(const FString& f) { return std::filesystem::exists(f.utf8()); } static bool DirectoryExists(const FString& f) { return std::filesystem::is_directory(f.utf8()); } static FString Combine(const FString& a, const TCHAR* b) { return a / b; } static FString ConvertRelativePathToFull(const FString& p) { return p; } };
struct FFileHelper { static bool LoadFileToArray(TArray<uint8>& out, const TCHAR* f); static bool SaveArrayToFile(const TArray<uint8>& in, const TCHAR* f); };
class IFileManager { public: static IFileManager& Get() { static IFileManager m; return m; } bool Move(const TCHAR* to, const TCHAR* from, bool replace = true, bool even = false, bool attr = false, bool noRetry = false); };
struct FPackageName { static bool DoesPackageExist(const FString& p); };
struct FPlatformTime { static double Seconds() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); } };
struct FApp { static bool HasFocus(); };
namespace shim { inline std::u16string cmd; inline std::vector<std::string> shots; inline int exits = 0; }
struct FCommandLine { static const TCHAR* Get() { return shim::cmd.c_str(); } };
struct FCString { static float Atof(const TCHAR* p) { return float(atof(FString(p).utf8().c_str())); } };
struct FParse { static bool Value(const TCHAR* in, const TCHAR* match, FString& out, bool stop = true) { const std::u16string t(in); size_t k = t.find(match); if (k == std::u16string::npos) return false; k += std::char_traits<char16_t>::length(match); out = FString(t.substr(k, t.find_first_of(stop ? u",) \r\n\t" : u" \r\n\t", k) - k)); return true; } };
struct FScreenshotRequest { static void RequestScreenshot(const FString& f, bool, bool) { shim::shots.push_back(f.utf8()); } };
struct FPlatformMisc { static void RequestExit(bool) { ++shim::exits; } };
class FOutputDevice {}; extern FOutputDevice* GLog;
class FScopedSlowTask { public: FScopedSlowTask(float, const FText&) {} void MakeDialog(bool = false) {} void EnterProgressFrame(float = 1.f, const FText& = FText()) {} };
struct FModuleManager {}; class IModuleInterface { public: virtual ~IModuleInterface() = default; virtual void StartupModule() {} }; class FDefaultGameModuleImpl {};
void AddShaderSourceDirectoryMapping(const FString& v, const FString& d);
class FDelegateHandle { public: int id = 0; };
template <class... A> class TMulti { public: std::vector<std::pair<int, std::function<void(A...)>>> f; int n = 0; template <class T> FDelegateHandle AddUObject(T* o, void (T::*m)(A...)) { f.push_back({++n, [o, m](A... a) { (o->*m)(a...); }}); FDelegateHandle h; h.id = n; return h; } bool Remove(FDelegateHandle h) { const size_t k = f.size(); f.erase(std::remove_if(f.begin(), f.end(), [&](auto& q) { return q.first == h.id; }), f.end()); return f.size() < k; } void Broadcast(A... a) { auto c = f; for (auto& q : c) q.second(a...); } };

// ---------------------------------------------------------------- Netz
enum ENetMode { NM_Standalone, NM_DedicatedServer, NM_ListenServer, NM_Client, NM_MAX }; enum ETravelType : int { TRAVEL_Absolute, TRAVEL_Partial, TRAVEL_Relative, TRAVEL_MAX };
namespace ENetworkFailure { enum Type { ConnectionLost, ConnectionTimeout, PendingConnectionFailure }; } namespace ETravelFailure { enum Type { NoLevel, InvalidURL }; }
class UNetDriver; class FInternetAddr { public: FString ToString(bool) const { return FString(TEXT("192.168.0.7")); } };
class ISocketSubsystem { public: static ISocketSubsystem* Get(const FName&) { static ISocketSubsystem s; return &s; } TSharedRef<FInternetAddr> GetLocalHostAddr(FOutputDevice&, bool& all) { all = false; TSharedRef<FInternetAddr> r; r.p = std::make_shared<FInternetAddr>(); return r; } };

// ---------------------------------------------------------------- Netze und Materialien
enum EMaterialDomain { MD_Surface, MD_PostProcess };
class UMaterialInterface : public UObject { public: static UClass* StaticClass() { static UClass c{"UMaterialInterface", nullptr}; return &c; } };
class UMaterial : public UMaterialInterface { public: static UMaterial* GetDefaultMaterial(EMaterialDomain); };
class UMaterialInstanceDynamic : public UMaterialInterface { public: UMaterialInterface* parent = nullptr; std::map<std::string, FLinearColor> v; std::map<std::string, float> f; static UMaterialInstanceDynamic* Create(UMaterialInterface* p, UObject* o); void SetScalarParameterValue(FName n, float x); void SetVectorParameterValue(FName n, FLinearColor x); };
struct FVertexID { int32 i = -1; bool operator==(const FVertexID& o) const { return i == o.i; } }; struct FVertexInstanceID { int32 i = -1; bool operator==(const FVertexInstanceID& o) const { return i == o.i; } }; struct FPolygonGroupID { int32 i = -1; }; struct FTriangleID { int32 i = -1; };
struct FMeshDescription { bool attributes = false; std::vector<FVector> p, n; std::vector<FVector2D> uv; std::vector<FVector4f> c; std::vector<int32> vert, tri, group; std::vector<FName> groups; };
struct FStaticMeshAttributes { FMeshDescription& m; explicit FStaticMeshAttributes(FMeshDescription& M) : m(M) {} void Register(bool = false) { m.attributes = true; } };
struct FMeshDescriptionBuilder { FMeshDescription* m = nullptr; void SetMeshDescription(FMeshDescription* q) { m = q; } void SetNumUVLayers(int32) {} FVertexID AppendVertex(const FVector& v) { m->p.push_back(v); return {int32(m->p.size()) - 1}; } FVertexInstanceID AppendInstance(const FVertexID& v) { m->vert.push_back(v.i); m->n.emplace_back(); m->uv.emplace_back(); m->c.emplace_back(); return {int32(m->vert.size()) - 1}; } FPolygonGroupID AppendPolygonGroup(const FName n = FName()) { m->groups.push_back(n); return {int32(m->groups.size()) - 1}; }
	FTriangleID AppendTriangle(const FVertexInstanceID& a, const FVertexInstanceID& b, const FVertexInstanceID& c, const FPolygonGroupID& g) { m->tri.insert(m->tri.end(), {a.i, b.i, c.i}); m->group.push_back(g.i); return {int32(m->group.size()) - 1}; } void SetInstanceTangentSpace(const FVertexInstanceID& i, const FVector& n, const FVector&, float) { m->n[size_t(i.i)] = n; } void SetInstanceUV(const FVertexInstanceID& i, const FVector2D& u, int32 = 0) { m->uv[size_t(i.i)] = u; } void SetInstanceColor(const FVertexInstanceID& i, const FVector4f& c) { m->c[size_t(i.i)] = c; } };
struct FStaticMaterial { UMaterialInterface* MaterialInterface = nullptr; FName MaterialSlotName; FStaticMaterial() = default; FStaticMaterial(UMaterialInterface* m, FName a = FName(), FName = FName(), UMaterialInterface* = nullptr) : MaterialInterface(m), MaterialSlotName(a) {} };
struct FMeshBuildSettings { uint8 bRecomputeNormals = 1, bRecomputeTangents = 1, bGenerateLightmapUVs = 1, bUseFullPrecisionUVs = 0, bRemoveDegenerates = 1; }; struct FStaticMeshSourceModel { FMeshBuildSettings BuildSettings; };
class UStaticMesh : public UObject {
public:
	struct FBuildMeshDescriptionsLODParams { bool bUseHighPrecisionTangentBasis = false, bUseFullPrecisionUVs = false; }; struct FBuildMeshDescriptionsParams { bool bMarkPackageDirty, bUseHashAsGuid, bBuildSimpleCollision, bCommitMeshDescription, bFastBuild, bAllowCpuAccess; FBuildMeshDescriptionsParams() : bMarkPackageDirty(true), bUseHashAsGuid(false), bBuildSimpleCollision(false), bCommitMeshDescription(true), bFastBuild(false), bAllowCpuAccess(false) {} TArray<FBuildMeshDescriptionsLODParams> PerLODOverrides; }; struct FCommitMeshDescriptionParams {};
	FMeshDescription desc; TArray<FStaticMaterial> mats; bool built = false, baked = false; FBoxSphereBounds b; TArray<FStaticMeshSourceModel> src; static UClass* StaticClass() { static UClass c{"UStaticMesh", nullptr}; return &c; }
	bool BuildFromMeshDescriptions(const TArray<const FMeshDescription*>& d, const FBuildMeshDescriptionsParams& p = FBuildMeshDescriptionsParams()); FMeshDescription* CreateMeshDescription(int32) { return &desc; } void CommitMeshDescription(int32, const FCommitMeshDescriptionParams& = FCommitMeshDescriptionParams()) {} FStaticMeshSourceModel& AddSourceModel() { return src.AddDefaulted_GetRef(); } TArray<FStaticMaterial>& GetStaticMaterials() { return mats; } FBoxSphereBounds GetBounds() const { return b; } void Build(bool = false, TArray<FText>* = nullptr);
	void finish();
};
struct FAssetRegistryModule { static void AssetCreated(UObject* o); };

// ---------------------------------------------------------------- Bestandteile
namespace EComponentMobility { enum Type { Static, Stationary, Movable }; } namespace ECollisionEnabled { enum Type { NoCollision }; } namespace EEndPlayReason { enum Type { Destroyed, LevelTransition, EndPlayInEditor, RemovedFromWorld, Quit }; }
class UActorComponent : public UObject { public: bool registered = false, bAutoActivate = false; void RegisterComponent(); virtual void DestroyComponent(bool = false) { registered = false; dead = true; shim::doom(this); } void MarkRenderStateDirty() {} };
class USceneComponent : public UActorComponent { public: EComponentMobility::Type mob = EComponentMobility::Movable; USceneComponent* parent = nullptr; FVector loc; FQuat rot; FRotator rr; FVector scl{1.0}; bool vis = true; void moved() const { if (registered && mob == EComponentMobility::Static) { fprintf(stderr, "statischer Bestandteil bewegt\n"); abort(); } }
	void SetMobility(EComponentMobility::Type m) { mob = m; } void SetupAttachment(USceneComponent* p) { if (registered) { fprintf(stderr, "SetupAttachment nach RegisterComponent\n"); abort(); } parent = p; } void SetWorldLocation(const FVector& v) { moved(); loc = v; } void SetWorldRotation(const FRotator& r) { moved(); rr = r; } void SetWorldLocationAndRotation(const FVector& v, const FQuat& q) { moved(); loc = v; rot = q; } void SetWorldTransform(const FTransform& t) { moved(); loc = t.T; rot = t.Q; scl = t.S; } void SetWorldScale3D(const FVector& s) { moved(); scl = s; } void SetVisibility(bool v, bool = false) { vis = v; } bool IsVisible() const { return vis; } };
class UPrimitiveComponent : public USceneComponent { public: std::vector<UMaterialInterface*> mat; bool shadow = true; virtual void SetMaterial(int32 i, UMaterialInterface* m) { if (size_t(i) >= mat.size()) mat.resize(size_t(i) + 1); mat[size_t(i)] = m; } void SetCollisionEnabled(ECollisionEnabled::Type) {} void SetGenerateOverlapEvents(bool) {} void SetCanEverAffectNavigation(bool) {} void SetCastShadow(bool s) { shadow = s; } };
class UStaticMeshComponent : public UPrimitiveComponent { public: UStaticMesh* mesh = nullptr; virtual bool SetStaticMesh(UStaticMesh* m) { if (registered && mob == EComponentMobility::Static) abort(); mesh = m; return true; } };
class UInstancedStaticMeshComponent : public UStaticMeshComponent { public: TArray<FTransform> at; std::vector<float> data; int32 NumCustomDataFloats = 0; int32 cullA = 0, cullB = 0; virtual void SetNumCustomDataFloats(int32 n) { NumCustomDataFloats = n; } void SetCullDistances(int32 a, int32 b) { cullA = a; cullB = b; } virtual TArray<int32> AddInstances(const TArray<FTransform>& t, bool, bool = false, bool = true) { for (auto& x : t) at.Add(x); data.resize(size_t(at.Num() * NumCustomDataFloats)); return {}; } virtual bool SetCustomData(int32 i, TArrayView<const float> v, bool = false) { if (v.n != NumCustomDataFloats) abort(); std::copy(v.p, v.p + v.n, data.begin() + i * v.n); return true; } };
class UHierarchicalInstancedStaticMeshComponent : public UInstancedStaticMeshComponent {};
struct FProcMeshTangent { FVector TangentX; bool bFlipTangentY = false; };
class UProceduralMeshComponent : public UPrimitiveComponent {
public:
	struct Sec { TArray<FVector> p, n; TArray<int32> t; TArray<FVector2D> uv, uv1; TArray<FColor> c; }; std::vector<Sec> s; bool bUseAsyncCooking = false; int created = 0, updated = 0;
	void CreateMeshSection(int32 i, const TArray<FVector>& p, const TArray<int32>& t, const TArray<FVector>& n, const TArray<FVector2D>& a, const TArray<FVector2D>& b, const TArray<FVector2D>&, const TArray<FVector2D>&, const TArray<FColor>& c, const TArray<FProcMeshTangent>&, bool) { if (size_t(i) >= s.size()) s.resize(size_t(i) + 1); s[size_t(i)] = {p, n, t, a, b, c}; ++created; for (int32 q : t) if (!p.IsValidIndex(q)) abort(); if (n.Num() != p.Num() || c.Num() != p.Num() || a.Num() != p.Num() || (b.Num() && b.Num() != p.Num())) abort(); }
	void UpdateMeshSection(int32 i, const TArray<FVector>& p, const TArray<FVector>& n, const TArray<FVector2D>& a, const TArray<FVector2D>& b, const TArray<FVector2D>&, const TArray<FVector2D>&, const TArray<FColor>& c, const TArray<FProcMeshTangent>&) { Sec& q = s.at(size_t(i)); if (q.p.Num() != p.Num()) abort(); q.p = p; q.n = n; q.uv = a; q.uv1 = b; q.c = c; ++updated; } void ClearAllMeshSections() { s.clear(); }
};
class UKismetProceduralMeshLibrary { public: static void GenerateBoxMesh(FVector r, TArray<FVector>& v, TArray<int32>& t, TArray<FVector>& n, TArray<FVector2D>& uv, TArray<FProcMeshTangent>& g); };
enum class ELightUnits : uint8 { Unitless, Candelas, Lumens };
class ULightComponentBase : public USceneComponent { public: float Intensity = 0; bool shadows = true; void SetCastShadows(bool b) { shadows = b; } };
class ULightComponent : public ULightComponentBase { public: FLinearColor col; void SetIntensity(float v) { if (!(v >= 0) || !std::isfinite(v)) abort(); Intensity = v; } void SetLightColor(FLinearColor c, bool = true) { if (!std::isfinite(c.R + c.G + c.B)) abort(); col = c; } void SetEnableLightShaftBloom(bool) {} void SetBloomScale(float) {} };
class ULocalLightComponent : public ULightComponent { public: float AttenuationRadius = 0; ELightUnits unit = ELightUnits::Unitless; void SetAttenuationRadius(float r) { AttenuationRadius = r; } void SetIntensityUnits(ELightUnits u) { unit = u; } }; class UPointLightComponent : public ULocalLightComponent { public: void SetSourceRadius(float) {} };
class UDirectionalLightComponent : public ULightComponent { public: float LightSourceAngle = .5f; void SetAtmosphereSunLight(bool) {} };
class USkyLightComponent : public ULightComponentBase { public: bool bRealTimeCapture = false, bLowerHemisphereIsBlack = true; void SetIntensity(float v) { Intensity = v; } };
class UExponentialHeightFogComponent : public USceneComponent { public: float den = 0; FLinearColor col; void SetFogDensity(float v) { den = v; } void SetFogHeightFalloff(float) {} void SetFogInscatteringColor(FLinearColor c) { col = c; } };
enum EAutoExposureMethod : int { AEM_Histogram, AEM_Basic, AEM_Manual, AEM_MAX };
struct FPostProcessSettings { uint8 bOverride_AutoExposureMethod : 1, bOverride_AutoExposureBias : 1, bOverride_AutoExposureApplyPhysicalCameraExposure : 1, bOverride_BloomIntensity : 1, bOverride_VignetteIntensity : 1, bOverride_MotionBlurAmount : 1, bOverride_ColorSaturation : 1, bOverride_FilmSlope : 1, bOverride_FilmToe : 1; TEnumAsByte<EAutoExposureMethod> AutoExposureMethod; float AutoExposureBias = 1; uint32 AutoExposureApplyPhysicalCameraExposure : 1; float BloomIntensity = 0, VignetteIntensity = 0, MotionBlurAmount = 0, FilmSlope = 0, FilmToe = 0; FVector4 ColorSaturation; std::vector<UObject*> blend; void AddBlendable(UObject* o, float) { blend.push_back(o); } };
class UPostProcessComponent : public USceneComponent { public: FPostProcessSettings Settings; bool bUnbound = false; };
class USynthComponent : public USceneComponent { public: int32 NumChannels = 1; uint8 bAllowSpatialization : 1; bool on = false; USynthComponent(const FObjectInitializer& = FObjectInitializer::Get()) : bAllowSpatialization(1) {} void Start(); void Stop() { on = false; } int32 rate = 48000; std::vector<float> pull(int frames) { std::vector<float> o(size_t(frames * NumChannels)); if (on) OnGenerateAudio(o.data(), int32(o.size())); return o; } protected: virtual bool Init(int32&) { return true; } virtual int32 OnGenerateAudio(float*, int32) { return 0; } };

// ---------------------------------------------------------------- Akteure
struct FKey { FString n; FKey() = default; FKey(const TCHAR* p) : n(p) {} FString ToString() const { return n; } bool operator==(const FKey& o) const { return n == o.n; } bool operator!=(const FKey& o) const { return !(*this == o); } int kind = 0; bool IsAxis1D() const { return kind == 1; } bool IsAxis2D() const { return kind == 2; } bool IsAxis3D() const { return kind == 3; } bool IsTouch() const { return kind == 4; } bool IsVirtual() const { return kind == 5; } };
struct EKeys { static const FKey AnyKey; static void GetAllKeys(TArray<FKey>& o); }; namespace EControllerAnalogStick { enum Type { CAS_LeftStick, CAS_RightStick }; }
enum class ESpawnActorCollisionHandlingMethod : uint8 { Undefined, AlwaysSpawn };
struct FActorSpawnParameters { class AActor* Owner = nullptr; ESpawnActorCollisionHandlingMethod SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::Undefined; };
struct FActorTickFunction { bool bCanEverTick = false; };
class AActor : public UObject { public: FActorTickFunction PrimaryActorTick; bool bReplicates = false; USceneComponent* root = nullptr; AActor* owner = nullptr; UWorld* world = nullptr; AActor() { world = nullptr; } UWorld* GetWorld() const override { return world; } USceneComponent* GetRootComponent() const { return root; } bool SetRootComponent(USceneComponent* c) { root = c; return true; } template <class T> T* CreateDefaultSubobject(FName n) { T* c = NewObject<T>(this, n); return c; } virtual void EndPlay(const EEndPlayReason::Type) {} ENetMode GetNetMode() const; class UGameInstance* GetGameInstance() const; static UClass* StaticClass() { static UClass c{"AActor", nullptr}; return &c; } };
class APawn : public AActor {}; class ASpectatorPawn : public APawn {};
struct FMinimalViewInfo { FVector Location; FRotator Rotation; float FOV = 90; uint32 bConstrainAspectRatio : 1; }; struct FTViewTarget { FMinimalViewInfo POV; };
class APlayerController;
class APlayerCameraManager : public AActor { public: APlayerController* pc = nullptr; virtual APlayerController* GetOwningPlayerController() const { return pc; } FMinimalViewInfo view(float dt) { FTViewTarget t; UpdateViewTarget(t, dt); return t.POV; } static UClass* StaticClass() { static UClass c{"APlayerCameraManager", nullptr}; return &c; } protected: virtual void UpdateViewTarget(FTViewTarget&, float) {} };
struct FInputModeDataBase { int k = 0; }; enum class EMouseLockMode : uint8 { DoNotLock }; struct FInputModeGameOnly : FInputModeDataBase { FInputModeGameOnly() { k = 1; } }; struct FInputModeGameAndUI : FInputModeDataBase { FInputModeGameAndUI() { k = 2; } FInputModeGameAndUI& SetHideCursorDuringCapture(bool) { return *this; } FInputModeGameAndUI& SetLockMouseToViewportBehavior(EMouseLockMode) { return *this; } };
class AHUD; class UCanvas;
class APlayerController : public AActor { public: TSubclassOf<APlayerCameraManager> PlayerCameraManagerClass; uint32 bShowMouseCursor : 1; std::set<std::string> jp, jr; FVector2D md, mp, st[2]; bool local = true; int mode = 0; int32 vw = 1920, vh = 1080; std::string travelled; APlayerCameraManager* PlayerCameraManager = nullptr; AHUD* MyHUD = nullptr; APlayerController* twin = nullptr;
	bool IsLocalController() const { return local; } virtual void PlayerTick(float) {} bool WasInputKeyJustPressed(FKey k) const { return jp.count(k.n.utf8()) > 0; } bool WasInputKeyJustReleased(FKey k) const { return jr.count(k.n.utf8()) > 0; } void GetInputMouseDelta(float& x, float& y) const { x = float(md.X); y = float(md.Y); } void GetInputAnalogStickState(EControllerAnalogStick::Type w, float& x, float& y) const { x = float(st[w].X); y = float(st[w].Y); } bool GetMousePosition(float& x, float& y) const { x = float(mp.X); y = float(mp.Y); return true; } void GetViewportSize(int32& x, int32& y) const { x = vw; y = vh; } virtual void SetInputMode(const FInputModeDataBase& m) { mode = m.k; } void ClientTravel(const FString& url, ETravelType, bool = false); static UClass* StaticClass() { static UClass c{"APlayerController", nullptr}; return &c; } };
class AHUD : public AActor { public: UCanvas* Canvas = nullptr; APlayerController* pc = nullptr; APlayerController* GetOwningPlayerController() const { return pc; } virtual void DrawHUD() {} static UClass* StaticClass() { static UClass c{"AHUD", nullptr}; return &c; } };
class AGameModeBase : public AActor { public: TSubclassOf<APlayerController> PlayerControllerClass; TSubclassOf<AHUD> HUDClass; TSubclassOf<APawn> DefaultPawnClass; TSubclassOf<ASpectatorPawn> SpectatorClass; virtual void HandleStartingNewPlayer_Implementation(APlayerController*) {} };
class UGameInstance; class UGameInstanceSubsystem : public UObject { public: virtual void Initialize(FSubsystemCollectionBase&) {} virtual void Deinitialize() {} UGameInstance* GetGameInstance() const; UWorld* GetWorld() const override; };
class UWorld : public UObject { public: ENetMode mode = NM_Standalone; UGameInstance* gi = nullptr; float dt = 1.f / 60.f; std::vector<AActor*> actors; ENetMode GetNetMode() const { return mode; } UGameInstance* GetGameInstance() const { return gi; } UWorld* GetWorld() const override { return const_cast<UWorld*>(this); } float GetDeltaSeconds() const { return dt; } template <class T> T* SpawnActor(UClass*, const FTransform&, const FActorSpawnParameters& p = FActorSpawnParameters()) { T* a = new T(); a->world = this; a->owner = p.Owner; actors.push_back(a); return a; } };
class UGameInstance : public UObject { public: UWorld* w = nullptr; UGameInstanceSubsystem* sub = nullptr; bool canHost = true; std::string open; bool quit = false; virtual bool EnableListenServer(bool b, int32 = 0) { if (b && canHost) w->mode = NM_ListenServer; return canHost; } template <class T> T* GetSubsystem() const { return dynamic_cast<T*>(sub); } UWorld* GetWorld() const override { return w; } };
class UBlueprintFunctionLibrary : public UObject {};
class UGameplayStatics { public: static void OpenLevel(const UObject* w, FName n, bool = true, FString = FString()) { w->GetWorld()->GetGameInstance()->open = n.s.utf8(); } }; namespace EQuitPreference { enum Type { Quit }; } class UKismetSystemLibrary { public: static void QuitGame(const UObject* w, APlayerController*, EQuitPreference::Type, bool) { w->GetWorld()->GetGameInstance()->quit = true; } };
class UEngine : public UObject { public: TMulti<UWorld*, UNetDriver*, ENetworkFailure::Type, const FString&> nf; TMulti<UWorld*, ETravelFailure::Type, const FString&> tf; auto& OnNetworkFailure() { return nf; } auto& OnTravelFailure() { return tf; } }; extern UEngine* GEngine;
class FViewport; class UGameViewportClient : public UObject { public: UGameInstance* gi = nullptr; UGameInstance* GetGameInstance() const { return gi; } virtual bool InputChar(FViewport*, int32, TCHAR) { return false; } };

namespace shim { void post(bool safe, APlayerController* from, std::function<void(APlayerController*)> f); void pump(); } // Fernaufrufe kommen erst mit dem naechsten Bild an

// ---------------------------------------------------------------- Zeichenflaeche
class FTexture {}; extern FTexture* GWhiteTexture; enum ESimpleElementBlendMode { SE_BLEND_Opaque, SE_BLEND_Masked, SE_BLEND_Translucent };
enum class EFontHinting : uint8 { Default }; enum class EFontLoadingPolicy : uint8 { LazyLoad }; enum class EFontCacheType : uint8 { Offline, Runtime }; inline const FName NAME_None;
struct FTypeface { std::string file; FTypeface& AppendFont(const FName&, FString f, const EFontHinting, const EFontLoadingPolicy) { file = f.utf8(); return *this; } }; struct FCompositeFont { FTypeface DefaultTypeface; };
class UFont : public UObject { public: EFontCacheType FontCacheType = EFontCacheType::Offline; FCompositeFont composite; FCompositeFont& GetMutableInternalCompositeFont() { return composite; } };
struct FSlateFontInfo { const UObject* FontObject; std::string file; float size; FSlateFontInfo(const UObject* f, const float s) : FontObject(f), size(s) { if (auto* u = dynamic_cast<const UFont*>(f)) if (u->FontCacheType == EFontCacheType::Runtime) file = u->composite.DefaultTypeface.file; } FSlateFontInfo(TSharedPtr<const FCompositeFont> f, const float s) : FontObject(nullptr), file(f->DefaultTypeface.file), size(s) {} };
struct FCanvasUVTri { FVector2D V0_Pos, V0_UV; FLinearColor V0_Color; FVector2D V1_Pos, V1_UV; FLinearColor V1_Color; FVector2D V2_Pos, V2_UV; FLinearColor V2_Color; };
class FCanvasItem { public: ESimpleElementBlendMode BlendMode = SE_BLEND_Opaque; virtual ~FCanvasItem() = default; }; class FCanvasTileItem : public FCanvasItem { public: FCanvasTileItem(const FVector2D&, const FVector2D&, const FLinearColor&) {} };
class FCanvasTriangleItem : public FCanvasItem { public: TArray<FCanvasUVTri> TriangleList; FCanvasTriangleItem(const TArray<FCanvasUVTri>& t, const FTexture*) : TriangleList(t) {} }; class FCanvasTextItem : public FCanvasItem { public: std::string t; FSlateFontInfo f; FVector2D p; FCanvasTextItem(const FVector2D& P, const FText& T, const FSlateFontInfo& F, const FLinearColor&) : t(T.s.utf8()), f(F), p(P) {} };
class UCanvas : public UObject { public: int32 SizeX = 1920, SizeY = 1080; int tris = 0; std::vector<FCanvasTextItem> text; void DrawItem(FCanvasItem& i) { if (auto* t = dynamic_cast<FCanvasTriangleItem*>(&i)) tris += t->TriangleList.Num(); if (auto* t = dynamic_cast<FCanvasTextItem*>(&i)) if (t->f.FontObject && !t->f.file.empty()) text.push_back(*t); /* wie FCanvasTextItem::HasValidText: ohne UFont faellt der Text lautlos weg */ } bool has(const char* q) const { for (auto& x : text) if (x.t.find(q) != std::string::npos) return true; return false; } };
