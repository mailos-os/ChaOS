#!/usr/bin/env bash
# ============================================================================
# ChaOS / Mailos - Depuração com QEMU + GDB
# ----------------------------------------------------------------------------
# Inicia o QEMU parado (-S) com o servidor GDB (-s) na porta 1234.
# Em outro terminal execute:
#   gdb build/nucleo.elf
#   (gdb) target remote :1234
#   (gdb) break kmain
#   (gdb) continue
# ============================================================================
source "$(dirname "$0")/ambiente.sh"

if [ ! -f "$CAMINHO_ISO" ]; then
    echo "ISO não encontrada. Compile primeiro: scripts/compilar.sh" >&2
    exit 1
fi

echo "QEMU aguardando o GDB na porta 1234 (Ctrl+C encerra)..."
echo "  gdb build/nucleo.elf -ex 'target remote :1234'"
echo

mapfile -t OPCOES < <(opcoes_qemu)
# -no-reboot explícito só aqui: em depuração, um reset (triple fault) encerra
# o QEMU em vez de reiniciar em laço — sinal claro de crash no passo a passo.
exec "$QEMU" "${OPCOES[@]}" -no-reboot -cdrom "$CAMINHO_ISO" -boot d -display none \
    -serial file:"$RAIZ/build/serial_depuracao.txt" -s -S
