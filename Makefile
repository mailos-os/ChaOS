# ============================================================================
# ChaOS / Mailos - Makefile principal
# ----------------------------------------------------------------------------
# Compila o carregador, o núcleo e gera a ISO inicializável. As ferramentas
# locais ficam em .ferramentas/prefixo quando não estão instaladas no sistema.
# ============================================================================

FERRAMENTAS := $(CURDIR)/.ferramentas/prefixo
export PATH := $(FERRAMENTAS)/usr/bin:$(PATH)
export LD_LIBRARY_PATH := $(FERRAMENTAS)/usr/lib/x86_64-linux-gnu:$(LD_LIBRARY_PATH)

CC       := gcc
AS       := nasm
LD       := ld
OBJCOPY  := objcopy
PYTHON   := python3
XORRISO  := xorriso

CFLAGS := -ffreestanding -fno-stack-protector -fno-pic -mno-red-zone \
          -mgeneral-regs-only -m64 -Wall -Wextra -O2 -g -fno-builtin \
          -nostdlib -I. -Ikernel -Ibuild
LDFLAGS := -T kernel/ligacao.ld -nostdlib -z noexecstack

NOME_ISO := ChaOS-Mailos-v0.1.iso

FONTES_C := $(shell find kernel -name '*.c' | sort)
FONTES_ASM := $(shell find kernel -name '*.asm' | sort)
OBJETOS := $(patsubst kernel/%.c, build/%.o, $(FONTES_C)) \
           $(patsubst kernel/%.asm, build/%.o, $(FONTES_ASM))

.PHONY: tudo nucleo iso limpar

tudo: iso

# Identidade visual gerada a partir do JSON
build/tema_gerado.h: configuracao/identidade.json ferramentas/gerar_tema.py
	@mkdir -p build
	@$(PYTHON) ferramentas/gerar_tema.py

build/ui/tema.o: build/tema_gerado.h

# --------------------------------------------------------------------------
# Núcleo
# --------------------------------------------------------------------------
build/%.o: kernel/%.c
	@mkdir -p $(dir $@)
	@echo "  CC   $<"
	@$(CC) $(CFLAGS) -c $< -o $@

build/%.o: kernel/%.asm
	@mkdir -p $(dir $@)
	@echo "  AS   $<"
	@$(AS) -f elf64 $< -o $@

build/nucleo.elf: $(OBJETOS) kernel/ligacao.ld
	@echo "  LD   $@"
	@$(LD) $(LDFLAGS) -o $@ $(OBJETOS)

build/nucleo.bin: build/nucleo.elf
	@echo "  BIN  $@"
	@$(OBJCOPY) -O binary $< $@
	@$(PYTHON) ferramentas/carimbar_cabecalho.py $@

nucleo: build/nucleo.bin

# --------------------------------------------------------------------------
# Carregador de inicialização
# --------------------------------------------------------------------------
build/estagio1_iso.bin: boot/estagio1.asm
	@mkdir -p build
	@echo "  AS   $< (ISO)"
	@$(AS) -f bin $< -D MODO_ISO -o $@

build/estagio2.bin: boot/estagio2.asm
	@mkdir -p build
	@echo "  AS   $<"
	@$(AS) -f bin $< -o $@

# --------------------------------------------------------------------------
# Imagem ISO (El Torito, sem emulação)
# --------------------------------------------------------------------------
build/iso_conteudo/boot.bin: build/estagio1_iso.bin build/estagio2.bin
	@mkdir -p build/iso_conteudo
	@cat build/estagio1_iso.bin build/estagio2.bin > $@
	@truncate -s 16384 $@

build/iso_conteudo/nucleo.bin: build/nucleo.bin
	@mkdir -p build/iso_conteudo
	@cp build/nucleo.bin $@

iso: $(NOME_ISO)

$(NOME_ISO): build/iso_conteudo/boot.bin build/iso_conteudo/nucleo.bin
	@echo "  ISO  $@"
	@$(XORRISO) -as mkisofs -quiet -R -J \
		-b boot.bin -no-emul-boot -boot-load-size 32 \
		-o $@ build/iso_conteudo
	@ls -la $@

# --------------------------------------------------------------------------
# Limpeza
# --------------------------------------------------------------------------
limpar:
	@echo "  LIMPANDO"
	@rm -rf build
	@rm -f $(NOME_ISO)
