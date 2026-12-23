#!/usr/bin/env bash
# ============================================================================
# ChaOS / Mailos - Compila e executa (tarefa padrão do VS Code)
# ============================================================================
source "$(dirname "$0")/ambiente.sh"
cd "$RAIZ" || exit 1

if ! "$RAIZ/scripts/compilar.sh"; then
    echo "Compilação falhou; execução cancelada." >&2
    exit 1
fi

exec "$RAIZ/scripts/executar.sh"
