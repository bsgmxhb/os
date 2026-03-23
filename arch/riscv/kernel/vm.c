#include "mm.h"
#include "defs.h"
#include "proc.h"
#include "stdlib.h"
#include "printk.h"
#include <string.h>
extern char _stext[];
extern char _srodata[];
extern char _sdata[];
void create_mapping(uint64_t *pgtbl, uint64_t va, uint64_t pa, uint64_t sz, uint64_t perm);
/* early_pgtbl: 用于 setup_vm 进行 1GiB 的映射 */
uint64_t early_pgtbl[512] __attribute__((__aligned__(0x1000)));
uint64_t swapper_pg_dir[512] __attribute__((__aligned__(0x1000)));
void setup_vm() {
   
    uint64_t pte = PHY_START ;
    pte = ((pte >> 12)<<10)|15;
    early_pgtbl[2] = early_pgtbl[384] = pte;
    
    /* 
     * 1. 由于是进行 1GiB 的映射，这里不需要使用多级页表 
     * 2. 将 va 的 64bit 作为如下划分： | high bit | 9 bit | 30 bit |
     *     high bit 可以忽略
     *     中间 9 bit 作为 early_pgtbl 的 index
     *     低 30 bit 作为页内偏移，这里注意到 30 = 9 + 9 + 12，即我们只使用根页表，根页表的每个 entry 都对应 1GiB 的区域
     * 3. Page Table Entry 的权限 V | R | W | X 位设置为 1
    **/
}
void setup_vm_final() {
    memset(swapper_pg_dir, 0x0, PGSIZE);

    // No OpenSBI mapping required
    uint64_t *second_tbl;
    
    second_tbl = (uint64_t*)kalloc();
    memset(second_tbl, 0x0, PGSIZE);
    swapper_pg_dir[384] = ((uint64_t)second_tbl - PA2VA_OFFSET) >> 12;
    swapper_pg_dir[384] = swapper_pg_dir[384] << 10;
    swapper_pg_dir[384] += 0x1;
    uint64_t va = VM_START + OPENSBI_SIZE;
    uint64_t pa = 0x80200000;
    uint64_t sz = (uint64_t)_srodata - (uint64_t)_stext;
    uint64_t perm = 0xb; 
    // mapping kernel text X|-|R|V
    create_mapping(second_tbl, va, pa, sz, perm);

    va = (uint64_t)_srodata;
    pa = pa + sz;
    sz = (uint64_t)_sdata - (uint64_t)_srodata;
    perm = 0x3;
    // mapping kernel rodata -|-|R|V
    create_mapping(second_tbl, va, pa, sz, perm);
    va = (uint64_t)_sdata;
    pa = pa + sz;
    sz =  PHY_END - pa;
    perm = 0x7;
    // mapping other memory -|W|R|V
    create_mapping(second_tbl, va, pa, sz, perm);
    uint64_t addr = ((uint64_t)swapper_pg_dir - PA2VA_OFFSET) >> 12 ;
    // set satp with swapper_pg_dir
    asm volatile(
        "li t0, 8\n"
        "slli t0, t0, 60\n"
        "mv t1, %0\n"
        "add t0, t0, t1\n"
        "csrw satp, t0\n"
        :
        :"r"(addr)
        :"memory","a0","a1","a2","a3","a4","a5","a6","a7"
    );
    // YOUR CODE HERE
    // flush TLB
    asm volatile("sfence.vma zero, zero");

    return;
}

/* 创建多级页表映射关系 */
/* 不要修改该接口的参数和返回值 */
void create_mapping(uint64_t *pgtbl, uint64_t va, uint64_t pa, uint64_t sz, uint64_t perm) {
    /*
     * pgtbl 为根页表的基地址
     * va, pa 为需要映射的虚拟地址、物理地址
     * sz 为映射的大小，单位为字节
     * perm 为映射的权限（即页表项的低 8 位）
     * 
     * 创建多级页表的时候可以使用 kalloc() 来获取一页作为页表目录
     * 可以使用 V bit 来判断页表项是否存在
    **/
    uint64_t * third_tbl;
    uint64_t num_page = sz >> 12;
    uint64_t va_start = va ;
    uint64_t ind;
    uint64_t ind_third;
    for(int i=0; i < num_page; i++){
        uint64_t ind = (va >> 21) & 0x1FF;
        if((pgtbl[ind]&(1)) == 0){
            third_tbl = (uint64_t*)kalloc();
            uint64_t ppn = (uint64_t)(((uint64_t)(third_tbl) - PA2VA_OFFSET) >> 12);
            pgtbl[ind] = (ppn << 10) | 1;
        }
        third_tbl = (uint64_t*)(((pgtbl[ind] >> 10) << 12));
        ind_third = (va & (0x00000000001ff000)) >> 12;
        third_tbl[ind_third] =  ((pa >> 12) <<  10) | perm;
        va += 0x1000;
        pa += 0x1000;
    }
}
// cearte_mapping_2主要是在开启虚拟地址后有一些取址上的变化而编写
void create_mapping_2(uint64_t *pgtbl, uint64_t va, uint64_t pa, uint64_t sz, uint64_t perm) {
    /*
     * pgtbl 为根页表的基地址
     * va, pa 为需要映射的虚拟地址、物理地址
     * sz 为映射的大小，单位为字节
     * perm 为映射的权限（即页表项的低 8 位）
     * 
     * 创建多级页表的时候可以使用 kalloc() 来获取一页作为页表目录
     * 可以使用 V bit 来判断页表项是否存在
    **/
    if(sz == 0) return;
    uint64_t * sec_tbl;
    uint64_t * third_tbl;
    uint64_t num_page = sz >> 12;
    uint64_t va_start = va ;
    uint64_t ind;
    uint64_t ind_third;
    uint64_t ind_sec;
    for(int i=0; i < num_page; i++){
        uint64_t ind = (va >> 30) & 0x1FF;
        if((pgtbl[ind]&(1)) == 0){
            sec_tbl = (uint64_t*)kalloc();
            uint64_t ppn = (uint64_t)(((uint64_t)(sec_tbl) - PA2VA_OFFSET) >> 12);
            pgtbl[ind] = (ppn << 10) | 1;
        }
        sec_tbl = (uint64_t*)((((pgtbl[ind] >> 10) << 12)) + PA2VA_OFFSET);
        ind = (va >> 21) & 0x1FF;
        if((sec_tbl[ind]&(1)) == 0){
            third_tbl = (uint64_t*)kalloc();
            uint64_t ppn = (uint64_t)(((uint64_t)(third_tbl) - PA2VA_OFFSET) >> 12);
            sec_tbl[ind] = (ppn << 10) | 1;
        }
        third_tbl = (uint64_t*)((((sec_tbl[ind] >> 10) << 12)) + PA2VA_OFFSET);
        ind_third = (va & (0x00000000001ff000)) >> 12;
        third_tbl[ind_third] =  ((pa >> 12) <<  10) | perm;
        va += 0x1000;
        pa += 0x1000;
    }
}