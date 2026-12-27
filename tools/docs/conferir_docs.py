#!/usr/bin/env python3
"""Conferências da documentação do tester (plano 06-06, AC-3 e AC-4).

  python3 tools/docs/conferir_docs.py pares        # pares PT/EN com a mesma sequência de níveis de título
  python3 tools/docs/conferir_docs.py links        # links relativos dos docs do tester apontam para arquivos existentes
  python3 tools/docs/conferir_docs.py formularios  # issue forms: YAML válido e chaves do schema do GitHub (FONTES)
  python3 tools/docs/conferir_docs.py              # as três

Saída 0 = tudo certo; 1 = divergência; 77 = sem PyYAML (só `formularios`; o CTest marca SKIP).
"""
import glob
import os
import re
import sys

RAIZ = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))

# (português canônico, tradução em inglês) — convenção da ADR-035
PARES = [
    ("README.pt-BR.md", "README.md"),
    ("docs/INSTALAR.md", "docs/INSTALL.en.md"),
    ("docs/USAGE.md", "docs/USAGE.en.md"),
    ("docs/beta/GUIA-DO-TESTADOR.md", "docs/beta/TESTER-GUIDE.en.md"),
]
DOCS_TESTER = [a for par in PARES for a in par] + ["CHANGELOG.md", "CONTRIBUTING.md"]


def titulos(caminho):
    niveis, em_codigo = [], False
    for linha in open(os.path.join(RAIZ, caminho), encoding="utf-8"):
        if linha.startswith("```"):
            em_codigo = not em_codigo
        elif not em_codigo:
            m = re.match(r"^(#{1,6}) ", linha)
            if m:
                niveis.append(len(m.group(1)))
    return niveis


def pares():
    erros = 0
    for pt, en in PARES:
        a, b = titulos(pt), titulos(en)
        if a != b:
            erros += 1
            print(f"DIVERGE {pt} ({len(a)} títulos) × {en} ({len(b)} títulos)")
            for i, (x, y) in enumerate(zip(a, b)):
                if x != y:
                    print(f"  primeiro desvio no título {i + 1}: nível {x} × {y}")
                    break
        else:
            print(f"ok {pt} × {en}: {len(a)} títulos")
    return erros


def links():
    erros = 0
    for doc in DOCS_TESTER:
        base = os.path.dirname(os.path.join(RAIZ, doc))
        texto = open(os.path.join(RAIZ, doc), encoding="utf-8").read()
        for alvo in re.findall(r"\]\(([^)\s]+)\)", texto):
            if alvo.startswith(("http://", "https://", "mailto:", "#")):
                continue
            caminho = os.path.normpath(os.path.join(base, alvo.split("#")[0]))
            if not os.path.exists(caminho):
                erros += 1
                print(f"QUEBRADO {doc}: {alvo}")
    print(f"links: {erros} quebrado(s) em {len(DOCS_TESTER)} documentos")
    return erros


CHAVES_FORM = {"name", "description", "title", "labels", "assignees", "body", "projects", "type"}
TIPOS = {"markdown", "input", "textarea", "dropdown", "checkboxes", "upload"}


def formularios():
    try:
        import yaml
    except ImportError:
        print("formularios: PyYAML ausente → SKIP")
        return None
    erros = 0
    for f in sorted(glob.glob(os.path.join(RAIZ, ".github", "ISSUE_TEMPLATE", "*.yml"))):
        nome = os.path.relpath(f, RAIZ)
        d = yaml.safe_load(open(f, encoding="utf-8"))
        problemas = []
        if os.path.basename(f) == "config.yml":
            if not set(d) <= {"blank_issues_enabled", "contact_links"}:
                problemas.append(f"chaves desconhecidas {set(d)}")
        else:
            if not {"name", "description", "body"} <= set(d):
                problemas.append("faltam name/description/body")
            if not set(d) <= CHAVES_FORM:
                problemas.append(f"chaves desconhecidas {set(d) - CHAVES_FORM}")
            ids = set()
            for el in d.get("body", []):
                t, a = el.get("type"), el.get("attributes", {})
                if t not in TIPOS:
                    problemas.append(f"tipo {t}")
                elif t == "markdown":
                    if "value" not in a or "id" in el:
                        problemas.append("markdown sem value ou com id")
                else:
                    if "label" not in a:
                        problemas.append(f"{t} sem label")
                    if el.get("id") in ids:
                        problemas.append(f"id repetido {el['id']}")
                    ids.add(el.get("id"))
                if t in ("dropdown", "checkboxes") and not a.get("options"):
                    problemas.append(f"{t} sem options")
        erros += bool(problemas)
        print(("ERRO " if problemas else "ok ") + nome + ("" if not problemas else ": " + "; ".join(problemas)))
    return erros


def main(argv):
    pedidos = argv[1:] or ["pares", "links", "formularios"]
    total, pulou = 0, False
    for p in pedidos:
        r = {"pares": pares, "links": links, "formularios": formularios}[p]()
        if r is None:
            pulou = True
        else:
            total += r
    if total:
        return 1
    return 77 if pulou and pedidos == ["formularios"] else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
