# PlayStation 1 CRT0 Startup Entry Point (MIPS-I R3000A)
.set noreorder
.set noat

.section .text.entry, "ax", @progbits
.global _start
.type _start, @function

_start:
    # 1. Initialize Stack Pointer ($sp = 0x801FFF00)
    lui     $sp, 0x8020
    addiu   $sp, $sp, -0x100

    # 2. Initialize Global Pointer ($gp)
    lui     $gp, 0x8001
    ori     $gp, $gp, 0x0000

    # 3. Clear BSS section
    lui     $t0, %hi(_bss_start)
    addiu   $t0, $t0, %lo(_bss_start)
    lui     $t1, %hi(_bss_end)
    addiu   $t1, $t1, %lo(_bss_end)

clear_bss_loop:
    sltu    $t2, $t0, $t1
    beqz    $t2, bss_cleared
    nop
    sw      $zero, 0($t0)
    addiu   $t0, $t0, 4
    b       clear_bss_loop
    nop

bss_cleared:
    # 4. Jump to main()
    jal     main
    nop

infinite_loop:
    b       infinite_loop
    nop

.size _start, . - _start
