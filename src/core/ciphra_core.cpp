// Unidade de tradução mínima do núcleo. As primitivas de comum/ são header-only;
// este arquivo existe para que ciphra_core seja uma biblioteca real e verificável (nm).
#include "comum/Prng.h"
#include "comum/TriploBuffer.h"
#include "comum/FifoSpsc.h"

namespace ciphra
{
const char* versaoCore() noexcept
{
    return "0.0.1";
}
} // namespace ciphra
