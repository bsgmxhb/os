#include "mm.h"
#include "defs.h"
#include "proc.h"
#include "stdlib.h"
#include "printk.h"
#include "syscalll.h"
#include <string.h>
extern struct task_struct *current;   
void syscall(struct pt_regs *regs){
    if(regs -> a7 == 64){
        uint64_t count = regs -> a2;
        char* buf = (char *)(regs -> a1);
        for(uint64_t i=0; i < count; i++ ){
            printk("%c",buf[i]);
        }
        regs -> a0 = count;
    }
    if(regs -> a7 == 172){
        uint64_t pid = (current -> pid);
        regs -> a0 = pid;
    }
    (regs -> sepc) += 4;
    return;

}