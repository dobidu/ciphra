#!/usr/bin/env python3
"""Plano 05-07, AC-3: confere o PNG da Exportar revelação com um leitor independente do escritor C++ (zlib/struct
da biblioteca padrão). Roda o teste C++ que exporta o PNG (com CIPHRA_PNG_SAIDA) e confere:
assinatura; CRC de cada chunk com zlib.crc32; IHDR 8 bits, cinza; tEXt com as chaves do AC-3; IDAT descomprimido,
filtro 0 por linha, pixels a no máximo 1 LSB dos esperados que o teste gravou (<png>.esperado).

Uso: png_check.py <ciphra_tests_plugin> <saida.png>
"""
import os
import struct
import subprocess
import sys
import zlib

CHAVES = ["CIPHRA:N", "CIPHRA:fs", "CIPHRA:contraste_db", "CIPHRA:normalizar", "CIPHRA:chave", "CIPHRA:modo", "Software"]


def main():
    exe, png = sys.argv[1], sys.argv[2]
    for f in (png, png + ".esperado"):
        if os.path.exists(f):
            os.remove(f)
    env = dict(os.environ, CIPHRA_PNG_SAIDA=png)
    r = subprocess.run([exe, "05-07 AC-3: PNG da revelação*"], env=env)
    if r.returncode != 0:
        print("teste C++ falhou")
        return 1
    b = open(png, "rb").read()
    esperado = open(png + ".esperado", "rb").read()
    if b[:8] != b"\x89PNG\r\n\x1a\n":
        print("assinatura errada")
        return 1
    i, chunks = 8, []
    while i < len(b):
        n, = struct.unpack(">I", b[i:i + 4])
        tipo, dados = b[i + 4:i + 8], b[i + 8:i + 8 + n]
        crc, = struct.unpack(">I", b[i + 8 + n:i + 12 + n])
        if zlib.crc32(tipo + dados) & 0xFFFFFFFF != crc:
            print(f"CRC errado no chunk {tipo!r}")
            return 1
        chunks.append((tipo, dados))
        i += 12 + n
    if chunks[0][0] != b"IHDR" or chunks[-1][0] != b"IEND":
        print("ordem de chunks errada")
        return 1
    w, h, prof, cor, comp, filt, entr = struct.unpack(">IIBBBBB", chunks[0][1])
    if (prof, cor, comp, filt, entr) != (8, 0, 0, 0, 0):
        print(f"IHDR inesperado: {prof} bits, cor {cor}")
        return 1
    txt = {}
    for tipo, d in chunks:
        if tipo == b"tEXt":
            k, v = d.split(b"\x00", 1)
            txt[k.decode("latin-1")] = v.decode("latin-1")
    falta = [k for k in CHAVES if k not in txt]
    if falta:
        print(f"tEXt ausentes: {falta}")
        return 1
    cru = zlib.decompress(b"".join(d for t, d in chunks if t == b"IDAT"))
    if len(cru) != h * (w + 1):
        print("tamanho do IDAT descomprimido errado")
        return 1
    pior = 0
    for y in range(h):
        linha = cru[y * (w + 1):(y + 1) * (w + 1)]
        if linha[0] != 0:
            print(f"filtro {linha[0]} na linha {y}")
            return 1
        ref = esperado[y * w:(y + 1) * w]
        pior = max(pior, max(abs(a - c) for a, c in zip(linha[1:], ref)))
    print(f"[medido] PNG {w} x {h}, {len(txt)} tEXt, pior pixel {pior} LSB; " + ", ".join(f"{k}={txt[k]}" for k in CHAVES[:4]))
    os.remove(png)
    os.remove(png + ".esperado")
    return 0 if pior <= 1 else 1


if __name__ == "__main__":
    sys.exit(main())
