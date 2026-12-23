; ============================================================================
; ChaOS / Mailos - Estágio 2 do carregador de inicialização
; ----------------------------------------------------------------------------
; Executado em modo real (16 bits) após o estágio 1. Responsabilidades:
;   1. Habilitar a linha A20 e usar o modo "unreal" para acessar 4 GiB;
;   2. Obter o mapa de memória via BIOS (INT 15h, E820);
;   3. Localizar e carregar o núcleo do ChaOS (varrendo a mídia pela
;      assinatura do cabeçalho) para a memória física 0x100000 (1 MiB);
;   4. Configurar o modo gráfico VBE com framebuffer linear;
;   5. Construir as tabelas de páginas, entrar no modo longo (64 bits)
;      e saltar para o núcleo.
;
; Layout de memória baixa usado:
;   0x2000  estrutura do controlador VBE
;   0x4000  informação do modo VBE
;   0x5000  quantidade de entradas do mapa de memória
;   0x5004  entradas do mapa de memória (E820)
;   0x6000  informação de inicialização passada ao núcleo
;   0x10000 buffer de transferência em blocos (64 KiB)
;   0x70000 tabelas de páginas (PML4, PDPT e 4 tabelas de diretório)
;   0x90000 pilha inicial em modo longo
; ============================================================================

BITS 16
ORG 0x7E00

%define MAGIA_ESTAGIO2   0x3254534D
%define MAGIA_NUCLEO     0x4B534F43    ; "COSK"
%define MAGIA_USUARIO    0x49535543    ; "CUSI" 
%define BOOTINFO         0x6000
%define MAPA_MEM         0x5004
%define INFO_MODO_VBE    0x4000
%define CTRL_VBE         0x2000
%define BUFFER           0x10000
%define LIMITE_VARREDURA 0x04000000    ; 64 MiB

inicio_estagio2:
    jmp short .real
    nop
    db 'CHS2'                       ; marcador para o estágio 1
.real:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    cld
    sti
    mov [unidade_boot], dl

    call iniciar_serial
    mov si, msg_inicio
    call imprimir_serial

    lgdt [gdt32_ptr]

    call habilitar_a20
    mov si, msg_a20
    call imprimir_serial

    call obter_mapa_memoria
    mov si, msg_mapa
    call imprimir_serial

    call carregar_nucleo
    mov si, msg_nucleo
    call imprimir_serial

    call carregar_usuario
    mov si, msg_usuario
    call imprimir_serial

    call configurar_vbe
    mov si, msg_vbe
    call imprimir_serial

    call preencher_bootinfo
    mov si, msg_longo
    call imprimir_serial
    call entrar_modo_longo
    jmp $                               ; nunca alcançado

; ===========================================================================
; Rotinas auxiliares
; ===========================================================================

; ---------------------------------------------------------------------------
; Serial (COM1, 0x3F8) - usada apenas para depuração
; ---------------------------------------------------------------------------
iniciar_serial:
    push ax
    push dx
    mov dx, 0x3F8 + 1
    xor al, al
    out dx, al                          ; desativa interrupções
    mov dx, 0x3F8 + 3
    mov al, 0x80
    out dx, al                          ; habilita DLAB
    mov dx, 0x3F8
    mov al, 1
    out dx, al                          ; divisor = 1 (115200 bps)
    mov dx, 0x3F8 + 1
    xor al, al
    out dx, al
    mov dx, 0x3F8 + 3
    mov al, 3
    out dx, al                          ; 8 bits, sem paridade, 1 stop
    mov dx, 0x3F8 + 2
    mov al, 0xC7
    out dx, al
    mov dx, 0x3F8 + 4
    mov al, 0x0B
    out dx, al
    pop dx
    pop ax
    ret

imprimir_serial:                        ; DS:SI = cadeia terminada em zero
    push ax
    push dx
    push si
.proximo:
    lodsb
    test al, al
    jz .fim
    mov dx, 0x3F8
    out dx, al
    jmp .proximo
