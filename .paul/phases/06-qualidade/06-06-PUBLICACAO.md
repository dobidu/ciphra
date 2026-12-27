# 06-06 — Auditoria de publicação (AC-5)

Data: 2026-12-27. Branch `paul/06-06`. Feita só localmente: nada do histórico foi enviado a serviço externo.
Objetivo: saber o que fica público quando `dobidu/ciphra` virar público (ADR-035, proposta).

## Comandos

```bash
git rev-list --all | wc -l                                   # 155 commits, todas as refs
# segredos: tokens GitHub (ghp_, github_pat_), AWS (AKIA…), chaves privadas PEM, Slack (xox?-), OpenAI (sk-),
# Google (AIza…), e atribuições password/secret/api_key/token = valor de 12+ caracteres
git log -p --all --no-color | grep -nE "<regex acima>" | grep -v 'TOKEN: ${{'
git log --all --name-only --format= | sort -u | grep -iE "\.env|secret|credential|\.pem$|\.key$|\.p12$|id_rsa|\.npmrc|settings\.local|\.serena"
git rev-list --objects --all | git cat-file --batch-check='%(objecttype) %(objectname) %(objectsize) %(rest)'   # tamanhos
git log --all --name-only --format= | sort -u | grep -iE "\.(pdf|docx?|zip|mp3|wav|flac|aiff?|exe|dll|so|dylib)$"
git log --all --format='%ae%n%ce' | sort | uniq -c           # e-mails
```

Não havia gitleaks nem trufflehog na máquina; a busca é por regex (lista acima).

## Achados

| Tipo | Resultado | Ação proposta |
|---|---|---|
| Segredos (tokens, chaves, senhas) | **0** em 155 commits | nenhuma |
| Arquivos sensíveis por nome (`.env`, chaves, `settings.local`, `.serena`) | **0** já commitados | `.serena/` entrou no `.gitignore` (06-06) para não entrar por engano |
| Binários grandes | maiores: `reference/out/*_demo.wav` (3–6 MB) e golden `.f32` (até 6 MB); `.git` = 50 MB | nenhuma: são saídas do próprio projeto, geradas por script |
| Material de terceiros | PDFs/papers: **0**. Imagens fora de `docs/img/`: só `reference/out/*.png`, gerados pelos oráculos. Fontes: 5 famílias OFL 1.1 com o texto da licença (ADR-029). `docs/ui/canvas/*.dc.html`: snapshot da proposta de UI feita para o projeto | nenhuma |
| Transcrição de texto protegido | `docs/base/` e `docs/*.md` conferidos por trechos longos entre aspas: os casos achados são falsos positivos (a regex junta aspas de frases diferentes); a base é resumo com citação de seção (CLAUDE.md regra 4). Revisão linha a linha não foi feita | risco baixo; aceitar ou pedir revisão antes de publicar |
| E-mails de autor e committer | **1 endereço distinto**, o institucional do Carlos, em todos os 155 commits (310 ocorrências autor + committer). Não é repetido aqui de propósito | fica público com o histórico. Alternativas: aceitar; ou reescrever o histórico (exige force-push de todas as branches; não recomendado) |
| Nome e afiliação | README, PROJECT e LICENSE citam "Carlos Eduardo Batista (CI/UFPB, LAViD)" | já são públicos por escolha (autoria) |
| Logs do GitHub Actions | ficam públicos ao virar (docs.github.com, "Setting repository visibility") | os workflows não usam secrets; nada sensível nos logs |

## Configurações propostas para o repositório público (não aplicadas)

Aplicar depois do checkpoint de decisão, pelo Carlos ou por mim com aprovação explícita:
1. **Issues** ligadas; **Wiki** desligada; **Discussions** opcional (as issue forms já cobrem o retorno).
2. **Rótulos** usados pelos formulários: `bug` (padrão), `beta`, `host`, `impressao`
   (`gh label create beta`, `gh label create host`, `gh label create impressao`). Sem eles o GitHub ignora o rótulo.
3. **Proteção de `main`:** bloquear force-push e exclusão (ruleset).
4. **Actions → General:**
   - "Approval for running fork pull request workflows" em "Require approval for all external contributors";
   - "Workflow permissions" em somente leitura (o `release.yml` pede `contents: write` só no job `publicar`).
5. **About** do repositório: descrição curta EN, site = página de Releases, tópicos `audio-plugin`, `vst3`, `clap`,
   `juce`, `spectrogram`.
6. Os **formulários de issue** e o `config.yml` só valem na branch padrão: o 06-06 precisa estar em `main` (fast-forward
   da fase) antes de anunciar o link aos amigos. Antes disso, os links `issues/new?template=…` caem no formulário
   genérico.

## Estado em 2026-12-27 (depois da auditoria)

O Carlos tornou o repositório **público** durante o APPLY, antes do checkpoint (passo 3 abaixo, feito por ele).
Conferido por `gh` (só leitura):
- visibilidade PUBLIC; branch padrão `main`; Issues ligadas; Wiki **ligada**; Discussions desligadas;
- Actions: `GITHUB_TOKEN` só leitura (padrão) ✓; aprovação de workflows de PR de fork: só para quem contribui
  pela primeira vez (padrão; proposta: todos os externos);
- rótulos `beta`, `host`, `impressao` **não existem** (só os padrões, incluindo `bug`);
- nenhum ruleset em `main`;
- formulários e README novos ainda só em `paul/06-06`: em `main`, "New issue" mostra o formulário genérico e o README
  antigo (em português, de 2026-12-01).

## Ordem sugerida no checkpoint

1. Carlos aceita a ADR-035 e o risco de marca (ADR-020 emendada).
2. Fast-forward de `paul/06-06` para `main` e push de `main` (formulários e README valendo). Atenção: `paul/06-06`
   está sobre `paul/06-01`…`06-05`, então `main` recebe a fase 06 antes do gate M3 (06-05 ainda aberto). Alternativa:
   manter `main` como está e só anunciar depois do gate; ou aceitar a integração antecipada como desvio registrado.
3. Virar para público (`gh repo edit dobidu/ciphra --visibility public --accept-visibility-change-consequences`).
4. Configurações 1–5.
5. Tag `v0.9.0-beta.1` → `release.yml` publica a Release.
6. Conferir sem login (janela anônima): README, Releases, download de um ZIP, "New issue" com os 3 formulários.
