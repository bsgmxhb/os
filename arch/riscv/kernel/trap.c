#include "stdint.h"
#include "printk.h"
#include "defs.h"
#include "proc.h"
#include "syscalll.h"
extern void syscall(struct pt_regs *regs);
void trap_handler(uint64_t scause, uint64_t sepc, struct pt_regs *regs) {
    // 通过 `scause` 判断 trap 类型
    // 如果是 interrupt 判断是否是 timer interrupt
    // 如果是 timer interrupt 则打印输出相关信息，并通过 `clock_set_next_event()` 设置下一次时钟中断
    // `clock_set_next_event()` 见 4.3.4 节
    // 其他 interrupt / exception 可以直接忽略，推荐打印出来供以后调试
    if((scause >> 63) == 1){                    //scause的首位为1，此trap即为interrupt
        if((scause & 0x7FFFFFFFFFFFFFFF) == 5){     //scause的后63位为5即为time interrupt
            
            clock_set_next_event();
            do_timer();                 
            //调用clock_set_next_event()函数以发送下一次时钟中断
        }
    }
    else if((scause >> 63) == 0){
        if(scause  == 8|| scause  == 9){
            syscall(regs);      //scause为8进行系统调用
        }
    }
    else {
        printk("not interrupt\n");
    }
}