.fim:
    pop si
    pop dx
    pop ax
    ret

imprimir_hex_serial:                    ; AL = byte a imprimir em hexadecimal
    pusha
    mov ah, al
    shr al, 4
    call .nibble
    mov al, ah
    and al, 0x0F
    call .nibble
    popa
    ret
.nibble:
    cmp al, 10
    jb .digito
    add al, 'a' - 10
    jmp .enviar
.digito:
    add al, '0'
.enviar:
    mov dx, 0x3F8
    out dx, al
    ret

imprimir_hex16_serial:                  ; AX em hexadecimal
    push ax
    mov al, ah
    call imprimir_hex_serial
    pop ax
    call imprimir_hex_serial
    ret

imprimir_tela:                          ; DS:SI = cadeia terminada em zero (BIOS)
    push ax
    push bx
    push si
.tela_proximo:
    lodsb
    test al, al
    jz .tela_fim
    mov ah, 0x0E
    mov bx, 0x0007
    int 0x10
    jmp .tela_proximo
.tela_fim:
    pop si
    pop bx
    pop ax
    ret

; ---------------------------------------------------------------------------
; Linha A20
; ---------------------------------------------------------------------------
habilitar_a20:
    push ax
    in al, 0x92
    test al, 2
    jnz .ja_ativa
    or al, 2
    and al, 0xFE
    out 0x92, al
.ja_ativa:
    mov ax, 0x2401
    int 0x15
    pop ax
    ret

; ---------------------------------------------------------------------------
; Mapa de memória (E820)
; ---------------------------------------------------------------------------
obter_mapa_memoria:
    pusha
    push es
    xor ax, ax
    mov es, ax
    mov di, MAPA_MEM
    xor ebx, ebx
    xor bp, bp
.laco:
    mov eax, 0xE820
    mov edx, 0x534D4150
    mov ecx, 24
    int 0x15
    jc .fim
    cmp eax, 0x534D4150
    jne .fim
    inc bp
    add di, 24
    test ebx, ebx
    jnz .laco
.fim:
    mov [0x5000], bp
    pop es
    popa
    ret

; ---------------------------------------------------------------------------
; Detecta a unidade de onde o núcleo será lido. A BIOS pode entregar em DL
; um número que não corresponde à mídia de inicialização (por exemplo 0x00
; ao iniciar por CD), então testamos os candidatos usuais com INT 13h AH=48h.
; ---------------------------------------------------------------------------
detectar_unidade:
    pusha
    mov al, [unidade_boot]
    mov [lista_unidades], al
    mov word [ptr_unidade], lista_unidades
.laco:
    mov si, [ptr_unidade]
    lodsb
    mov [ptr_unidade], si
    cmp al, 0xFF
    je .fim
    mov dl, al
    mov word [parametros_disco], 0x1A
    mov ah, 0x48
    mov si, parametros_disco
    int 0x13
    jc .laco
    mov [unidade_boot], dl
    movzx eax, word [parametros_disco + 24]
    test eax, eax
    jnz .salvar_setor
    mov eax, 512
.salvar_setor:
    mov [bytes_setor], eax
    jmp .fim
.fim:
    popa
    ret

; ---------------------------------------------------------------------------
; Carregamento do núcleo
; ---------------------------------------------------------------------------
carregar_nucleo:
    pusha
    push es

    ; --- detectar a unidade de inicialização e os parâmetros do disco ---
    call detectar_unidade

    ; --- limite de varredura = min(total de setores, 64MiB / bytes_setor) ---
    mov eax, LIMITE_VARREDURA
    xor edx, edx
    div dword [bytes_setor]
    mov [limite_setores], eax
    cmp dword [parametros_disco + 16], 0
    je .usar_limite
    ; usa o menor entre o limite e o total informado
    mov eax, [parametros_disco + 16]
    cmp eax, [limite_setores]
    jae .usar_limite
    mov [limite_setores], eax
.usar_limite:

    ; --- varredura setor a setor procurando a assinatura do núcleo ---
    mov dword [setor_atual], 1
