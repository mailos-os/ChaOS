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
AR       := ar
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

# --- núcleo (pilar 2): núcleo central + bibliotecas do sistema ---
KERNEL_CORE_C := kernel/nucleo.c
KERNEL_CORE_ASM := kernel/inicio.asm kernel/cabecalho.asm
KERNEL_CORE_OBJ := $(patsubst kernel/%.c, build/%.o, $(KERNEL_CORE_C)) \
                   $(patsubst kernel/%.asm, build/%.o, $(KERNEL_CORE_ASM))

# Módulos do kernel empacotados como bibliotecas (.bib)
KERNEL_LIB_ARQUITETURA := build/bibliotecas/kernel/arquitetura.bib
KERNEL_LIB_DRIVERS     := build/bibliotecas/kernel/drivers.bib
KERNEL_LIB_MEMORIA     := build/bibliotecas/kernel/memoria.bib
KERNEL_LIB_PROCESSOS   := build/bibliotecas/kernel/processos.bib
KERNEL_LIB_MAFS        := build/bibliotecas/kernel/sistema_arquivos.bib
KERNEL_LIB_SYSCALL     := build/bibliotecas/kernel/syscall.bib
KERNEL_LIB_TEXTO       := build/bibliotecas/kernel/texto.bib
KERNEL_LIB_FORMATAR    := build/bibliotecas/kernel/formatar.bib

KERNEL_LIBS := $(KERNEL_LIB_ARQUITETURA) $(KERNEL_LIB_DRIVERS) $(KERNEL_LIB_MEMORIA) \
               $(KERNEL_LIB_PROCESSOS) $(KERNEL_LIB_MAFS) $(KERNEL_LIB_SYSCALL) $(KERNEL_LIB_TEXTO) $(KERNEL_LIB_FORMATAR)

# Objetos dos módulos (linkagem direta = layout seguro/igual ao original)
KERNEL_MOD_OBJS := build/arquitetura/gdt.o build/arquitetura/interrupcoes.o build/arquitetura/isr.o build/arquitetura/pic.o build/arquitetura/temporizador.o \
                   build/drivers/mouse.o build/drivers/rtc.o build/drivers/serial.o build/drivers/teclado.o build/drivers/video.o \
                   build/memoria/fpm.o build/memoria/monte.o build/memoria/paginacao.o \
                   build/processos/processo.o build/processos/tarefas.o build/processos/troca.o \
                   build/sistema_arquivos/mafs.o build/sistema_arquivos/vfs.o \
                   build/syscall.o build/lib/texto.o build/lib/formatar.o

# Bibliotecas publicadas na ISO (pasta bibliotecas/, extensão .bib)
ISO_BIBS := build/bibliotecas/texto.bib build/bibliotecas/formatar.bib \
            build/bibliotecas/arquitetura.bib build/bibliotecas/drivers.bib \
            build/bibliotecas/memoria.bib build/bibliotecas/processos.bib \
            build/bibliotecas/sistema_arquivos.bib build/bibliotecas/syscall.bib

# --- espaço do usuário (pilar 3) ---
USER_FONTES_C := $(shell find usuario -name '*.c' -not -path 'usuario/launchers/*' | sort)
USER_FONTES_ASM := $(shell find usuario -name '*.S' | sort)
USER_OBJETOS := $(patsubst usuario/%.c, build/usuario_obj/%.o, $(USER_FONTES_C)) \
                $(patsubst usuario/%.S, build/usuario_obj/%.o, $(USER_FONTES_ASM))
USER_OBJETOS_SEM_INIT := $(filter-out build/usuario_obj/init.o,$(USER_OBJETOS))

# Aplicativos standalone (.mai) - um executável separado por app
APPS := arquivos configuracoes notas monitor
APP_MAIS := $(patsubst %, build/aplicativos/%.mai, $(APPS))
APP_OBJS := $(patsubst %, build/usuario_obj/launchers/%.o, $(APPS))

