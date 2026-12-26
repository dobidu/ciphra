#pragma once

#include <juce_core/juce_core.h>

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>

// Uma thread de trabalho para as cargas de imagem e amostra (plano 05-08): o último pedido vence, o resultado é
// buscado pela message thread no timer do editor (o mesmo padrão do LeitorArquivo do 05-07). Nunca no audio thread.
namespace ciphra::cargas
{

class TarefaFundo : private juce::Thread
{
public:
    // O trabalho recebe `cancelar` (true quando outro pedido chegou ou a tarefa está sendo destruída).
    using Trabalho = std::function<std::shared_ptr<void>(const std::function<bool()>& cancelar)>;

    explicit TarefaFundo(const juce::String& nome) : juce::Thread(nome) { startThread(juce::Thread::Priority::low); }
    ~TarefaFundo() override
    {
        signalThreadShouldExit();
        notify();
        stopThread(10000);
    }

    std::uint64_t pedir(Trabalho t)
    {
        const juce::ScopedLock trava(cs_);
        pendente_ = std::move(t);
        idPendente_ = ++proximoId_;
        ocupado_.store(true, std::memory_order_release);
        notify();
        return idPendente_;
    }

    // Resultado pronto (nulo se não há) e o id do pedido que o produziu.
    std::shared_ptr<void> tomar(std::uint64_t* id = nullptr)
    {
        const juce::ScopedLock trava(cs_);
        if (id != nullptr)
            *id = idPronto_;
        return std::exchange(pronto_, nullptr);
    }

    bool ocupado() const noexcept { return ocupado_.load(std::memory_order_acquire); }
    std::uint64_t ultimoPedido() const
    {
        const juce::ScopedLock trava(cs_);
        return proximoId_;
    }

    // Testes e capturas: espera a fila esvaziar (sem message loop). Devolve false no prazo.
    bool esperar(int ms) const
    {
        const auto fim = juce::Time::getMillisecondCounterHiRes() + ms;
        while (ocupado())
        {
            if (juce::Time::getMillisecondCounterHiRes() > fim)
                return false;
            juce::Thread::sleep(1);
        }
        return true;
    }

private:
    void run() override
    {
        while (!threadShouldExit())
        {
            Trabalho t;
            std::uint64_t id = 0;
            {
                const juce::ScopedLock trava(cs_);
                if (pendente_.has_value())
                {
                    t = std::move(*pendente_);
                    pendente_.reset();
                    id = idPendente_;
                }
            }
            if (!t)
            {
                {
                    const juce::ScopedLock trava(cs_);
                    if (!pendente_.has_value())
                        ocupado_.store(false, std::memory_order_release);
                }
                wait(-1.0);
                continue;
            }
            auto cancelar = [this, id] {
                if (threadShouldExit())
                    return true;
                const juce::ScopedLock trava(cs_);
                return idPendente_ != id;
            };
            auto r = t(cancelar);
            const juce::ScopedLock trava(cs_);
            if (idPendente_ == id) // ninguém pediu de novo: entrega
            {
                pronto_ = std::move(r);
                idPronto_ = id;
            }
        }
    }

    juce::CriticalSection cs_; // message thread ↔ esta thread; nunca no audio thread
    std::optional<Trabalho> pendente_;
    std::shared_ptr<void> pronto_;
    std::uint64_t proximoId_ = 0, idPendente_ = 0, idPronto_ = 0;
    std::atomic<bool> ocupado_{false};
};

} // namespace ciphra::cargas
