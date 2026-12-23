#!/usr/bin/env bash
# ============================================================================
# ChaOS / Mailos - Reconstrói do zero, gera a ISO e executa no QEMU
# (tarefa padrão do VS Code)
# ============================================================================
source "$(dirname "$0")/ambiente.sh"
cd "$RAIZ" || exit 1

echo "=== Limpando build anterior ==="
make limpar

if ! "$RAIZ/scripts/compilar.sh"; then
    echo "Compilação falhou; execução cancelada." >&2
    exit 1
fi

exec "$RAIZ/scripts/executar.sh"
