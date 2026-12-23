#!/usr/bin/env python3
"""Torna a ISO do ChaOS bootável também por USB/HDD (MBR).

O ISO já é bootável por El Torito (CD). Mas quando gravado em pendrive com
`dd`, muitas BIOSes tentam bootar como disco (MBR) e ignoram El Torito.
Este script escreve um MBR mínimo na área de sistema do ISO (primeiros
512 bytes) que carrega a imagem de boot El Torito para 0x7C00 e salta.

Não altera o boot El Torito; apenas adiciona compatibilidade USB/HDD.
"""
import struct
import sys


def ler_catalogo(iso):
    # Volume Descriptor de Boot El Torito no setor 17 (2048 bytes)
    iso.seek(17 * 2048)
    brvd = iso.read(2048)
    if brvd[0] != 0 or brvd[1:6] != b'CD001' or brvd[7:39].rstrip(b'\x00') != b'EL TORITO SPECIFICATION':
        raise SystemExit('ERRO: boot record El Torito nao encontrado')
    catalogo_lba = struct.unpack_from('<I', brvd, 0x47)[0]

    iso.seek(catalogo_lba * 2048)
    catalogo = iso.read(2048)

    # Entrada de validação + entrada inicial/padrão
    # Entrada inicial está no offset 32: boot indicator, boot media, load seg, sys type, 0, sector count, lba
    entrada = catalogo[32:64]
    indicador = entrada[0]
    if indicador != 0x88:
        raise SystemExit('ERRO: entrada de boot El Torito invalida')
    contagem_setores = struct.unpack_from('<H', entrada, 6)[0]  # setores de 512
    lba_2048 = struct.unpack_from('<I', entrada, 8)[0]
    return lba_2048, contagem_setores


def montar_mbr(lba_512, setores, total_setores_512):
    # Código MBR: carrega a imagem de boot para 0x7C00 via INT 13h AH=42h
    # Montado manualmente (pequeno e sem dependências).
    codigo = bytearray()
    def b(*xs): codigo.extend(xs)

    # cli; xor ax,ax; mov ds,ax; mov es,ax; mov ss,ax; mov sp,0x7C00; sti
    b(0xFA)                         # cli
    b(0x31, 0xC0)                   # xor ax,ax
    b(0x8E, 0xD8)                   # mov ds,ax
    b(0x8E, 0xC0)                   # mov es,ax
    b(0x8E, 0xD0)                   # mov ss,ax
    b(0xBC, 0x00, 0x7C)             # mov sp,0x7C00
    b(0xFB)                         # sti
    b(0x88, 0x16)                   # mov [drive], dl
    pos_drive_ref = len(codigo)
    b(0x00, 0x00)
    b(0xB4, 0x42)                   # mov ah,0x42
    b(0xBE)                         # mov si, dap
    pos_si_ref = len(codigo)
    b(0x00, 0x00)
    b(0x8A, 0x16)                   # mov dl,[drive]
    pos_drive_ref2 = len(codigo)
    b(0x00, 0x00)
    b(0xCD, 0x13)                   # int 0x13
    b(0x72, 0x0B)                   # jc err
    b(0x8A, 0x16)                   # mov dl,[drive]
    pos_drive_ref3 = len(codigo)
    b(0x00, 0x00)
    b(0xEA, 0x00, 0x7C, 0x00, 0x00) # jmp 0000:7C00

    # err:
    err_pos = len(codigo)
    b(0xBE)                         # mov si,msg
    pos_msg_ref = len(codigo)
    b(0x00, 0x00)
    # .p:
    p_pos = len(codigo)
    b(0xAC)                         # lodsb
    b(0x84, 0xC0)                   # test al,al
    b(0x74, 0x08)                   # jz .h
    b(0xB4, 0x0E)                   # mov ah,0x0E
    b(0xBB, 0x07, 0x00)             # mov bx,7
    b(0xCD, 0x10)                   # int 0x10
    b(0xEB)                         # jmp .p
    b((p_pos - (len(codigo) + 1)) & 0xFF)
    # .h:
    h_pos = len(codigo)
    b(0xF4)                         # hlt
    b(0xEB, 0xFD)                   # jmp .h

    # dados
    drive_pos = len(codigo)
    b(0x00)
    # alinhamento para DAP
    while len(codigo) % 4 != 0:
        b(0x00)
    dap_pos = len(codigo)
    b(0x10, 0x00)                   # tamanho, reservado
    b(setores & 0xFF, (setores >> 8) & 0xFF)
    b(0x00, 0x7C)                   # offset
    b(0x00, 0x00)                   # segmento
    b(lba_512 & 0xFF, (lba_512 >> 8) & 0xFF, (lba_512 >> 16) & 0xFF, (lba_512 >> 24) & 0xFF)
    b(0, 0, 0, 0)
    msg_pos = len(codigo)
    msg = b'ChaOS: falha boot USB\r\n\0'
    codigo.extend(msg)

    # patch refs (ORG 0x7C00)
    for pos in (pos_drive_ref, pos_drive_ref2, pos_drive_ref3):
        struct.pack_into('<H', codigo, pos, 0x7C00 + drive_pos)
    struct.pack_into('<H', codigo, pos_si_ref, 0x7C00 + dap_pos)
    struct.pack_into('<H', codigo, pos_msg_ref, 0x7C00 + msg_pos)

    if len(codigo) > 440:
        raise SystemExit(f'ERRO: MBR muito grande ({len(codigo)} bytes)')

    mbr = bytearray(512)
    mbr[:len(codigo)] = codigo

    # Partition table entry 1: bootable, tipo 0x17 (hidden IFS), começa em 0
    # (algumas BIOSes gostam de ver uma entrada)
    # disk signature
    struct.pack_into('<I', mbr, 440, 0x12345678)
    # partição 1 no offset 446
    pe = 446
    mbr[pe] = 0x80  # bootable
    mbr[pe + 1:pe + 4] = bytes([0x00, 0x02, 0x00])  # CHS inicio fictício
    mbr[pe + 4] = 0x17  # tipo
    mbr[pe + 5:pe + 8] = bytes([0xFE, 0xFF, 0xFF])  # CHS fim fictício
    struct.pack_into('<I', mbr, pe + 8, 0)  # LBA inicio
    struct.pack_into('<I', mbr, pe + 12, min(total_setores_512, 0xFFFFFFFF))

    mbr[510] = 0x55
    mbr[511] = 0xAA
    return bytes(mbr)


def main():
    if len(sys.argv) != 2:
        print('uso: tornar_iso_hibrida_usb.py <iso>', file=sys.stderr)
        sys.exit(2)
    caminho = sys.argv[1]
    with open(caminho, 'r+b') as iso:
        lba_2048, setores_512 = ler_catalogo(iso)
        lba_512 = lba_2048 * 4
        iso.seek(0, 2)
        tamanho = iso.tell()
        total_setores_512 = tamanho // 512
        mbr = montar_mbr(lba_512, setores_512, total_setores_512)
        iso.seek(0)
        iso.write(mbr)
    print(f'ISO híbrida USB: boot LBA2048={lba_2048} LBA512={lba_512} setores={setores_512}')


if __name__ == '__main__':
    main()
