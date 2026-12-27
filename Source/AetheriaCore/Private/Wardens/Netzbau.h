// Netze der Hueter in Haeppchen: ein Bau haelt nach jedem Stueck an (co_yield) und geht beim naechsten Bild weiter. So entsteht ein Hueter,
// waehrend man auf ihn zugeht, ohne dass ein Bild haengt. Fertige Netze gehoeren dem, der sie gerade braucht: laesst der letzte los, wird der Speicher frei.
#pragma once
#include "Aether/Skin.h"
#include <coroutine>
#include <memory>
#include <utility>

namespace aether {
struct Netzbau {
	struct promise_type {
		std::shared_ptr<const SkinMesh> netz;
		Netzbau get_return_object() { return Netzbau(std::coroutine_handle<promise_type>::from_promise(*this)); }
		std::suspend_always initial_suspend() noexcept { return {}; } std::suspend_always final_suspend() noexcept { return {}; } std::suspend_always yield_value(int) noexcept { return {}; }
		void return_value(std::shared_ptr<const SkinMesh> m) { netz = std::move(m); } void unhandled_exception() noexcept {}
	};
	Netzbau() = default; explicit Netzbau(std::coroutine_handle<promise_type> x) : h(x) {} Netzbau(Netzbau&& o) noexcept : h(std::exchange(o.h, nullptr)) {} Netzbau& operator=(Netzbau&& o) noexcept { std::swap(h, o.h); return *this; } ~Netzbau() { if (h) h.destroy(); }
	bool laeuft() const { return bool(h); }
	std::shared_ptr<const SkinMesh> weiter() { h.resume(); return h.done() ? std::move(h.promise().netz) : nullptr; } // ein Haeppchen; das Netz, wenn es das letzte war
private:
	std::coroutine_handle<promise_type> h;
};
// Das eine Netz dieses Namens: das vorhandene, solange es jemand haelt, sonst neu gebaut. Der Bau bekommt seine Angaben als Kopie, er kann den Rufer ueberleben.
// Innerhalb von wardenVorbau geht es nur ein Haeppchen weiter, und solange das Netz nicht fertig ist, kommt nullptr.
std::shared_ptr<const SkinMesh> netzWeiter(const char* name, Netzbau (*neu)(const void*), const void* angaben);
template<class F> std::shared_ptr<const SkinMesh> gemeinsam(const char* name, F neu) { return netzWeiter(name, [](const void* f) { return (*static_cast<const F*>(f))(); }, &neu); }
struct Netzstand { int da = 0; size_t bytes = 0; /* Ecken und Dreiecke aller lebenden Netze */ int amStueck = 0; /* so oft musste eines ohne Vorlauf fertig werden */ }; Netzstand netzstand(); // fuer Pruefungen und Messungen
} // namespace aether
