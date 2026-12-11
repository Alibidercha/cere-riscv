/*****************************************************************************
 * This file is part of CERE.                                                *
 *                                                                           *
 * Copyright (c) 2016-2017, Universite de Versailles St-Quentin-en-Yvelines  *
 *                                                                           *
 * CERE is free software: you can redistribute it and/or modify it under     *
 * the terms of the GNU Lesser General Public License as published by        *
 * the Free Software Foundation, either version 3 of the License,            *
 * or (at your option) any later version.                                    *
 *                                                                           *
 * CERE is distributed in the hope that it will be useful,                   *
 * but WITHOUT ANY WARRANTY; without even the implied warranty of            *
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the             *
 * GNU General Public License for more details.                              *
 *                                                                           *
 * You should have received a copy of the GNU General Public License         *
 * along with CERE.  If not, see <http://www.gnu.org/licenses/>.             *
 *****************************************************************************/

#include <sys/types.h>
#include "types.h"

#if defined(__amd64__)
static inline void sigtrap(void) {
  asm volatile("int $3");
}

void hook_sigtrap(void) {
  asm volatile("mov %0,%%rax" : : "r"((register_t)SYS_hook));
  sigtrap();
}

void send_to_tracer(register_t arg) {
  asm volatile("mov %0,%%rax" : : "r"((register_t)SYS_dump));
  asm volatile("mov %0,%%rdi" : : "r"(arg));
  sigtrap();
}

struct tracer_buff_t tracer_buff = {
  .syscall = {0x0f, 0x05,                 /* syscall           */
              0xcc},                      /* int $3 (SIGTRAP)  */
  .unprotect_protect = {0x0f, 0x05,       /* syscall protect   */
                        0x4c, 0x89, 0xe0, /* mov    %r12,%rax  */
                        0x4c, 0x89, 0xef, /* mov    %r13,%rdi  */
                        0x4c, 0x89, 0xf6, /* mov    %r14,%rsi  */
                        0x4c, 0x89, 0xfa, /* mov    %r15,%rdx  */
                        0x0f, 0x05,       /* syscall unprotect */
                        0xcc}             /* int $3 (SIGTRAP)  */
};
#elif defined(__aarch64__)
static inline void sigtrap(void) {
  asm volatile("brk #0");
}

void hook_sigtrap(void) {
  asm volatile("mov x8, %0" : : "r"((register_t)SYS_hook) : "x8");
  sigtrap();
}

void send_to_tracer(register_t arg) {
  asm volatile("mov x8, %0" : : "r"((register_t)SYS_dump) : "x8");
  asm volatile("mov x0, %0" : : "r"((register_t)arg) : "x0");
  sigtrap();
}

struct tracer_buff_t tracer_buff = {
  .syscall = {0x01, 0x00, 0x00, 0xd4,            /* svc #0 syscall     */
              0x00, 0x00, 0x20, 0xd4},           /* brk #0 (SIGTRAP)   */
  .unprotect_protect = {0x01, 0x00, 0x00, 0xd4,  /* syscall protect    */
                        0xe0, 0x03, 0x13, 0xaa,  /* mov	x0, x19 */
                        0xe1, 0x03, 0x14, 0xaa,  /* mov	x1, x20 */
                        0xe2, 0x03, 0x15, 0xaa,  /* mov	x2, x21 */
                        0xe8, 0x03, 0x16, 0xaa,  /* mov	x8, x22 */
                        0x01, 0x00, 0x00, 0xd4,  /* syscall unprotect  */
                        0x00, 0x00, 0x20, 0xd4}  /* brk #0 (SIGTRAP)   */
};

#elif defined(__riscv)
static inline void sigtrap(void) {
  asm volatile(".option push\n\t"
               ".option norvc\n\t"
               "ebreak\n\t"
               ".option pop" : : : "memory");
}

void hook_sigtrap(void) {
  register register_t sys_num asm("a7") = (register_t)SYS_hook;
  asm volatile(".option push\n\t"
               ".option norvc\n\t"
               "ebreak\n\t"
               ".option pop"
               : : "r"(sys_num) : "memory");
}

void send_to_tracer(register_t arg) {
  register register_t sys_num asm("a7") = (register_t)SYS_dump;
  register register_t arg0 asm("a0") = arg;
  asm volatile(".option push\n\t"
               ".option norvc\n\t"
               "ebreak\n\t"
               ".option pop"
               : : "r"(sys_num), "r"(arg0) : "memory");
}

struct tracer_buff_t tracer_buff = {
  .syscall = {0x73, 0x00, 0x00, 0x00,            /* ecall (syscall)    */
              0x73, 0x00, 0x10, 0x00},           /* ebreak (SIGTRAP)   */
  .unprotect_protect = {0x73, 0x00, 0x00, 0x00,  /* ecall (protect)    */
                        0x13, 0x85, 0x09, 0x00,  /* mv a0, s3          */
                        0x93, 0x05, 0x0a, 0x00,  /* mv a1, s4          */
                        0x13, 0x86, 0x0a, 0x00,  /* mv a2, s5          */
                        0x93, 0x08, 0x0b, 0x00,  /* mv a7, s6          */
                        0x73, 0x00, 0x00, 0x00,  /* ecall (unprotect)  */
                        0x73, 0x00, 0x10, 0x00}  /* ebreak (SIGTRAP)   */
};
#endif
