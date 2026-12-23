#!/usr/bin/env bash
# ============================================================================
# ChaOS / Mailos - Reconstrução completa (limpa e compila tudo)
# ============================================================================
source "$(dirname "$0")/ambiente.sh"
cd "$RAIZ" || exit 1
make limpar
exec "$RAIZ/scripts/compilar.sh"