USER_LIB_TEXTO := build/bibliotecas/usuario/texto.bib
USER_LIB_FORMATAR := build/bibliotecas/usuario/formatar.bib

.PHONY: tudo nucleo iso limpar usuario bibliotecas aplicativos

tudo: iso

# Identidade visual gerada a partir do JSON
build/tema_gerado.h: configuracao/identidade.json ferramentas/gerar_tema.py
	@mkdir -p build
	@$(PYTHON) ferramentas/gerar_tema.py

build/usuario_obj/ui/tema.o: build/tema_gerado.h

# --------------------------------------------------------------------------
# Regras genéricas de compilação
# --------------------------------------------------------------------------
build/%.o: kernel/%.c
	@mkdir -p $(dir $@)
	@echo "  CC   $<"
	@$(CC) $(CFLAGS) -c $< -o $@

build/%.o: kernel/%.asm
	@mkdir -p $(dir $@)
	@echo "  AS   $<"
	@$(AS) -f elf64 $< -o $@

build/usuario_obj/%.o: usuario/%.c
	@mkdir -p $(dir $@)
	@echo "  CC   [usuario] $<"
	@$(CC) $(USER_CFLAGS) -c $< -o $@

build/usuario_obj/%.o: usuario/%.S
	@mkdir -p $(dir $@)
	@echo "  AS   [usuario] $<"
	@$(AS) -f elf64 $< -o $@

# --------------------------------------------------------------------------
# Bibliotecas do sistema (.bib) - kernel
# --------------------------------------------------------------------------
build/bibliotecas/kernel/arquitetura.bib: build/arquitetura/gdt.o build/arquitetura/interrupcoes.o build/arquitetura/isr.o build/arquitetura/pic.o build/arquitetura/temporizador.o
	@mkdir -p $(dir $@)
	@echo "  AR   $@"
	@$(AR) rcs $@ $^

build/bibliotecas/kernel/drivers.bib: build/drivers/mouse.o build/drivers/rtc.o build/drivers/serial.o build/drivers/teclado.o build/drivers/video.o
	@mkdir -p $(dir $@)
	@echo "  AR   $@"
	@$(AR) rcs $@ $^

build/bibliotecas/kernel/memoria.bib: build/memoria/fpm.o build/memoria/monte.o build/memoria/paginacao.o
	@mkdir -p $(dir $@)
	@echo "  AR   $@"
	@$(AR) rcs $@ $^

build/bibliotecas/kernel/processos.bib: build/processos/processo.o build/processos/tarefas.o build/processos/troca.o
	@mkdir -p $(dir $@)
	@echo "  AR   $@"
	@$(AR) rcs $@ $^

build/bibliotecas/kernel/sistema_arquivos.bib: build/sistema_arquivos/mafs.o build/sistema_arquivos/vfs.o
	@mkdir -p $(dir $@)
	@echo "  AR   $@"
	@$(AR) rcs $@ $^

build/bibliotecas/kernel/syscall.bib: build/syscall.o
	@mkdir -p $(dir $@)
	@echo "  AR   $@"
	@$(AR) rcs $@ $^

build/bibliotecas/kernel/texto.bib: build/lib/texto.o
	@mkdir -p $(dir $@)
	@echo "  AR   $@"
	@$(AR) rcs $@ $^

build/bibliotecas/kernel/formatar.bib: build/lib/formatar.o
	@mkdir -p $(dir $@)
	@echo "  AR   $@"
	@$(AR) rcs $@ $^

# Bibliotecas publicadas na ISO (nomes simples)
build/bibliotecas/texto.bib: build/lib/texto.o
	@mkdir -p $(dir $@)
	@echo "  AR   $@"
	@$(AR) rcs $@ $^

build/bibliotecas/formatar.bib: build/lib/formatar.o
	@mkdir -p $(dir $@)
	@echo "  AR   $@"
	@$(AR) rcs $@ $^

