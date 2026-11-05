---
name: paper-to-plugin-scout
description: Lê um artigo (PDF, arXiv, anais DAFx/ISMIR/ICASSP/AES) e devolve resumo técnico com citação de páginas, avaliação de viabilidade em plugin (custo RT, latência, licença de código/dados), relação com os projetos em curso (BAQUE, Grano, AutoRemix, Argila, clonagem) e um plano de protótipo em etapas. Use quando o usuário colar um link/PDF de paper, perguntar "isto serve para algum projeto?", pedir varredura de anais, ou pedir para atualizar 19-inovacao.md e 22-mapa-de-oportunidades.md.
---

# paper-to-plugin-scout

## Entradas
- O artigo (URL, PDF, ou referência) ou uma lista de artigos/anais para varrer.
- Opcional: projeto-alvo e restrição (RT obrigatório? CPU? licença?).

## Procedimento
1. **Obter e ler o texto integral** (web_fetch/PDF). Se só houver resumo (fonte paga), diga isso e classifique o acesso (`aberta`/`paga`/`institucional`).
2. **Ficha** (cada item com página/seção):
   - Problema e contribuição em 3 frases.
   - Método: equações centrais (transcrever em notação própria), hipóteses, dados de treino/teste, baseline.
   - Resultados: números e métrica (ESR, SDR, MUSHRA, SAR…), com a tabela/figura de origem.
   - Custo computacional declarado (ou estimado, marcado como estimativa) e latência.
   - Código/dados disponíveis? Licença? Reproduzível?
3. **Viabilidade em plugin** com os critérios de `22` (V, N, C, P, F, 0–3 cada) e justificativa de cada nota; aplique a tabela de inferência RT de `15` §4 se houver rede neural; aplique `13` §8 se houver não linearidade.
4. **Relação com os projetos**: para cada um de BAQUE, Grano, AutoRemix, Argila, clonagem: "não se aplica" ou "aplica-se a <módulo>, porque <razão>".
5. **Plano de protótipo** em 3–5 etapas, cada uma com entregável verificável (p.ex. "reproduzir Fig. 4 em Python"; "módulo RT em C++ com SAR > 80 dB"; "teste de escuta ABX com 5 pessoas"), e a skill que executa cada etapa (`dsp-implementer`, `aliasing-auditor`, `blackbox-modeler`, `plugin-test-harness`).
6. **Atualizar a base**: proponha a entrada para `01-bibliografia-anotada.md` (formato do arquivo) e, se couber, uma linha nova em `19` §2 ou `22`.

## Saída
`scout-<slug>.md` com as seções 2–6. Para varreduras de anais: tabela com uma linha por paper (título, tema, V/N/C/P/F, projeto, 1 frase) e os 5–10 selecionados com ficha completa.

## Regras
- Nenhuma afirmação sobre resultados sem a página/tabela de origem.
- Separar o que o paper afirma do que você infere (`[fato]` vs `[recomendação]`).
- Não transcrever trechos; resumir.
- Se o paper contradiz algo na base, registre em `99` seção C.
