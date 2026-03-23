#include "mm.h"
#include "defs.h"
#include "proc.h"
#include "stdlib.h"
#include "printk.h"
#include "string.h"
#include "elf.h"
extern void __dummy(); 
struct task_struct *idle;           // idle process
struct task_struct *current;        // 指向当前运行线程的 task_struct
struct task_struct *task[NR_TASKS]; // 线程数组，所有的线程都保存在此
extern void __switch_to(struct task_struct *prev, struct task_struct *next);
extern uint64_t swapper_pg_dir[512] __attribute__((__aligned__(0x1000)));
extern char _sramdisk[];
extern char _eramdisk[];
extern void *memcpy(void *dst, void *src, uint64_t n);
void *memcpy(void *dst, void *src, uint64_t n) {
    char *cdst = (char *)dst;
    char *csrc = (char *)src;
    for (uint64_t i = 0; i < n; ++i)
        cdst[i] = csrc[i];
    return dst;
}
void load_program(struct task_struct *task);
void switch_to(struct task_struct *next) {
    if(next == current ) return ;
    else{
        printk("\n");
        printk("switch to [PID = %d PRIORITY = %d COUNTER = %d]\n",next->pid,next->priority,next->counter);
        struct task_struct *a;
        a = current;                //将next的值赋给current，同时临时变量a保存current的值方便__switch_to的调用
        current = next;
        __switch_to(a, next);
    }
}

void do_timer() {
    if(current == idle||current -> counter == 0) schedule();        //如果当前运行的线程是idle或者剩余时间片为0,直接调度
    else{
        current -> counter = current -> counter -1;
        if(current -> counter > 0) return;
        else{
            schedule();
        }
    }
    return ;
}
void schedule(){
    int id = 0;
    for(int i = 1; i < NR_TASKS; i++){
        if((task[i]->counter) > (task[id]-> counter) && (task[i] ->counter) > 0) id = i;    //找寻剩余时间片最大的且不为0的线程
    }
    if(id == 0){
        printk("\n");
        for(int i = 1;i < NR_TASKS; i++){
            task[i] -> counter = task[i] -> priority;
            printk("SET [PID = %d PRIORITY = %d COUNTER = %d]\n",i,task[i]->priority,task[i]->counter);     //如果所有线程剩余时间片都为0,将其priority赋给counter
        }
        schedule();         //赋值后再次调用调度函数
        return;
    }
    else{
        switch_to(task[id]);    //如果能找到剩余时间片最多的线程，调用switch_to函数切换至那个线程
        return;
    }
}
void task_init() {
    srand(2024);
    idle = kalloc();
    idle -> state = TASK_RUNNING;
    idle -> counter = idle -> priority = 0;
    current = task[0] = idle;
    idle -> pid = 0;                            //初始化idle线程
    for(int i = 1; i < NR_TASKS; i++){
        struct task_struct *a;
        a = kalloc();
        a -> state = TASK_RUNNING;
        a -> counter = 0;
        a -> priority = rand() % PRIORITY_MAX + PRIORITY_MIN;       //保证priority在MAX和MIN之间
        a -> pid = i;
        a -> thread.ra = (uint64_t)__dummy;
        a -> thread.sp = (uint64_t)a + PGSIZE;          //sp指向物理页高地址，即基地址加PGSIZE
        a -> thread.sepc = USER_START;
        a -> thread.sstatus &= ~(1 << 8);               //将SPP置0
        a -> thread.sstatus |= (1 << 18);               //将SUM置1
        a -> thread.sscratch = USER_END;
        a -> pgd = (uint64_t *)kalloc();
        for(int i = 0;i < 512; i++){
            a -> pgd[i] = swapper_pg_dir[i];
        }                                               //复制根页表
        load_program(a);
        uint64_t * second_tbl_ustack;
        uint64_t ustack = (uint64_t)kalloc();
        create_mapping_2(a -> pgd, USER_END - PGSIZE, ustack - PA2VA_OFFSET, PGSIZE, 31); //建立栈的映射

        task[i] = a;
    }
    // 1. 调用 kalloc() 为 idle 分配一个物理页
    // 2. 设置 state 为 TASK_RUNNING;
    // 3. 由于 idle 不参与调度，可以将其 counter / priority 设置为 0
    // 4. 设置 idle 的 pid 为 0
    // 5. 将 current 和 task[0] 指向 idle

    /* YOUR CODE HERE */

    // 1. 参考 idle 的设置，为 task[1] ~ task[NR_TASKS - 1] 进行初始化
    // 2. 其中每个线程的 state 为 TASK_RUNNING, 此外，counter 和 priority 进行如下赋值：
    //     - counter  = 0;
    //     - priority = rand() 产生的随机数（控制范围在 [PRIORITY_MIN, PRIORITY_MAX] 之间）
    // 3. 为 task[1] ~ task[NR_TASKS - 1] 设置 thread_struct 中的 ra 和 sp
    //     - ra 设置为 __dummy（见 4.2.2）的地址
    //     - sp 设置为该线程申请的物理页的高地址

    /* YOUR CODE HERE */

    printk("...task_init done!\n");
}

