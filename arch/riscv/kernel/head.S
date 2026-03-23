    .extern start_kernel
    .extern clock_set_next_event
    .extern mm_init
    .extern task_init
    .extern setup_vm
    .extern early_pgtbl
    .extern setup_vm_final
    .extern PA2VA_OFFSET
    .section .text.init
    .globl _start
_start:
    la sp, boot_stack_top #初始化sp指针至栈顶
    call setup_vm
    call relocate
    call mm_init
    call setup_vm_final
    call task_init
    
    la t0, _traps
    csrw stvec, t0        #将_traps段写入stvec
    li t0, (1 << 5)    
    csrs sie, t0          #将sie[stie]置1
    li t1,10000000
    rdtime t0
    add t0,t0,t1
    mv a0, t0
    li a7, 0x54494d45
    li a6, 0x00
    ecall                 #调用sbi_set_timer发送第一次时钟中断
    # csrr t0, sstatus
    # li t1, 0x2
    # or t0, t0, t1
    # csrw sstatus, t0      #将sstatus[sie]置1
    call start_kernel     #启动内核
relocate:
    # set ra = ra + PA2VA_OFFSET
    # set sp = sp + PA2VA_OFFSET (If you have set the sp before)
    li t0, 0xffffffdf80000000
    add ra ,ra, t0
    add sp, sp, t0

    # need a fence to ensure the new translations are in use
    sfence.vma zero, zero

    # set satp with early_pgtbl

    li t0, 8
    slli t0, t0, 60
    la t1, early_pgtbl
    srli t1,t1, 12
    or t0, t0,t1
    csrw satp, t0
    sfence.vma zero, zero
    ret
    .section .bss.stack
    .globl boot_stack
boot_stack:
    .space 4096 # <-- change to your stack size

    .globl boot_stack_top
boot_stack_top: