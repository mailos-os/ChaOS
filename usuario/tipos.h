/* ==========================================================================
 * ChaOS / Mailos - Tipos básicos do núcleo
 * --------------------------------------------------------------------------
 * Definições de tipos fundamentais usados em todo o sistema. Como o núcleo
 * não depende de nenhuma biblioteca externa, os tipos são declarados aqui.
 * ========================================================================== */
#ifndef CHAOS_TIPOS_H
#define CHAOS_TIPOS_H

typedef unsigned char      u8;
typedef signed char        i8;
typedef unsigned short     u16;
typedef signed short       i16;
typedef unsigned int       u32;
typedef signed int         i32;
typedef unsigned long long u64;
typedef signed long long   i64;
typedef unsigned long      tamanho_t;

#define NULO ((void *)0)
#define VERDADEIRO 1
#define FALSO 0

/* Empacotamento de estruturas binárias (mapa de memória, sistemas de arquivos) */
#define EMPACOTADO __attribute__((packed))
#define ALINHADO(n) __attribute__((aligned(n)))
#define TALVEZ_FALHE __attribute__((unused))

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

#endif
