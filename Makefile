# ============================================================================
# ChaOS / Mailos - Makefile principal
# ----------------------------------------------------------------------------
# 3 pilares: bootloader > núcleo > espaço do usuário.
# Compila o carregador, o núcleo e o init do espaço do usuário, e gera a ISO.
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
          -nostdlib -I. -Ikernel -Ibuild -Icompartilhado
LDFLAGS := -T kernel/ligacao.ld -nostdlib -z noexecstack

USER_CFLAGS := -ffreestanding -fno-stack-protector -fno-pic -mno-red-zone \
          -mgeneral-regs-only -m64 -Wall -Wextra -O2 -g -fno-builtin -nostdlib \
          -I. -Iusuario -Ikernel -Ibuild -Icompartilhado
USER_LDFLAGS := -T usuario/link.ld -nostdlib -z noexecstack

NOME_ISO := ChaOS-Mailos-v0.1.iso

# --- núcleo (pilar 2) ---
FONTES_C := $(shell find kernel -name '*.c' | sort)
FONTES_ASM := $(shell find kernel -name '*.asm' | sort)
OBJETOS := $(patsubst kernel/%.c, build/%.o, $(FONTES_C)) \
           $(patsubst kernel/%.asm, build/%.o, $(FONTES_ASM))

# --- espaço do usuário (pilar 3) ---
USER_FONTES_C := $(shell find usuario -name '*.c' | sort) \
                 kernel/lib/texto.c kernel/lib/formatar.c
USER_FONTES_ASM := $(shell find usuario -name '*.S' | sort)
USER_OBJETOS := $(patsubst usuario/%.c, build/usuario_obj/%.o, $(shell find usuario -name '*.c' | sort)) \
                build/usuario_obj/libk/texto.o build/usuario_obj/libk/formatar.o \
                $(patsubst usuario/%.S, build/usuario_obj/%.o, $(USER_FONTES_ASM))

.PHONY: tudo nucleo iso limpar usuario

tudo: iso

# Identidade visual gerada a partir do JSON
build/tema_gerado.h: configuracao/identidade.json ferramentas/gerar_tema.py
	@mkdir -p build
	@$(PYTHON) ferramentas/gerar_tema.py

build/usuario_obj/ui/tema.o: build/tema_gerado.h

# --------------------------------------------------------------------------
# Espaço do usuário (pilar 3) - binário separado
# --------------------------------------------------------------------------
build/usuario_obj/%.o: usuario/%.c
	@mkdir -p $(dir $@)
	@echo "  CC   [usuario] $<"
	@$(CC) $(USER_CFLAGS) -c $< -o $@

build/usuario_obj/libk/%.o: kernel/lib/%.c
	@mkdir -p $(dir $@)
	@echo "  CC   [usuario/lib] $<"
	@$(CC) $(USER_CFLAGS) -c $< -o $@

build/usuario_obj/%.o: usuario/%.S
	@mkdir -p $(dir $@)
	@echo "  AS   [usuario] $<"
	@$(AS) -f elf64 $< -o $@

build/usuario/init.elf: $(USER_OBJETOS) usuario/link.ld
	@mkdir -p build/usuario
	@echo "  LD   $@"
	@$(LD) $(USER_LDFLAGS) -o $@ $(USER_OBJETOS)

build/usuario/init.bin: build/usuario/init.elf
	@mkdir -p build/usuario
	@echo "  BIN  $@"
	@$(OBJCOPY) -O binary $< $@
	@$(PYTHON) ferramentas/carimbar_cabecalho.py $@

usuario: build/usuario/init.bin

# --------------------------------------------------------------------------
# Núcleo (pilar 2)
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
# Carregador de inicialização (pilar 1)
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
iso: $(NOME_ISO)

$(NOME_ISO): build/estagio1_iso.bin build/estagio2.bin build/nucleo.bin build/usuario/init.bin
	@rm -rf build/iso_conteudo
	@mkdir -p build/iso_conteudo
	@cat build/estagio1_iso.bin build/estagio2.bin > build/iso_conteudo/chaos-arranque.mailos
	@truncate -s 16384 build/iso_conteudo/chaos-arranque.mailos
	@cp build/nucleo.bin build/iso_conteudo/chaos-nucleo.mailos
	@cp build/usuario/init.bin build/iso_conteudo/chaos-interface.mailos
	@echo "  ISO  $@"
	@$(XORRISO) -as mkisofs -quiet -R -J \
		-b chaos-arranque.mailos -no-emul-boot -boot-load-size 32 \
		-o $@ build/iso_conteudo
	@ls -la $@

# --------------------------------------------------------------------------
# Limpeza
# --------------------------------------------------------------------------
limpar:
	@echo "  LIMPANDO"
	@rm -rf build
	@rm -f $(NOME_ISO)
