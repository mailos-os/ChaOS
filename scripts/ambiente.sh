#!/usr/bin/env bash
# ============================================================================
# ChaOS / Mailos - Ambiente comum dos scripts
# ----------------------------------------------------------------------------
# Deve ser incluído (source) pelos demais scripts. Configura o caminho das
# ferramentas locais (quando instaladas em .ferramentas/prefixo) e variáveis
# usadas pelo QEMU.
# ============================================================================

RAIZ="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PREFIXO="$RAIZ/.ferramentas/prefixo"

if [ -d "$PREFIXO/usr/bin" ]; then
    export PATH="$PREFIXO/usr/bin:$PATH"
fi
if [ -d "$PREFIXO/usr/lib/x86_64-linux-gnu" ]; then
    export LD_LIBRARY_PATH="$PREFIXO/usr/lib/x86_64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
fi

export QEMU_DATADIR="$PREFIXO/usr/share/qemu"
export NOME_ISO="ChaOS-Mailos-v0.1.iso"
export CAMINHO_ISO="$RAIZ/$NOME_ISO"
export QEMU="qemu-system-x86_64"

# Módulos de interface do QEMU (gtk/sdl/opengl) quando instalados localmente.
if [ -d "$PREFIXO/usr/lib/x86_64-linux-gnu/qemu" ]; then
    export QEMU_MODULE_DIR="$PREFIXO/usr/lib/x86_64-linux-gnu/qemu"
fi

# Opções comuns do QEMU
# Sem -no-reboot: o botão "Reiniciar" do ChaOS manda um pulso de reset
# (0xFE na porta 0x64) e o QEMU precisa reiniciar a máquina, não desligar.
opcoes_qemu() {
    local opcoes=(-m 256M -nic none -rtc base=localtime)
    if [ -d "$QEMU_DATADIR" ]; then
        opcoes+=(-L "$QEMU_DATADIR")
    fi
    printf '%s\n' "${opcoes[@]}"
}