#if TEST_SCHED
#define MAX_OUTPUT ((NR_TASKS - 1) * 10)
char tasks_output[MAX_OUTPUT];
int tasks_output_index = 0;
char expected_output[] = "2222222222111111133334222222222211111113";
#include "sbi.h"
#endif

void dummy() {
    uint64_t MOD = 1000000007;
    uint64_t auto_inc_local_var = 0;
    int last_counter = -1;
    while (1) {
        if ((last_counter == -1 || current->counter != last_counter) && current->counter > 0) {
            if (current->counter == 1) {
                --(current->counter);   // forced the counter to be zero if this thread is going to be scheduled
            }                           // in case that the new counter is also 1, leading the information not printed.
            last_counter = current->counter;
            auto_inc_local_var = (auto_inc_local_var + 1) % MOD;
            printk("[PID = %d] is running. auto_inc_local_var = %d\n", current->pid, auto_inc_local_var);
            #if TEST_SCHED
            tasks_output[tasks_output_index++] = current->pid + '0';
            if (tasks_output_index == MAX_OUTPUT) {
                for (int i = 0; i < MAX_OUTPUT; ++i) {
                    if (tasks_output[i] != expected_output[i]) {
                        printk("\033[31mTest failed!\033[0m\n");
                        printk("\033[31m    Expected: %s\033[0m\n", expected_output);
                        printk("\033[31m    Got:      %s\033[0m\n", tasks_output);
                        sbi_system_reset(SBI_SRST_RESET_TYPE_SHUTDOWN, SBI_SRST_RESET_REASON_NONE);
                    }
                }
                printk("\033[32mTest passed!\033[0m\n");
                printk("\033[32m    Output: %s\033[0m\n", expected_output);
                sbi_system_reset(SBI_SRST_RESET_TYPE_SHUTDOWN, SBI_SRST_RESET_REASON_NONE);
            }
            #endif
        }
    }
}
void load_program(struct task_struct *task) {
    Elf64_Ehdr *ehdr = (Elf64_Ehdr *)_sramdisk;
    Elf64_Phdr *phdrs = (Elf64_Phdr *)(_sramdisk + ehdr->e_phoff);
    for (int i = 0; i < ehdr->e_phnum; ++i) {
        Elf64_Phdr *phdr = phdrs + i;
        if (phdr->p_type == PT_LOAD) {
            // alloc space and copy content
            uint64_t offset = phdr->p_vaddr & 0xfff;        //算出页内的offset
            uint64_t size = (phdr->p_memsz + offset + PGSIZE - 1);
            uint64_t num = (phdr->p_memsz + offset + PGSIZE - 1) / PGSIZE;
            char * uapp = (char *)alloc_pages(num);         
            memcpy(uapp + offset, _sramdisk + (phdr -> p_offset), phdr->p_filesz);// copy content,要加上offset，否则会出现映射错误
            if (phdrs -> p_memsz > phdrs -> p_filesz) {
                memset(uapp + phdrs -> p_filesz + offset, 0, phdrs -> p_memsz - phdrs -> p_filesz);
            }
            // do mapping
            create_mapping_2(task -> pgd,  phdr->p_vaddr, (uint64_t)uapp - PA2VA_OFFSET, size + PGSIZE, 31);// 建立映射
            // code...
        }
    }
    task->thread.sepc = ehdr->e_entry;
}