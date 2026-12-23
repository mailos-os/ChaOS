#!/usr/bin/env python3
# ============================================================================
# ChaOS / Mailos - Carimba o cabeçalho do núcleo
# ----------------------------------------------------------------------------
# O estágio 2 do carregador precisa saber o tamanho exato do núcleo antes de
# copiá-lo. Após a ligação, este script grava o tamanho real no campo
# apropriado do cabeçalho (magia "COSK").
# ============================================================================
import struct
import sys


def main() -> int:
    if len(sys.argv) != 2:
        print("uso: carimbar_cabecalho.py <nucleo.bin>", file=sys.stderr)
        return 1

    caminho = sys.argv[1]
    with open(caminho, "rb") as arquivo:
        dados = bytearray(arquivo.read())

    if dados[8:12] != b"COSK":
        print(f"erro: assinatura do núcleo inválida em {caminho}", file=sys.stderr)
        return 1

    tamanho = len(dados)
    struct.pack_into("<I", dados, 16, tamanho)
    with open(caminho, "wb") as arquivo:
        arquivo.write(dados)

    print(f"  CAB  núcleo com {tamanho} bytes")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