.varrer:
    mov eax, [setor_atual]
    mov [dap_lba], eax
    mov dword [dap_lba + 4], 0
    mov word [dap_setores], 1
    mov word [dap_off], 0
    mov word [dap_seg], BUFFER >> 4
    mov si, dap
    mov dl, [unidade_boot]
    mov ah, 0x42
    int 0x13
    jc .erro_leitura
    mov ax, BUFFER >> 4
    mov es, ax
    cmp dword [es:8], MAGIA_NUCLEO
    je .achou
    xor ax, ax
    mov es, ax
    inc dword [setor_atual]
    mov eax, [setor_atual]
    cmp eax, [limite_setores]
    jb .varrer
    jmp .erro_nao_encontrado

.achou:
    mov ax, BUFFER >> 4
    mov es, ax
    mov edx, [es:16]                     ; tamanho total do núcleo
    xor ax, ax
    mov es, ax
    mov [tamanho_nucleo], edx
    mov eax, [tamanho_nucleo]
    mov ebx, [bytes_setor]
    add eax, ebx
    dec eax
    xor edx, edx
    div ebx
    mov [setores_nucleo], eax
    mov eax, [setor_atual]
    mov [lba_nucleo], eax

    ; setores por bloco de transferência = 65536 / bytes_setor
    mov eax, 65536
    xor edx, edx
    div dword [bytes_setor]
    mov [setores_por_bloco], eax

    mov dword [setor_lido], 0
.proximo_bloco:
    mov eax, [setores_nucleo]
    sub eax, [setor_lido]
    jz .fim_carga
    mov ebx, [setores_por_bloco]
    cmp eax, ebx
    jae .tamanho_bloco
    mov ebx, eax
.tamanho_bloco:
    mov eax, [lba_nucleo]
    add eax, [setor_lido]
    mov [dap_lba], eax
    mov dword [dap_lba + 4], 0
    mov [dap_setores], bx
    mov word [dap_off], 0
    mov word [dap_seg], BUFFER >> 4
    mov si, dap
    mov dl, [unidade_boot]
    mov ah, 0x42
    int 0x13
    jc .erro_leitura

    mov eax, ebx
    imul eax, [bytes_setor]
    mov [bytes_bloco], eax

    mov edi, [setor_lido]
    imul edi, [bytes_setor]
    add edi, 0x100000
    mov ecx, [bytes_bloco]
    call copiar_para_alto

    add [setor_lido], ebx
    jmp .proximo_bloco

.fim_carga:
    pop es
    popa
    ret

.erro_leitura:
    mov si, msg_erro_leitura
    call imprimir_serial
    mov al, ah
    call imprimir_hex_serial
    mov al, ' '
    mov dx, 0x3F8
    out dx, al
    mov al, [unidade_boot]
    call imprimir_hex_serial
    mov si, msg_fim_linha
    call imprimir_serial
    jmp parar
.erro_nao_encontrado:
    mov si, msg_erro_nucleo
    call imprimir_serial
    jmp parar
parar:
    cli
    hlt
    jmp parar

; ---------------------------------------------------------------------------
carregar_usuario:
    pusha
    push es

    ; --- detectar a unidade de inicialização e os parâmetros do disco ---
    call detectar_unidade

    ; --- limite de varredura = min(total de setores, 64MiB / bytes_setor) ---
    mov eax, LIMITE_VARREDURA
    xor edx, edx
    div dword [bytes_setor]
    mov [limite_setores], eax
    cmp dword [parametros_disco + 16], 0
    je .usar_limite
    ; usa o menor entre o limite e o total informado
    mov eax, [parametros_disco + 16]
    cmp eax, [limite_setores]
    jae .usar_limite
    mov [limite_setores], eax
.usar_limite:

    ; --- varredura setor a setor procurando a assinatura do núcleo ---
    mov dword [setor_atual], 1