build/bibliotecas/arquitetura.bib: build/arquitetura/gdt.o build/arquitetura/interrupcoes.o build/arquitetura/isr.o build/arquitetura/pic.o build/arquitetura/temporizador.o
	@mkdir -p $(dir $@)
	@echo "  AR   $@"
	@$(AR) rcs $@ $^

build/bibliotecas/drivers.bib: build/drivers/mouse.o build/drivers/rtc.o build/drivers/serial.o build/drivers/teclado.o build/drivers/video.o
	@mkdir -p $(dir $@)
	@echo "  AR   $@"
	@$(AR) rcs $@ $^

build/bibliotecas/memoria.bib: build/memoria/fpm.o build/memoria/monte.o build/memoria/paginacao.o
	@mkdir -p $(dir $@)
	@echo "  AR   $@"
	@$(AR) rcs $@ $^

build/bibliotecas/processos.bib: build/processos/processo.o build/processos/tarefas.o build/processos/troca.o
	@mkdir -p $(dir $@)
	@echo "  AR   $@"
	@$(AR) rcs $@ $^

build/bibliotecas/sistema_arquivos.bib: build/sistema_arquivos/mafs.o build/sistema_arquivos/vfs.o
	@mkdir -p $(dir $@)
	@echo "  AR   $@"
	@$(AR) rcs $@ $^

build/bibliotecas/syscall.bib: build/syscall.o
	@mkdir -p $(dir $@)
	@echo "  AR   $@"
	@$(AR) rcs $@ $^

# --------------------------------------------------------------------------
# Bibliotecas do sistema (.bib) - espaço do usuário (compartilhadas)
# --------------------------------------------------------------------------
build/bibliotecas/obj/usuario/texto.o: kernel/lib/texto.c
	@mkdir -p $(dir $@)
	@echo "  CC   [lib/usuario] $<"
	@$(CC) $(USER_CFLAGS) -c $< -o $@

build/bibliotecas/obj/usuario/formatar.o: kernel/lib/formatar.c
	@mkdir -p $(dir $@)
	@echo "  CC   [lib/usuario] $<"
	@$(CC) $(USER_CFLAGS) -c $< -o $@

build/bibliotecas/usuario/texto.bib: build/bibliotecas/obj/usuario/texto.o
	@mkdir -p $(dir $@)
	@echo "  AR   $@"
	@$(AR) rcs $@ $^

build/bibliotecas/usuario/formatar.bib: build/bibliotecas/obj/usuario/formatar.o
	@mkdir -p $(dir $@)
	@echo "  AR   $@"
	@$(AR) rcs $@ $^

bibliotecas: $(ISO_BIBS) $(USER_LIB_TEXTO) $(USER_LIB_FORMATAR)

# --------------------------------------------------------------------------
# Espaço do usuário (pilar 3) - binário separado (desktop/shell)
# --------------------------------------------------------------------------
build/usuario/init.elf: $(USER_OBJETOS) $(USER_LIB_TEXTO) $(USER_LIB_FORMATAR) usuario/link.ld
	@mkdir -p build/usuario
	@echo "  LD   $@"
	@$(LD) $(USER_LDFLAGS) -o $@ $(USER_OBJETOS) $(USER_LIB_TEXTO) $(USER_LIB_FORMATAR)

build/usuario/init.bin: build/usuario/init.elf
	@mkdir -p build/usuario
	@echo "  BIN  $@"
	@$(OBJCOPY) -O binary $< $@
	@$(PYTHON) ferramentas/carimbar_cabecalho.py $@

