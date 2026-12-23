#!/usr/bin/env bash
# ============================================================================
# ChaOS / Mailos - Limpeza dos arquivos gerados
# ============================================================================
source "$(dirname "$0")/ambiente.sh"
cd "$RAIZ" || exit 1
make limpar
echo "Arquivos gerados removidos."
