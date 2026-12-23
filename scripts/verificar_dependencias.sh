#!/usr/bin/env bash
# ============================================================================
# ChaOS / Mailos - Verificação das dependências de desenvolvimento
# ============================================================================
source "$(dirname "$0")/ambiente.sh"

FALHOU=0
verificar() {
    local nome="$1"
    local pacote="$2"
    if command -v "$nome" >/dev/null 2>&1; then
        printf "  [OK]    %-22s %s\n" "$nome" "$(command -v "$nome")"
    else
        printf "  [FALTA] %-22s instale o pacote '%s'\n" "$nome" "$pacote"
        FALHOU=1
    fi
}

echo "=== Dependências do ChaOS ==="
verificar gcc gcc
verificar ld binutils
verificar nasm nasm
verificar make make
verificar qemu-system-x86_64 qemu-system-x86
verificar xorriso xorriso
verificar python3 python3
echo

if [ "$FALHOU" -ne 0 ]; then
    echo "Algumas ferramentas estão faltando."
    echo "  Com sudo:  sudo apt-get install nasm qemu-system-x86 xorriso build-essential python3"
    echo "  Sem sudo:  scripts/instalar_dependencias.sh (extrai localmente em .ferramentas/)"
    exit 1
fi

echo "Todas as ferramentas necessárias estão disponíveis."
