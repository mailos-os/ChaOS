#!/usr/bin/env bash
# ============================================================================
# ChaOS / Mailos - Compilação completa (núcleo + ISO)
# ============================================================================
source "$(dirname "$0")/ambiente.sh"
cd "$RAIZ" || exit 1
set -o pipefail

echo "=== Compilando o ChaOS ==="
make tudo
ESTADO=$?
if [ "$ESTADO" -eq 0 ]; then
    echo
    echo "Compilação concluída:"
    ls -la "$CAMINHO_ISO" 2>/dev/null
else
    echo "A compilação falhou (código $ESTADO)." >&2
fi
exit "$ESTADO"