.varrer:
    mov eax, [setor_atual]
    mov [dap_lba], eax
    mov dword [dap_lba + 4], 0
    mov word [dap_setores], 1
    mov word [dap_off], 0
    mov word [dap_seg], BUFFER >> 4
    mov si, dap
    mov dl, [unidade_boot]
    mov ah, 0x42
    int 0x13
    jc .erro_leitura
    mov ax, BUFFER >> 4
    mov es, ax
    cmp dword [es:8], MAGIA_USUARIO
    je .achou
    xor ax, ax
    mov es, ax
    inc dword [setor_atual]
    mov eax, [setor_atual]
    cmp eax, [limite_setores]
    jb .varrer
    jmp .erro_nao_encontrado

.achou:
    mov ax, BUFFER >> 4
    mov es, ax
    mov edx, [es:16]                     ; tamanho total do núcleo
    xor ax, ax
    mov es, ax
    mov [tamanho_usuario], edx
    mov eax, [tamanho_usuario]
    mov ebx, [bytes_setor]
    add eax, ebx
    dec eax
    xor edx, edx
    div ebx
    mov [setores_usuario], eax
    mov eax, [setor_atual]
    mov [lba_usuario], eax

    ; setores por bloco de transferência = 65536 / bytes_setor
    mov eax, 65536
    xor edx, edx
    div dword [bytes_setor]
    mov [setores_por_bloco], eax

    mov dword [setor_lido], 0
.proximo_bloco:
    mov eax, [setores_usuario]
    sub eax, [setor_lido]
    jz .fim_carga
    mov ebx, [setores_por_bloco]
    cmp eax, ebx
    jae .tamanho_bloco
    mov ebx, eax
.tamanho_bloco:
    mov eax, [lba_usuario]
    add eax, [setor_lido]
    mov [dap_lba], eax
    mov dword [dap_lba + 4], 0
    mov [dap_setores], bx
    mov word [dap_off], 0
    mov word [dap_seg], BUFFER >> 4
    mov si, dap
    mov dl, [unidade_boot]
    mov ah, 0x42
    int 0x13
    jc .erro_leitura

    mov eax, ebx
    imul eax, [bytes_setor]
    mov [bytes_bloco], eax

    mov edi, [setor_lido]
    imul edi, [bytes_setor]
    add edi, 0x400000
    mov ecx, [bytes_bloco]
    call copiar_para_alto

    add [setor_lido], ebx
    jmp .proximo_bloco

.fim_carga:
    pop es
    popa
    ret

.erro_leitura:
    mov si, msg_erro_leitura
    call imprimir_serial
    mov al, ah
    call imprimir_hex_serial
    mov al, ' '
    mov dx, 0x3F8
    out dx, al
    mov al, [unidade_boot]
    call imprimir_hex_serial
    mov si, msg_fim_linha
    call imprimir_serial
    jmp parar
.erro_nao_encontrado:
    mov si, msg_erro_usuario
    call imprimir_serial
    jmp parar

; ---------------------------------------------------------------------------
; copiar_para_alto: copia o buffer (0x10000) para a memória acima de 1 MiB
; Entrada: EDI = destino físico, ECX = quantidade de bytes (múltiplo de 4)
; Usa o modo "unreal" (segmentos planos de 4 GiB em modo real).
; ---------------------------------------------------------------------------
copiar_para_alto:
    pushad
    push ds
    push es
    cli
    mov eax, cr0
    or eax, 1
    mov cr0, eax
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov eax, cr0
    and eax, 0xFFFFFFFE
    mov cr0, eax

    mov esi, BUFFER
    shr ecx, 2
    a32 rep movsd                       ; endereçamento de 32 bits em modo real

    xor ax, ax
    mov ds, ax
    mov es, ax
    sti
    pop es
    pop ds
    popad
    ret

