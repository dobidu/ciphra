#pragma once

// Guarda de alocação para testes (base 17 §4; skill plugin-test-harness, passo 3; base 20 A1).
//
// Substitui operator new/delete globais no executável de teste. Cada alocação feita por uma
// thread marcada como RT (ScopedThreadRt) incrementa um contador atômico global.
// Teste típico:
//     ciphra::teste::ScopedThreadRt rt;   // marca a thread atual
//     const auto antes = ciphra::teste::alocacoesRt();
//     modulo.process(...);
//     REQUIRE(ciphra::teste::alocacoesRt() == antes);
//
// Exatamente uma unidade de tradução do executável define CIPHRA_RT_ALLOC_GUARD_IMPLEMENTACAO
// antes de incluir este arquivo (definições das substituições de operator new/delete).

#include <atomic>
#include <cstddef>
#include <cstdint>

namespace ciphra::teste
{
// false quando um sanitizer (TSan/ASan) já substitui operator new/delete: nesse build as
// substituições abaixo ficam desligadas e os contadores ficam em 0. A contagem de alocações
// é verificada no build normal; o build TSan verifica data races (plano 00-01, AC-2).
#ifdef CIPHRA_SANITIZER_SUBSTITUI_NEW
inline constexpr bool guardaAtiva = false;
#else
inline constexpr bool guardaAtiva = true;
#endif

std::uint64_t alocacoesRt() noexcept;
std::uint64_t alocacoesTotais() noexcept;
void marcarThreadRt(bool rt) noexcept;
std::uint64_t bytesNestaThread() noexcept; // plano 06-01: bytes pedidos a operator new pela thread que chama

class ScopedThreadRt
{
public:
    ScopedThreadRt() noexcept { marcarThreadRt(true); }
    ~ScopedThreadRt() { marcarThreadRt(false); }
    ScopedThreadRt(const ScopedThreadRt&) = delete;
    ScopedThreadRt& operator=(const ScopedThreadRt&) = delete;
};
} // namespace ciphra::teste

#ifdef CIPHRA_RT_ALLOC_GUARD_IMPLEMENTACAO

#include <cstdlib>
#if defined(_WIN32)
#include <malloc.h> // _aligned_malloc / _aligned_free
#endif
#include <new>

// GCC ≥ 11 emite -Wmismatched-new-delete ao inlinar new/delete substituídos sobre malloc/free:
// aqui o pareamento malloc↔free é intencional (as substituições são o próprio alocador).
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmismatched-new-delete"
#endif

namespace ciphra::teste
{
namespace detalhe
{
inline std::atomic<std::uint64_t> contadorRt{0};
inline std::atomic<std::uint64_t> contadorTotal{0};
inline thread_local bool threadRt = false;
inline thread_local std::uint64_t bytesThread = 0; // plano 06-01 (RT-26): bytes pedidos por esta thread

inline void registrar() noexcept
{
    contadorTotal.fetch_add(1, std::memory_order_relaxed);
    if (threadRt)
        contadorRt.fetch_add(1, std::memory_order_relaxed);
}

inline void* alocar(std::size_t n) noexcept
{
    registrar();
    bytesThread += n;
    return std::malloc(n == 0 ? 1 : n);
}

inline void* alocarAlinhado(std::size_t n, std::size_t alinhamento) noexcept
{
    registrar();
    bytesThread += n;
    if (alinhamento < sizeof(void*))
        alinhamento = sizeof(void*);
    const std::size_t arredondado = ((n == 0 ? 1 : n) + alinhamento - 1) / alinhamento * alinhamento;
#if defined(_WIN32)
    // O CRT da Microsoft não tem std::aligned_alloc (C11/C++17): _aligned_malloc, liberado por _aligned_free
    // nas sobrecargas alinhadas de operator delete abaixo (plano 06-06, build MSVC).
    return _aligned_malloc(arredondado, alinhamento);
#else
    return std::aligned_alloc(alinhamento, arredondado);
#endif
}

inline void liberarAlinhado(void* p) noexcept
{
#if defined(_WIN32)
    _aligned_free(p);
#else
    std::free(p);
#endif
}
} // namespace detalhe

std::uint64_t alocacoesRt() noexcept { return detalhe::contadorRt.load(std::memory_order_relaxed); }
std::uint64_t alocacoesTotais() noexcept { return detalhe::contadorTotal.load(std::memory_order_relaxed); }
void marcarThreadRt(bool rt) noexcept { detalhe::threadRt = rt; }
std::uint64_t bytesNestaThread() noexcept { return detalhe::bytesThread; }
} // namespace ciphra::teste

#ifndef CIPHRA_SANITIZER_SUBSTITUI_NEW

void* operator new(std::size_t n)
{
    if (void* p = ciphra::teste::detalhe::alocar(n))
        return p;
    throw std::bad_alloc();
}
void* operator new[](std::size_t n)
{
    if (void* p = ciphra::teste::detalhe::alocar(n))
        return p;
    throw std::bad_alloc();
}
void* operator new(std::size_t n, const std::nothrow_t&) noexcept { return ciphra::teste::detalhe::alocar(n); }
void* operator new[](std::size_t n, const std::nothrow_t&) noexcept { return ciphra::teste::detalhe::alocar(n); }
void* operator new(std::size_t n, std::align_val_t a)
{
    if (void* p = ciphra::teste::detalhe::alocarAlinhado(n, static_cast<std::size_t>(a)))
        return p;
    throw std::bad_alloc();
}
void* operator new[](std::size_t n, std::align_val_t a)
{
    if (void* p = ciphra::teste::detalhe::alocarAlinhado(n, static_cast<std::size_t>(a)))
        return p;
    throw std::bad_alloc();
}
void* operator new(std::size_t n, std::align_val_t a, const std::nothrow_t&) noexcept
{
    return ciphra::teste::detalhe::alocarAlinhado(n, static_cast<std::size_t>(a));
}
void* operator new[](std::size_t n, std::align_val_t a, const std::nothrow_t&) noexcept
{
    return ciphra::teste::detalhe::alocarAlinhado(n, static_cast<std::size_t>(a));
}

void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }
void operator delete(void* p, const std::nothrow_t&) noexcept { std::free(p); }
void operator delete[](void* p, const std::nothrow_t&) noexcept { std::free(p); }
void operator delete(void* p, std::align_val_t) noexcept { ciphra::teste::detalhe::liberarAlinhado(p); }
void operator delete[](void* p, std::align_val_t) noexcept { ciphra::teste::detalhe::liberarAlinhado(p); }
void operator delete(void* p, std::size_t, std::align_val_t) noexcept { ciphra::teste::detalhe::liberarAlinhado(p); }
void operator delete[](void* p, std::size_t, std::align_val_t) noexcept { ciphra::teste::detalhe::liberarAlinhado(p); }
void operator delete(void* p, std::align_val_t, const std::nothrow_t&) noexcept { ciphra::teste::detalhe::liberarAlinhado(p); }
void operator delete[](void* p, std::align_val_t, const std::nothrow_t&) noexcept { ciphra::teste::detalhe::liberarAlinhado(p); }

#endif // CIPHRA_SANITIZER_SUBSTITUI_NEW

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif

#endif // CIPHRA_RT_ALLOC_GUARD_IMPLEMENTACAO
