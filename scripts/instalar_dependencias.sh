#!/usr/bin/env bash
# ============================================================================
# ChaOS / Mailos - Instalação das dependências
# ----------------------------------------------------------------------------
# 1. Se houver sudo, instala pelos pacotes do sistema (apt).
# 2. Sem sudo, baixa os pacotes .deb e extrai em .ferramentas/prefixo,
#    que os scripts passam a usar automaticamente.
# ============================================================================
source "$(dirname "$0")/ambiente.sh"
cd "$RAIZ" || exit 1

PACOTES_SISTEMA=(nasm qemu-system-x86 qemu-system-gui qemu-system-modules-opengl \
                 xorriso qemu-system-data seabios vgabios build-essential python3 \
                 libsdl2-2.0-0 libsdl2-classic)

if sudo -n true 2>/dev/null || command -v sudo >/dev/null 2>&1; then
    echo "Instalando pelo apt (pode pedir senha):"
    sudo apt-get update
    sudo apt-get install -y "${PACOTES_SISTEMA[@]}"
    exit $?
fi

echo "Sem sudo disponível: extraindo ferramentas localmente em .ferramentas/prefixo"
mkdir -p "$PREFIXO"
TEMP="$(mktemp -d)"
cd "$TEMP" || exit 1

PACOTES_LOCAIS=(nasm xorriso qemu-system-x86 qemu-system-common qemu-system-data \
                qemu-system-gui qemu-system-modules-opengl seabios vgabios \
                libsdl2-2.0-0 libsdl2-classic libisoburn1t64 libfdt1 libpmem1 \
                librdmacm1t64 libslirp0 libndctl6 libdaxctl1)

for pacote in "${PACOTES_LOCAIS[@]}"; do
    if apt-get download "$pacote" >/dev/null 2>&1; then
        for arquivo in "${pacote}"_*.deb; do
            [ -f "$arquivo" ] && dpkg-deb -x "$arquivo" "$PREFIXO"
        done
        echo "  extraído: $pacote"
    else
        echo "  aviso: pacote '$pacote' não encontrado no repositório"
    fi
done

cd "$RAIZ" || exit 1
rm -rf "$TEMP"
echo "Pronto. Verifique com: scripts/verificar_dependencias.sh"