; ---------------------------------------------------------------------------
; Configuração do modo gráfico (VBE)
; ---------------------------------------------------------------------------
configurar_vbe:
    pusha
    push es
    xor ax, ax
    mov es, ax

    ; pedir informações VBE2 (algumas BIOSes exigem a assinatura)
    mov dword [CTRL_VBE], 'VBE2'
    mov ax, 0x4F00
    mov di, CTRL_VBE
    int 0x10
    cmp ax, 0x004F
    jne .falha

    ; lista de modos: ponteiro distante em [CTRL_VBE+14]=offset, +16=segmento
    mov ax, [CTRL_VBE + 14]
    mov [offset_lista], ax
    mov ax, [CTRL_VBE + 16]
    mov [segmento_lista], ax
    mov word [melhor_modo], 0xFFFF
    mov dword [melhor_area], 0

.proximo_modo:
    mov ax, [segmento_lista]
    mov es, ax
    mov si, [offset_lista]
    mov cx, [es:si]
    add word [offset_lista], 2
    cmp cx, 0xFFFF
    je .fim_lista
    test cx, cx
    jz .fim_lista
    ; modos anteriores a 0x110 são legados (<= 24 bits) e alguns travam a
    ; consulta 4F01 em certas implementações de VGA BIOS; não interessam
    cmp cx, 0x110
    jb .proximo_modo

    push es
    xor ax, ax
    mov es, ax
    mov ax, 0x4F01
    mov di, INFO_MODO_VBE
    int 0x10
    pop es
    cmp ax, 0x004F
    jne .proximo_modo

    ; suportado (bit 0) e com framebuffer linear (bit 7)?
    mov ax, [INFO_MODO_VBE]
    and ax, 0x0081
    cmp ax, 0x0081
    jne .proximo_modo
    cmp byte [INFO_MODO_VBE + 25], 32    ; 32 bits por pixel
    jne .proximo_modo
    cmp byte [INFO_MODO_VBE + 27], 6     ; modelo "cor direta"
    jne .proximo_modo

    ; resolução fixa 800x600 para máxima compatibilidade
    mov ax, [INFO_MODO_VBE + 18]
    cmp ax, 800
    jne .proximo_modo
    mov ax, [INFO_MODO_VBE + 20]
    cmp ax, 600
    jne .proximo_modo

    ; escolhe a maior área
    movzx eax, word [INFO_MODO_VBE + 18]
    movzx ebx, word [INFO_MODO_VBE + 20]
    imul eax, ebx
    cmp eax, [melhor_area]
    jbe .proximo_modo
    mov [melhor_area], eax
    mov [melhor_modo], cx
    jmp .proximo_modo

.fim_lista:
    mov cx, [melhor_modo]
    cmp cx, 0xFFFF
    jne .definir_modo

    ; fallback: tenta modos VBE conhecidos (32 bpp, framebuffer linear)
    mov si, modos_fallback
.tentar_fallback:
    mov cx, [si]
    cmp cx, 0xFFFF
    je .falha
    add si, 2
    push si
    xor ax, ax
    mov es, ax
    mov ax, 0x4F01
    mov di, INFO_MODO_VBE
    int 0x10
    pop si
    cmp ax, 0x004F
    jne .tentar_fallback
    mov ax, [INFO_MODO_VBE]
    and ax, 0x0081
    cmp ax, 0x0081
    jne .tentar_fallback
    cmp byte [INFO_MODO_VBE + 25], 32
    jne .tentar_fallback
    cmp byte [INFO_MODO_VBE + 27], 6
    jne .tentar_fallback
    jmp .definir_modo

.definir_modo:
    xor ax, ax
    mov es, ax
    mov ax, 0x4F01
    mov di, INFO_MODO_VBE
    int 0x10
    cmp ax, 0x004F
    jne .falha

    mov bx, cx
    or bx, 0x4000                       ; usar framebuffer linear
    mov ax, 0x4F02
    int 0x10
    cmp ax, 0x004F
    jne .falha

    ; --- modo definido com sucesso ---
    mov eax, [INFO_MODO_VBE + 40]
    mov [info_fb], eax
    test eax, eax
    jz .falha
    mov ax, [INFO_MODO_VBE + 16]
    mov [info_pitch], ax
    mov ax, [INFO_MODO_VBE + 18]
    mov [info_largura], ax
    mov ax, [INFO_MODO_VBE + 20]
    mov [info_altura], ax
    ; garante pitch mínimo = largura * 4
    movzx eax, word [info_largura]
    shl eax, 2
    movzx ebx, word [info_pitch]
    cmp ebx, eax
    jae .pitch_ok
    mov [info_pitch], ax
