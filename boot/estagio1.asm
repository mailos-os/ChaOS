; ============================================================================
; ChaOS / Mailos - Estágio 1 (setor de inicialização)
; ----------------------------------------------------------------------------
; Primeiro código executado pelo firmware (BIOS). 512 bytes, escrito do zero.
;
; Duas variantes são geradas a partir deste mesmo arquivo:
;   - MODO_ISO  : imagem de boot El Torito. A BIOS carrega o estágio 1 e o
;                 estágio 2 juntos em 0x7C00; basta saltar para 0x7E00.
;   - padrão    : MBR de disco. Lê o estágio 2 do disco (LBA 1..64) com as
;                 extensões EDD (INT 13h AH=42h) e salta para 0x7E00.
; ============================================================================

BITS 16
ORG 0x7C00

%define DESTINO_ESTAGIO2 0x7E00

inicio:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti
    mov [unidade_boot], dl

%ifdef MODO_ISO
    ; O estágio 2 já está na memória, carregado junto com esta imagem.
    mov dl, [unidade_boot]
    jmp 0:DESTINO_ESTAGIO2
%else
    ; Ler 64 setores (32 KiB) a partir do LBA 1 para 0x7E00.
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
    int 0x10
    jmp .imprimir
.travar:
    cli
    hlt
    jmp .travar

unidade_boot: db 0
mensagem_erro: db "ChaOS: falha ao carregar o estagio 2.", 0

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
