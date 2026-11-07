# FUNDIÇÃO — thread de trabalho (plano 04-05)

Constrói, fora do audio thread, as estruturas grandes que o audio só lê. Publica cada uma num triplo buffer e é o único escritor de cada um. SPEC §2, §5; ADR-010. Sem JUCE: depende só de `ciphra_core` e de `std::thread`.

| Estrutura | Construção (núcleo) | Gatilho |
|---|---|---|
| `queda::Molde` | Plana: `moldePlano(e, L, Δt_min)`. Caos: `PerfilMesa` da imagem reamostrada + `moldeCaos` + `x0DeSemente(queda.semente)` | `pedirMolde`; imagem nova se o modo for Caos (MESA) |
| `tinta::ImageTable` | `reamostrarImagem` → R × C (C = min(W, 1024)) + `fasesDeSemente(tinta.semente_fase)` + `construir` | `pedirImagem`, `carregarImagem` |
| `golpe::Amostra` | `construirNiveis` | `carregarAmostra` |

## Fluxo

1. **Audio thread** (noexcept, sem alocação, sem lock): chama `pedirMolde` e `pedirImagem` quando um parâmetro `F` de PARAMS muda, e `bombear()` uma vez por bloco.
   - As FIFOs SPSC (64 posições) usam a política **Coalescer**: com a fila cheia, o pedido novo fica pendente e substitui o pendente anterior, que é contado.
   - Assim o último pedido sempre chega (SPEC §5: "só o último pedido vale").
2. **UI/estado** (não RT): `carregarImagem(lum, W, H)` e `carregarAmostra(x, n, fs)` copiam para uma área de preparo com mutex. Só threads não RT disputam esse mutex; o audio thread nunca o toca.
3. **Thread de trabalho:** acorda a cada 5 ms, sem condition variable (notificar do audio thread não é RT-safe, base 20 A2).
   - Drena as FIFOs e copia as cargas novas.
   - Guarda só o último pedido de cada tipo; os anteriores contam como coalescidos.
   - Constrói quando o tipo ficou **50 ms sem pedido novo** (debounce, legenda `F` de PARAMS) **ou** quando o pedido pendente mais antigo esperou **200 ms**. Sem esse limite, uma automação contínua nunca seria construída. O valor de 200 ms é `[recomendação]`.
   - Ordem: ImageTable, depois Molde (a MESA usa a mesma imagem reamostrada), depois Amostra.
4. **Construção recusada** (CHAVE inválida, parâmetros fora de PARAMS, Caos sem imagem): é contada e nada é publicado. O audio continua com a publicação anterior (base 20 A3).

## Garantias `[medido]` (2026-11-07, WSL2, gcc 13.3; `tests/test_fundicao.cpp`)

| Garantia | Evidência |
|---|---|
| Publicações iguais às funções do núcleo | Molde Plana e Caos, ImageTable 64 × 64 e 2000 × 300 (C = 1024), Amostra: iguais campo a campo |
| Uma construção por rajada | 1000 pedidos em 20 ms: 1 construção com a última configuração, publicada 56,6 ms depois do último pedido (polling de 5 ms) |
| Lado audio sem alocação nem espera | 0 alocações; `pedir` + `bombear` ≤ 0,25 µs |
| Mudança contínua | Stress de 2 s (pedidos a cada ~3,5 ms): 9 moldes, 9 ImageTables e 27 Amostras publicados, 0 leituras incoerentes; TSan com 0 avisos |
| Parada | `parar()` com pendentes termina em < 200 ms, sem publicar o que não venceu o debounce |
| Determinismo | A mesma sequência de pedidos dá publicações iguais |

## Reamostragem da imagem

`reamostrarImagem`: média de área separável. É identidade quando W = C e H = R e preserva a média global (|Δ| ≤ 1,5e-10 medido). `[recomendação]`: é o anti-aliasing mais simples; não tem fonte específica. A imagem fonte vai até 4096 × 4096; colunas acima de 1024 (SPEC §5) são reamostradas.

## Limites

- O debounce mede a partir de quando a FUNDIÇÃO drena o pedido, não de quando ele foi feito; a diferença é de até 1 período (5 ms).
- `carregarImagem` sem nenhum `pedirImagem` antes usa a CHAVE padrão (R = 64). O Caos sem pedido de imagem usa R = 64 para a MESA.
- Decodificar PNG/WAV, ler o APVTS e chamar isto a partir de `setStateInformation` é trabalho do adaptador (fase 05).