.pitch_ok:
    pop es
    popa
    ret

.falha:
    mov si, msg_erro_vbe
    call imprimir_serial
    call imprimir_tela
    cli
    hlt
    jmp $

; ---------------------------------------------------------------------------
; Informação de inicialização entregue ao núcleo (em 0x6000)
; ---------------------------------------------------------------------------
preencher_bootinfo:
    pusha
    push es
    xor ax, ax
    mov es, ax
    mov dword [BOOTINFO + 0], 0x4C49414D   ; "MAIL"
    mov dword [BOOTINFO + 4], 1
    mov eax, [info_fb]
    mov [BOOTINFO + 8], eax
    mov dword [BOOTINFO + 12], 0
    movzx eax, word [info_largura]
    mov [BOOTINFO + 16], eax
    movzx eax, word [info_altura]
    mov [BOOTINFO + 20], eax
    movzx eax, word [info_pitch]
    mov [BOOTINFO + 24], eax
    mov dword [BOOTINFO + 28], 32
    mov dword [BOOTINFO + 32], MAPA_MEM
    movzx eax, word [0x5000]
    mov [BOOTINFO + 36], eax
    mov eax, [tamanho_nucleo]
    mov [BOOTINFO + 40], eax
    mov dword [BOOTINFO + 44], 0
    mov dword [BOOTINFO + 48], 0x400000    ; usuario_endereco
    mov eax, [tamanho_usuario]
    mov [BOOTINFO + 52], eax
    pop es
    popa
    ret

; ---------------------------------------------------------------------------
; Entrada no modo longo (64 bits)
; ---------------------------------------------------------------------------
entrar_modo_longo:
    cli
    call construir_paginacao
    lgdt [gdt64_ptr]

    mov eax, 0x70000
    mov cr3, eax

    mov eax, cr4
    or eax, 0x20                        ; PAE
    mov cr4, eax

    mov ecx, 0xC0000080                 ; EFER
    rdmsr
    or eax, 0x100                       ; LME
    wrmsr

    mov eax, cr0
    or eax, 0x80000001                  ; PG | PE
    mov cr0, eax

    jmp 0x08:modo_longo

; ---------------------------------------------------------------------------
; Constrói a paginação de identidade para os primeiros 4 GiB
; (páginas de 2 MiB). PML4=0x70000, PDPT=0x71000, PDs=0x72000..0x75000.
; ---------------------------------------------------------------------------
construir_paginacao:
    pusha
    push es

    ; --- limpar as 6 páginas (0x70000..0x75FFF) ---
    mov ax, 0x7000
    mov es, ax
    xor di, di
    xor eax, eax
    mov ecx, 6 * 2048                  ; 6 páginas de 4096 bytes = 6*2048 dwords
    rep stosd

    ; --- PML4[0] -> PDPT ---
    mov ax, 0x7000
    mov es, ax
    xor di, di
    mov dword [es:di], 0x71000 | 3

    ; --- PDPT[0..3] -> PDs ---
    mov ax, 0x7100
    mov es, ax
    xor di, di
    mov eax, 0x72000 | 3
    mov ecx, 4
.laco_pdpt:
    mov [es:di], eax
    add eax, 0x1000
    add di, 8
    loop .laco_pdpt

    ; --- PDs: cada entrada cobre 2 MiB ---
    mov dword [indice_pd], 0
.laco_pd:
    mov ax, 0x7200
    mov bx, [indice_pd]
    shl bx, 8                         ; * 256 palavras de parágrafo = *0x1000
    add ax, bx
    mov es, ax
    xor di, di
    mov eax, [indice_pd]
    shl eax, 30                        ; i * 1 GiB
    mov ecx, 512
