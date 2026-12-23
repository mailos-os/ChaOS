#!/usr/bin/env python3
# ============================================================================
# ChaOS / Mailos - Gerador do tema a partir da identidade visual
# ----------------------------------------------------------------------------
# Lê configuracao/identidade.json e gera kernel/ui/tema_gerado.h.
# Alterar o JSON e recompilar muda cores, raios, espaçamentos e fontes sem
# tocar no código da interface.
# ============================================================================
import json
import sys
from pathlib import Path


def cor_para_argb(hexadecimal: str) -> str:
    valor = hexadecimal.lstrip("#")
    if len(valor) == 3:
        valor = "".join(c * 2 for c in valor)
    if len(valor) != 6:
        raise ValueError(f"cor inválida: {hexadecimal}")
    return f"0xFF{valor.upper()}u"


def main() -> int:
    raiz = Path(__file__).resolve().parent.parent
    entrada = raiz / "configuracao" / "identidade.json"
    saida = raiz / "build" / "tema_gerado.h"
    saida.parent.mkdir(parents=True, exist_ok=True)

    dados = json.loads(entrada.read_text(encoding="utf-8"))
    linhas = [
        "/* Gerado automaticamente a partir de configuracao/identidade.json.",
        " * NÃO EDITE À MÃO: altere o JSON e recompile. */",
        "#ifndef CHAOS_TEMA_GERADO_H",
        "#define CHAOS_TEMA_GERADO_H",
        "",
    ]
    for nome, valor in dados["cores"].items():
        linhas.append(f"#define IDENTIDADE_COR_{nome.upper()} {cor_para_argb(valor)}")
    linhas.append("")
    for nome, valor in dados["metricas"].items():
        linhas.append(f"#define IDENTIDADE_{nome.upper()} {valor}")
    linhas.append("")
    for nome, valor in dados["papel_de_parede"].items():
        linhas.append(f"#define IDENTIDADE_PAREDE_{nome.upper()} {cor_para_argb(valor)}")
    linhas += ["", f'#define IDENTIDADE_NOME "{dados["nome"]}"', "", "#endif", ""]

    saida.write_text("\n".join(linhas), encoding="utf-8")
    print(f"  TEMA {saida.name} gerado a partir de {entrada.name}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
