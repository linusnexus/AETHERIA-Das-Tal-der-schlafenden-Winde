// Verzeichnis der Filme mit eigener Regie.
#include "Regie.h"

namespace aether {
const std::vector<FilmRegie>& filmRegien() { static const std::vector<FilmRegie> v = {}; return v; }
} // namespace aether