# --------------------------------------------------------------------------
# Aplicativos standalone (um executável .mai por app)
# --------------------------------------------------------------------------
build/aplicativos/%.elf: build/usuario_obj/launchers/%.o $(USER_OBJETOS_SEM_INIT) $(USER_LIB_TEXTO) $(USER_LIB_FORMATAR) usuario/link.ld
	@mkdir -p build/aplicativos
	@echo "  LD   $@"
	@$(LD) $(USER_LDFLAGS) -o $@ $< $(USER_OBJETOS_SEM_INIT) $(USER_LIB_TEXTO) $(USER_LIB_FORMATAR)

build/aplicativos/%.mai: build/aplicativos/%.elf
	@mkdir -p build/aplicativos
	@echo "  BIN  $@"
	@$(OBJCOPY) -O binary $< $@
	@$(PYTHON) ferramentas/carimbar_cabecalho.py $@

aplicativos: $(APP_MAIS)

usuario: build/usuario/init.bin $(APP_MAIS)

# --------------------------------------------------------------------------
# Núcleo (pilar 2)
# --------------------------------------------------------------------------
build/nucleo.elf: $(KERNEL_CORE_OBJ) $(KERNEL_MOD_OBJS) kernel/ligacao.ld
	@echo "  LD   $@"
	@$(LD) $(LDFLAGS) -o $@ $(KERNEL_CORE_OBJ) $(KERNEL_MOD_OBJS)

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

$(NOME_ISO): build/estagio1_iso.bin build/estagio2.bin build/nucleo.bin build/usuario/init.bin $(APP_MAIS) $(ISO_BIBS)
	@rm -rf build/iso_conteudo
	@mkdir -p build/iso_conteudo/bibliotecas build/iso_conteudo/aplicativos
	@cat build/estagio1_iso.bin build/estagio2.bin > build/iso_conteudo/chaos-arranque.mailos
	@truncate -s 16384 build/iso_conteudo/chaos-arranque.mailos
	@printf '\105\116\106\062' | dd of=build/iso_conteudo/chaos-arranque.mailos bs=1 seek=16380 count=4 conv=notrunc status=none
	@cp build/nucleo.bin build/iso_conteudo/chaos-nucleo.mailos
	@cp build/usuario/init.bin build/iso_conteudo/chaos-interface.mailos
	@cp build/bibliotecas/texto.bib build/iso_conteudo/bibliotecas/texto.bib
	@cp build/bibliotecas/formatar.bib build/iso_conteudo/bibliotecas/formatar.bib
	@cp build/bibliotecas/arquitetura.bib build/iso_conteudo/bibliotecas/arquitetura.bib
	@cp build/bibliotecas/drivers.bib build/iso_conteudo/bibliotecas/drivers.bib
	@cp build/bibliotecas/memoria.bib build/iso_conteudo/bibliotecas/memoria.bib
	@cp build/bibliotecas/processos.bib build/iso_conteudo/bibliotecas/processos.bib
	@cp build/bibliotecas/sistema_arquivos.bib build/iso_conteudo/bibliotecas/sistema_arquivos.bib
	@cp build/bibliotecas/syscall.bib build/iso_conteudo/bibliotecas/syscall.bib
	@cp build/aplicativos/arquivos.mai build/iso_conteudo/aplicativos/arquivos.mai
	@cp build/aplicativos/configuracoes.mai build/iso_conteudo/aplicativos/configuracoes.mai
	@cp build/aplicativos/notas.mai build/iso_conteudo/aplicativos/notas.mai
	@cp build/aplicativos/monitor.mai build/iso_conteudo/aplicativos/monitor.mai
	@echo "  ISO  $@"
	@$(XORRISO) -as mkisofs -quiet -R -J \
		-b chaos-arranque.mailos -no-emul-boot -boot-load-size 32 -boot-info-table \
		-o $@ build/iso_conteudo
	@$(PYTHON) ferramentas/tornar_iso_hibrida_usb.py $@
	@ls -la $@

# --------------------------------------------------------------------------
# Limpeza
# --------------------------------------------------------------------------
limpar:
	@echo "  LIMPANDO"
	@rm -rf build
	@rm -f $(NOME_ISO)
