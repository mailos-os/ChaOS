; ============================================================================
; ChaOS / Mailos - Estágio 1 (setor de inicialização)
; ----------------------------------------------------------------------------
; Primeiro código executado pelo firmware (BIOS). 512 bytes.
;
; Compatível com:
;   - CD/El Torito (sem emulação): BIOS carrega o boot image (boot-load-size)
;   - USB/HDD (ISO gravada com dd): BIOS carrega só este setor (MBR)
;
; Reserva a Boot Information Table (offset 8) para o xorriso.
; Se o estágio 2 não estiver completo, carrega o boot image inteiro via
; INT 13h AH=42h (detecta tamanho de setor 512/2048).
; ============================================================================

BITS 16
ORG 0x7C00

%define DESTINO_ESTAGIO2 0x7E00
%define MARCADOR_FIM_OFF 16380      ; offset do marcador no boot image (16KB-4)

inicio:
    jmp short inicio2
    nop

; Boot Information Table (preenchida pelo xorriso -boot-info-table).
times (8 - ($ - $$)) db 0
bi_pvd:       dd 0
bi_lba:       dd 0
bi_tamanho:   dd 0
bi_soma:      dd 0
bi_reservado: times 40 db 0

inicio2:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    cld
    sti
    mov [unidade_boot], dl

%ifdef MODO_ISO
    ; Já carregado por completo? (inicio do stage2 + marcador de fim)
    cmp dword [DESTINO_ESTAGIO2 + 3], 0x32534843  ; "CHS2"
    jne .carregar
    cmp dword [0x7C00 + MARCADOR_FIM_OFF], 0x32464E45 ; "ENF2"
    je .ja_carregado

.carregar:
    mov eax, [bi_lba]
    test eax, eax
    jz .ja_carregado              ; sem boot-info-table, confiar na BIOS

    ; Detectar tamanho de setor (AH=48h). Padrão: 512.
    mov word [bytes_setor], 512
    mov word [parametros_disco], 0x1A
    mov word [parametros_disco + 2], 0
    mov dl, [unidade_boot]
    mov ah, 0x48
    mov si, parametros_disco
    int 0x13
    jc .sem_tamanho
    mov ax, [parametros_disco + 24]
    test ax, ax
    jz .sem_tamanho
    mov [bytes_setor], ax
.sem_tamanho:
    cmp word [bytes_setor], 2048
    je .cd2048

    ; Dispositivo 512 bytes (USB/HDD): carregar stage2 em 0x7E00
    mov eax, [bi_lba]
    shl eax, 2                    ; 2048 -> 512
    inc eax                       ; pular estágio 1
    mov [dap_lba], eax
    mov dword [dap_lba + 4], 0
    mov eax, [bi_tamanho]
    add eax, 511
    shr eax, 9
    dec eax
    jz .ja_carregado
    cmp eax, 127
    jbe .qtd_ok
    mov eax, 127
.qtd_ok:
    mov [dap_setores], ax
    mov word [dap_off], DESTINO_ESTAGIO2
    mov word [dap_seg], 0
    mov si, dap
    mov dl, [unidade_boot]
    mov ah, 0x42
    int 0x13
    jc erro_disco
    jmp .ja_carregado

.cd2048:
    ; Dispositivo 2048 bytes (CD): carregar boot image inteiro em 0x7C00
    mov eax, [bi_lba]
    mov [dap_lba], eax
    mov dword [dap_lba + 4], 0
    mov eax, [bi_tamanho]
    add eax, 2047
    shr eax, 11                   ; /2048
    mov [dap_setores], ax
    mov word [dap_off], 0x7C00
    mov word [dap_seg], 0
    mov si, dap
    mov dl, [unidade_boot]
    mov ah, 0x42
    int 0x13
    jc erro_disco
    ; imagem completa recarregada: reinicia o estágio 1
    mov dl, [unidade_boot]
    jmp 0x0000:0x7C00

.ja_carregado:
    mov dl, [unidade_boot]
    jmp 0:DESTINO_ESTAGIO2
%else
    ; MBR de disco: ler 64 setores a partir do LBA 1 para 0x7E00.
    mov word  [dap_setores], 64
    mov word  [dap_off], DESTINO_ESTAGIO2
    mov word  [dap_seg], 0
    mov dword [dap_lba], 1
    mov dword [dap_lba + 4], 0
    mov si, dap
    mov dl, [unidade_boot]
    mov ah, 0x42
    int 0x13
    jc erro_disco
    mov dl, [unidade_boot]
    jmp 0:DESTINO_ESTAGIO2
%endif

erro_disco:
    mov si, mensagem_erro
.imprimir:
    lodsb
    test al, al
    jz .travar
    mov ah, 0x0E
    mov bx, 0x0007
    int 0x10
    push dx
    mov dx, 0x3F8
    out dx, al
    pop dx
    jmp .imprimir
.travar:
    cli
    hlt
    jmp .travar

unidade_boot: db 0
mensagem_erro: db "ChaOS: falha ao carregar o estagio 2.", 0

align 2
bytes_setor: dw 512
parametros_disco:
    dw 0x1A
    dw 0
    dd 0
    dd 0
    dd 0
    dq 0
    dw 0

align 4
dap:
    db 0x10
    db 0
dap_setores: dw 0
dap_off:     dw 0
dap_seg:     dw 0
dap_lba:     dq 0

times 510 - ($ - $$) db 0
dw 0xAA55
