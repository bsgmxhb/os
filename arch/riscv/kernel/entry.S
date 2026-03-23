    .extern trap_handler
    .section .text.entry
    .extern dummy
    .globl __dummy
    .align 2
    .globl _traps
    .globl __switch_to
__switch_to:
    sd ra, 32(a0)
    sd sp, 40(a0)
    sd s0, 48(a0)
    sd s1, 56(a0)
    sd s2, 64(a0)
    sd s3, 72(a0)
    sd s4, 80(a0)
    sd s5, 88(a0)
    sd s6, 96(a0)
    sd s7, 104(a0)
    sd s8, 112(a0)
    sd s9, 120(a0)
    sd s10, 128(a0)
    sd s11, 136(a0)     
    csrr t1, sepc
    sd t1, 144(a0)
    csrr t1, sstatus
    sd t1, 152(a0)
    csrr t1, sscratch
    sd t1, 160(a0)
    csrr t1, satp
    li t2, 0x000fffffffffffff   #加一个偏移量写回task -> pgd
    and t1,t1, t2
    slli t1,t1, 12
    li t2, 0xffffffdf80000000
    add t1, t1, t2
    sd t1, 168(a0)  #将上一个线程的相关信息存入其结构体中

    ld ra, 32(a1)
    ld sp, 40(a1)
    ld s0, 48(a1)
    ld s1, 56(a1)
    ld s2, 64(a1)
    ld s3, 72(a1)
    ld s4, 80(a1)
    ld s5, 88(a1)
    ld s6, 96(a1)
    ld s7, 104(a1)
    ld s8, 112(a1)
    ld s9, 120(a1)
    ld s10, 128(a1)
    ld s11, 136(a1)     
    ld t1, 144(a1)
    csrw sepc, t1
    ld t1, 152(a1)
    csrw sstatus, t1
    ld t1, 160(a1)
    csrw  sscratch, t1
    ld t1, 168(a1)      #将下一个线程的相关信息存入寄存器中
    li t2, 0xffffffdf80000000
    sub t1, t1, t2
    li t0, 8
    slli t0, t0, 60 
    srli t1,t1, 12
    or t0, t0,t1
    csrw satp, t0
    sfence.vma zero, zero   #设置satp寄存器为下一个进程的页表
    ret
__dummy:
    # la t0, dummy
    # csrw sepc, t0
    csrr t1, sscratch
    mv t2, sp
    csrw sscratch, t2
    mv sp, t1           #切换用户与内核栈
    sret                
_traps:
    csrr t1, sscratch   
    beq t1, x0, unswap_1    #sscratch为0,不用切换
    csrr t1, sscratch
    mv t2, sp
    csrw sscratch, t2
    mv sp, t1           #切换用户栈和内核栈
unswap_1:
    addi sp, sp, -264   

    sd ra,   0(sp)
    sd sp,   8(sp)
    sd gp,  16(sp)
    sd tp,  24(sp)
    sd t0,  32(sp)
    sd t1,  40(sp)
    sd t2,  48(sp)
    sd s0,  56(sp)
    sd s1,  64(sp)
    sd a0,  72(sp)
    sd a1,  80(sp)
    sd a2,  88(sp)
    sd a3,  96(sp)
    sd a4, 104(sp)
    sd a5, 112(sp)
    sd a6, 120(sp)
    sd a7, 128(sp)
    sd s2, 136(sp)
    sd s3, 144(sp)
    sd s4, 152(sp)
    sd s5, 160(sp)
    sd s6, 168(sp)
    sd s7, 176(sp)
    sd s8, 184(sp)
    sd s9, 192(sp)
    sd s10,200(sp)
    sd s11,208(sp)
    sd t3, 216(sp)
    sd t4, 224(sp)
    sd t5, 232(sp)
    sd t6, 240(sp)
    sd x31,248(sp)   

    csrr t0, sepc       #将32个寄存器压入栈
    sd t0, 256(sp)
    csrr a0, scause
    csrr a1, sepc        #将scause，sepc的值传入函数参数寄存器
    mv a2, sp             #将结构体传入trap_handler
    call trap_handler   #调用trap_handler
    
    ld sp,   8(sp)
    ld ra,   0(sp)
    ld gp,  16(sp)
    ld tp,  24(sp)
    ld t0,  32(sp)
    ld t1,  40(sp)
    ld t2,  48(sp)
    ld s0,  56(sp)
    ld s1,  64(sp)
    ld a0,  72(sp)
    ld a1,  80(sp)
    ld a2,  88(sp)
    ld a3,  96(sp)
    ld a4, 104(sp)
    ld a5, 112(sp)
    ld a6, 120(sp)
    ld a7, 128(sp)
    ld s2, 136(sp)
    ld s3, 144(sp)
    ld s4, 152(sp)
    ld s5, 160(sp)
    ld s6, 168(sp)
    ld s7, 176(sp)
    ld s8, 184(sp)
    ld s9, 192(sp)
    ld s10,200(sp)
    ld s11,208(sp)
    ld t3, 216(sp)
    ld t4, 224(sp)
    ld t5, 232(sp)
    ld t6, 240(sp)
    ld x31,248(sp)

    ld t0, 256(sp)
    csrw sepc, t0       #出栈

    addi sp, sp, 264    #恢复栈指针
    csrr t1, sscratch   
    beq t1, x0, unswap_2
    csrr t1, sscratch
    mv t2, sp
    csrw sscratch, t2
    mv sp, t1
unswap_2:
    sret