.laco_entrada:
    mov ebx, eax
    or ebx, 0x83                      ; presente | escrita | página grande
    mov [es:di], ebx
    add eax, 0x200000
    add di, 8
    loop .laco_entrada

    inc dword [indice_pd]
    cmp dword [indice_pd], 4
    jb .laco_pd

    pop es
    popa
    ret

; ===========================================================================
; Código de 64 bits
; ===========================================================================
BITS 64
modo_longo:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov rsp, 0x90000

    ; mensagem de depuração em 64 bits
    mov rsi, msg_64
.proximo_char:
    lodsb
    test al, al
    jz .pronto
    mov dx, 0x3F8
    out dx, al
    jmp .proximo_char
.pronto:
    mov edi, BOOTINFO
    mov rax, 0x100000
    jmp rax

; ===========================================================================
; Tabelas de descritores
; ===========================================================================
align 8
gdt32:
    dq 0
    dq 0x00CF9A000000FFFF              ; 0x08: código de 32 bits
    dq 0x00CF92000000FFFF              ; 0x10: dados de 32 bits (4 GiB)
gdt32_fim:
gdt32_ptr:
    dw gdt32_fim - gdt32 - 1
    dd gdt32

align 8
gdt64:
    dq 0
    dq 0x00AF9A000000FFFF              ; 0x08: código de 64 bits
    dq 0x00AF92000000FFFF              ; 0x10: dados de 64 bits
gdt64_fim:
gdt64_ptr:
    dw gdt64_fim - gdt64 - 1
    dd gdt64

; ===========================================================================
; Dados
; ===========================================================================
offset_lista:   dw 0
segmento_lista: dw 0
melhor_modo:    dw 0xFFFF
melhor_area:    dd 0

unidade_boot:      db 0
bytes_setor:       dd 512
limite_setores:    dd 0
setor_atual:       dd 0
lba_nucleo:        dd 0
setores_nucleo:    dd 0
setor_lido:        dd 0
setores_por_bloco: dd 0
bytes_bloco:       dd 0
tamanho_nucleo:    dd 0
lba_usuario:       dd 0
setores_usuario:   dd 0
tamanho_usuario:   dd 0
indice_pd:         dd 0

info_fb:      dd 0
info_pitch:   dw 0
info_largura: dw 0
info_altura:  dw 0

parametros_disco:
    dw 0x1A
    dw 0
    dd 0      ; cilindros
    dd 0      ; cabeças
    dd 0      ; setores por trilha
    dq 0      ; total de setores
    dw 0      ; bytes por setor

dap:
    db 0x10
    db 0
dap_setores: dw 0
dap_off:     dw 0
dap_seg:     dw 0
dap_lba:     dq 0

modos_fallback:    dw 0x115, 0x118, 0x112, 0xFFFF
msg_inicio:        db "S2: inicio", 13, 10, 0
msg_a20:           db "S2: A20 ok", 13, 10, 0
msg_mapa:          db "S2: mapa de memoria ok", 13, 10, 0
msg_nucleo:        db "S2: nucleo carregado", 13, 10, 0
msg_usuario:       db "S2: espaco do usuario carregado", 13, 10, 0
msg_vbe:           db "S2: VBE configurado", 13, 10, 0
msg_erro_leitura:  db "S2: erro de leitura do disco (ah/dl): ", 0
msg_fim_linha:     db 13, 10, 0
msg_longo:         db "S2: entrando em modo longo", 13, 10, 0
msg_64:            db "S2: 64 bits ok", 13, 10, 0

lista_unidades:    db 0, 0x9F, 0xE0, 0x80, 0x81, 0xFF
ptr_unidade:       dw 0
msg_erro_nucleo:   db "S2: nucleo nao encontrado", 13, 10, 0
msg_erro_usuario:  db "S2: espaco do usuario nao encontrado", 13, 10, 0
msg_erro_vbe:      db "S2: VBE indisponivel", 13, 10, 0
