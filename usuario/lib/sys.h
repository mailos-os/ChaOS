#ifndef CHAOS_USER_SYS_H
#define CHAOS_USER_SYS_H

#include "tipos.h"
#include "compartilhado/syscalls.h"

static inline u64 sys_chamar(u64 num, u64 a1, u64 a2, u64 a3, u64 a4, u64 a5)
{
    u64 ret;
    register u64 r10 asm("r10") = a4;
    register u64 r8 asm("r8") = a5;
    __asm__ volatile("int $0x80"
                     : "=a"(ret)
                     : "a"(num), "D"(a1), "S"(a2), "d"(a3), "r"(r10), "r"(r8)
                     : "memory", "rcx", "r11");
    return ret;
}

static inline u64 sys1(u64 n, u64 a1) { return sys_chamar(n, a1, 0, 0, 0, 0); }
static inline u64 sys2(u64 n, u64 a1, u64 a2) { return sys_chamar(n, a1, a2, 0, 0, 0); }
static inline u64 sys3(u64 n, u64 a1, u64 a2, u64 a3) { return sys_chamar(n, a1, a2, a3, 0, 0); }
static inline u64 sys4(u64 n, u64 a1, u64 a2, u64 a3, u64 a4) { return sys_chamar(n, a1, a2, a3, a4, 0); }

#endif
