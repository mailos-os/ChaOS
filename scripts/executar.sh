#!/usr/bin/env bash
# ============================================================================
# ChaOS / Mailos - Executa o sistema no QEMU
# ----------------------------------------------------------------------------
# Usa a ISO gerada. Com ambiente gráfico abre uma janela; sem ele, roda sem
# janela mostrando a saída serial no terminal.
# ============================================================================
source "$(dirname "$0")/ambiente.sh"

if [ ! -f "$CAMINHO_ISO" ]; then
    echo "ISO não encontrada em $CAMINHO_ISO" >&2
    echo "Compile primeiro: scripts/compilar.sh" >&2
    exit 1
fi

mapfile -t OPCOES < <(opcoes_qemu)

# Há janela gráfica disponível? (servidor X/Wayland + backend gtk do QEMU)
TIPOS_DISPLAY="$("$QEMU" -display help 2>/dev/null || true)"
if { [ -n "${DISPLAY:-}" ] || [ -n "${WAYLAND_DISPLAY:-}" ]; } && \
   printf '%s\n' "$TIPOS_DISPLAY" | grep -qx "gtk"; then
    echo "Abrindo o ChaOS em uma janela do QEMU..."
    exec "$QEMU" "${OPCOES[@]}" -cdrom "$CAMINHO_ISO" -boot d -display gtk -serial stdio
elif [ -n "${DISPLAY:-}" ] || [ -n "${WAYLAND_DISPLAY:-}" ]; then
    echo "Ambiente gráfico detectado, mas o QEMU não tem o backend gráfico instalado." >&2
    echo "Instale qemu-system-gui e qemu-system-modules-opengl (ou rode scripts/instalar_dependencias.sh)." >&2
    echo "Executando sem janela; a saída do sistema aparece abaixo." >&2
    exec "$QEMU" "${OPCOES[@]}" -cdrom "$CAMINHO_ISO" -boot d -display none -serial stdio
else
    echo "Sem ambiente gráfico: executando sem janela (serial no terminal)."
    echo "Use Ctrl+C para encerrar."
    exec "$QEMU" "${OPCOES[@]}" -cdrom "$CAMINHO_ISO" -boot d -display none -serial stdio
fi
