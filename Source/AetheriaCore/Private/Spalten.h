// Merkt sich je Grundriss (x, y), was nicht von der Hoehe abhaengt. Der Weltbau fragt dieselben Stellen in vielen Hoehen; eine kleine Tafel genuegt, wer verdraengt wird, rechnet neu.
#pragma once
#include <bit>
#include <cstddef>
#include <cstdint>

namespace aether {
template <class S, size_t N = 1024> struct Spalten { // S braucht x und y und muss leer etwas anderes tragen als jede Stelle der Welt
	S tafel[N]; static_assert((N & (N - 1)) == 0);
	template <class F> const S& at(float x, float y, uint32_t art, F&& rechne) { // rechne(S&) fuellt den Rest
		const uint32_t h = (std::bit_cast<uint32_t>(x) * 2654435761u) ^ (std::bit_cast<uint32_t>(y) * 2246822519u) ^ art * 40503u; S& s = tafel[(h ^ h >> 15) & (N - 1)]; if (s.x != x || s.y != y || s.art != art) { s.x = x; s.y = y; s.art = art; rechne(s); } return s;
	}
};
} // namespace aether
