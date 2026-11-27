#include "elfh.h"
#include "bestandensysteem.h"

static inline Elf64_Phdr *elf_pheader(Elf64_Ehdr *hdr) {
	return (Elf64_Phdr *)((uint64_t)hdr + hdr->e_phoff);
}

static inline Elf64_Phdr *elf_section(Elf64_Ehdr *hdr, int idx) {
	return &elf_pheader(hdr)[idx];
}

int execvp (const char *file, char *const argv[]){
    printk("=== execvp START: file=%s ===\n", file);
    
    void* g = bestand((char*)file);
    if(!g) {
        printk("ERROR: bestand() returned NULL\n");
        return 1;
    }
    define_linear_memory_block(g,0);

    Elf64_Ehdr *elfheader = (Elf64_Ehdr*) g;
    if(!(elfheader->e_ident[EI_MAG0]==ELFMAG0&&elfheader->e_ident[EI_MAG1]==ELFMAG1&&elfheader->e_ident[EI_MAG2]==ELFMAG2&&elfheader->e_ident[EI_MAG3]==ELFMAG3)){
        
        void runbasic(char* code,char* path);
        runbasic(g,(char*)file);
        return 2;
    }
    printk("File loaded at: %x\n", g);
    
    printk("ELF e_type: %d (expect 2)\n", elfheader->e_type);
    if(elfheader->e_type!=2){
        printk("ELF: e_type!=0x2 \n");
        return 1;
    }
    
    printk("ELF e_machine: %d (expect 62)\n", elfheader->e_machine);
    if(elfheader->e_machine!=0x3E){
        printk("ELF: e_machine!=0x3E \n");
        return 1;
    }
    
    printk("ELF e_phnum (segments): %d\n", elfheader->e_phnum);
    
    /**
     * WARNING: we need to do a paging check here
    **/
    for(Elf64_Half sec = 0 ; sec < elfheader->e_phnum ; sec++){
        Elf64_Phdr* phdrs = (Elf64_Phdr*) elf_section(elfheader,sec);
        printk("  Segment %d: type=%d, vaddr=%x, filesz=%d\n", 
               sec, phdrs->p_type, phdrs->p_vaddr, phdrs->p_filesz);
        
        if(phdrs->p_type==PT_LOAD){
            printk("    -> Copying to %x, size %d bytes\n", 
                   phdrs->p_vaddr, phdrs->p_filesz);
            memcpy((void*)phdrs->p_vaddr,(void*)((uint64_t)g + phdrs->p_offset),phdrs->p_filesz);
            define_linear_user_memory_block((void*)phdrs->p_vaddr);
            printk("    -> Copy done\n");
        }
    }
    
    uint64_t addr = elfheader->e_entry;
    printk("klaar\nentrypoint is op %x !\n",addr);
    printk("About to execute in USER MODE...\n");
    
    jump_to_usermode(addr);
}