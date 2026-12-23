#!/usr/bin/env python3
# ============================================================================
# ChaOS / Mailos - Carimba o cabeçalho de um binário (núcleo ou init)
# ----------------------------------------------------------------------------
# O estágio 2 do carregador precisa saber o tamanho exato do binário antes de
# copiá-lo. Após a ligação, este script grava o tamanho real no campo
# apropriado do cabeçalho (magia "COSK" para núcleo, "CUSI" para init).
# ============================================================================
import struct
import sys

MAGIAS = {b"COSK": "núcleo", b"CUSI": "init"}


def main() -> int:
    if len(sys.argv) != 2:
        print("uso: carimbar_cabecalho.py <binario>", file=sys.stderr)
        return 1

    caminho = sys.argv[1]
    with open(caminho, "rb") as arquivo:
        dados = bytearray(arquivo.read())

    magia = bytes(dados[8:12])
    nome = MAGIAS.get(magia)
    if not nome:
        print(f"erro: assinatura inválida {magia!r} em {caminho}", file=sys.stderr)
        return 1

    tamanho = len(dados)
    struct.pack_into("<I", dados, 16, tamanho)
    with open(caminho, "wb") as arquivo:
        arquivo.write(dados)

    print(f"  CAB  {nome} com {tamanho} bytes")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
