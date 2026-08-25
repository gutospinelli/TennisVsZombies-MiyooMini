/* ARMv7 Linux CRT0, Syscall Wrappers, and EABI Math Helpers */
.syntax unified
.arch armv7-a
.arm

.section .text.entry, "ax", %progbits
.global _start
.type _start, %function

_start:
    mov fp, #0
    mov lr, #0
    bl main
    bl exit
1:  b 1b
.size _start, . - _start

.section .text, "ax", %progbits

/* EABI 32-bit unsigned integer divide */
.global __aeabi_uidiv
.type __aeabi_uidiv, %function
.global __aeabi_uidivmod
.type __aeabi_uidivmod, %function
__aeabi_uidiv:
__aeabi_uidivmod:
    cmp r1, #0
    beq .Ldiv_zero
    mov r2, #0
    mov r3, #1
.Ldiv_loop1:
    cmp r1, #0x80000000
    bcs .Ldiv_loop2
    cmp r1, r0
    bhi .Ldiv_loop2
    lsl r1, r1, #1
    lsl r3, r3, #1
    b .Ldiv_loop1
.Ldiv_loop2:
    cmp r0, r1
    bcc .Ldiv_step
    sub r0, r0, r1
    orr r2, r2, r3
.Ldiv_step:
    lsr r1, r1, #1
    lsr r3, r3, #1
    cmp r3, #0
    bne .Ldiv_loop2
    mov r1, r0
    mov r0, r2
    bx lr
.Ldiv_zero:
    mov r0, #0
    mov r1, #0
    bx lr

/* EABI 32-bit signed integer divide */
.global __aeabi_idiv
.type __aeabi_idiv, %function
.global __aeabi_idivmod
.type __aeabi_idivmod, %function
__aeabi_idiv:
__aeabi_idivmod:
    push {r4, lr}
    eor r4, r0, r1
    cmp r0, #0
    rsblt r0, r0, #0
    cmp r1, #0
    rsblt r1, r1, #0
    bl __aeabi_uidivmod
    cmp r4, #0
    rsblt r0, r0, #0
    pop {r4, pc}

/* int open(const char *pathname, int flags) -> syscall 5 */
.global open
.type open, %function
open:
    mov r2, #0
    mov r7, #5
    svc #0
    bx lr

/* int close(int fd) -> syscall 6 */
.global close
.type close, %function
close:
    mov r7, #6
    svc #0
    bx lr

/* ssize_t read(int fd, void *buf, size_t count) -> syscall 3 */
.global read
.type read, %function
read:
    mov r7, #3
    svc #0
    bx lr

/* ssize_t write(int fd, const void *buf, size_t count) -> syscall 4 */
.global write
.type write, %function
write:
    mov r7, #4
    svc #0
    bx lr

/* off_t lseek(int fd, off_t offset, int whence) -> syscall 19 */
.global lseek
.type lseek, %function
lseek:
    mov r7, #19
    svc #0
    bx lr

/* void exit(int status) -> syscall 1 */
.global exit
.type exit, %function
exit:
    mov r7, #1
    svc #0
2:  b 2b
