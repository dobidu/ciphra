#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "tinta/Chave.h"

#include <memory>
#include <vector>

// Parâmetros automatizáveis do CIPHRA (docs/PARAMS.md, normativo). Plano 05-01.
// IDs = strings estáveis de PARAMS (base 16 §4); ParameterID com versionHint 1.
// Escolhas na ordem da tabela de PARAMS: nunca reordenar depois do release (base 16 §4).
namespace ciphra::plugin
{

inline constexpr int VERSAO_PARAMETROS = 1;

namespace id
{
// QUEDA
inline constexpr const char* quedaModo = "queda.modo";
inline constexpr const char* quedaDuracao = "queda.duracao";
inline constexpr const char* quedaSync = "queda.sync";
inline constexpr const char* quedaRestituicao = "queda.restituicao";
inline constexpr const char* quedaPeso = "queda.peso";
inline constexpr const char* quedaDeriva = "queda.deriva";
inline constexpr const char* quedaMesaAmp = "queda.mesa_amp";
inline constexpr const char* quedaMesaBeta = "queda.mesa_beta";
inline constexpr const char* quedaQuant = "queda.quant";
inline constexpr const char* quedaGrade = "queda.grade";
inline constexpr const char* quedaCurva = "queda.curva";
inline constexpr const char* quedaFaixaDb = "queda.faixa_db";
inline constexpr const char* quedaInverter = "queda.inverter";
inline constexpr const char* quedaGatilho = "queda.gatilho";
inline constexpr const char* quedaPadrao = "queda.padrao";
inline constexpr const char* quedaDtMin = "queda.dt_min";
inline constexpr const char* quedaSemente = "queda.semente";
inline constexpr const char* quedaZonas = "queda.zonas";
// GOLPE
inline constexpr const char* golpeLigado = "golpe.ligado";
inline constexpr const char* golpeAfinacao = "golpe.afinacao";
inline constexpr const char* golpeVarCents = "golpe.var_cents";
inline constexpr const char* golpeVarInicioMs = "golpe.var_inicio_ms";
inline constexpr const char* golpeLpBase = "golpe.lp_base";
inline constexpr const char* golpeLpVel = "golpe.lp_vel";
inline constexpr const char* golpeGanho = "golpe.ganho";
// TINTA
inline constexpr const char* tintaModo = "tinta.modo";
inline constexpr const char* tintaChaveN1 = "tinta.chave_n1";
inline constexpr const char* tintaM = "tinta.m";
inline constexpr const char* tintaFLo = "tinta.f_lo";
inline constexpr const char* tintaLinhas = "tinta.linhas";
inline constexpr const char* tintaColunasPorS = "tinta.colunas_por_s";
inline constexpr const char* tintaBrilho = "tinta.brilho";
inline constexpr const char* tintaVeu = "tinta.veu";
inline constexpr const char* tintaPincel = "tinta.pincel";
inline constexpr const char* tintaBandaBp = "tinta.banda_bp";
inline constexpr const char* tintaInicio = "tinta.inicio";
inline constexpr const char* tintaLoop = "tinta.loop";
inline constexpr const char* tintaSementeFase = "tinta.semente_fase";
inline constexpr const char* tintaPortador = "tinta.portador";
// Saída
inline constexpr const char* saidaGanho = "saida.ganho";
inline constexpr const char* saidaMidi = "saida.midi";
inline constexpr const char* saidaBypass = "saida.bypass";
} // namespace id

// queda.duracao: PARAMS dá uma faixa por modo ("1/16 … 4 compassos (sync) ou 20–4000 ms"). Um único ID estável
// guarda a POSIÇÃO u ∈ [0, 1]; queda.sync decide a leitura [recomendação] (plano 05-01, APPLY-LOG):
//   sync: 7 passos 1/16, 1/8, 1/4, 1/2, 1, 2, 4 compassos (passo = round(6u));
//   livre: 20·200^u ms (log de 20 a 4000 ms).
// Padrão "1 compasso" = passo 4 → u = 4/6.
inline constexpr int DURACAO_PASSOS = 7;
inline constexpr double DURACAO_COMPASSOS[DURACAO_PASSOS] = {1.0 / 16, 1.0 / 8, 1.0 / 4, 1.0 / 2, 1.0, 2.0, 4.0};
inline constexpr float DURACAO_PADRAO_U = 4.0f / 6.0f;
double duracaoCompassos(float u) noexcept; // modo sync
double duracaoMs(float u) noexcept;        // modo livre

// queda.grade: PARAMS lista "1/8, 1/16, 1/32, 1/64, tercinas". As tercinas ficam como 1/8T, 1/16T, 1/32T
// [recomendação] (plano 05-01). Valor em PPQ (semínima = 1 PPQ; semibreve = 4 PPQ).
inline constexpr int GRADES = 7;
double gradePpq(int indice) noexcept;

// Teto das faixas que dependem de δ (PARAMS: c ≤ δ/2, B ≤ δ/2). O APVTS usa o maior δ VIÁVEL
// (SPEC §4.2: δ ≤ 4·fs_ref/N2/8 = 23,4375 Hz, o mesmo teto que tinta::Escrita aceita); a ponte limita
// ao δ/2 da CHAVE atual (AC-1).
inline constexpr double DELTA_MAX_HZ = 4.0 * tinta::FS_REF / tinta::N2_REF / tinta::LINHAS_POR_LOBULO;

// Todos os parâmetros de PARAMS, na ordem da tabela (fonte única dos dois layouts e dos padrões da ponte).
std::vector<std::unique_ptr<juce::RangedAudioParameter>> criarParametros();
// CIPHRA: os 42.
juce::AudioProcessorValueTreeState::ParameterLayout criarLayout();
// CIPHRA-Q (ADR-027): 18 de QUEDA, saida.midi, saida.bypass, tinta.linhas.
bool pertenceAoQ(const juce::String& id);

// Depois de AudioProcessorValueTreeState::replaceState (message thread): leva o valor normalizado bruto de cada
// parâmetro ao valor do estado. O adaptador do APVTS só reescreve o parâmetro se o valor desnormalizado mudou, e
// AudioParameterBool/Choice/Int guardam o normalizado bruto: um bool em 0,62 (= true) não volta a 1,0 ao restaurar
// um estado com true, e o controller VST3 lê 0,62 (pluginval "Plugin state restoration", plano 06-01). Sem notificar
// o host: o controller VST3 lê getValue() em setComponentState depois do setState (juce_audio_plugin_client_VST3.cpp).
void alinharAoEstado(juce::AudioProcessorValueTreeState& apvts);
juce::AudioProcessorValueTreeState::ParameterLayout criarLayoutQ();

} // namespace ciphra::plugin
