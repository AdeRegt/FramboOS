#include "geheugen.h"

void laad_geheugen(BootInfo *meme)
{
    MemoryInfo *memory_info = meme->memory_info;
    // Hier komt de code om het geheugen te initialiseren
    printk("Geheugen initialisatie gestart...\n");
    allocatie_geheugen_blok = NULL;
    paging_geheugen_blok = NULL;
    memory_info_pointer = memory_info;
    for(uint64_t offset = 0; offset < memory_info->mMapSize; offset += memory_info->mMapDescSize)
    {
        MemoryDescriptor *desc = (MemoryDescriptor *)((uint64_t)memory_info->mMap + offset);

        desc->VirtualStart = desc->PhysicalStart; // Identity mapping instellen
        if(desc->Type == MEMORY_TYPE_BOOT_SERVICES_CODE || desc->Type == MEMORY_TYPE_BOOT_SERVICES_DATA)
        {
            // Na ExitBootServices mag het OS al het boot-services-geheugen
            // vrij gebruiken; de firmware houdt zich er niet meer aan
            desc->Type = MEMORY_TYPE_CONVENTIONAL_MEMORY;
        }
        if(desc->Type == MEMORY_TYPE_CONVENTIONAL_MEMORY && desc->PhysicalStart >= (uint64_t)_KernelEnd)
        {
            if(allocatie_geheugen_blok == NULL && desc->NumberOfPages >= MEMORY_MIN_SIZE_FOR_ALLOCATION)
            {
                allocatie_geheugen_blok = desc;
                printk("Allocatie geheugen blok gevonden op %lx met grootte %lx pagina's\n", desc->PhysicalStart, desc->NumberOfPages);
            }
            else if(paging_geheugen_blok == NULL && desc->NumberOfPages >= MEMORY_MIN_SIZE_FOR_PAGING) // minimaal 2MB voor paging
            {
                paging_geheugen_blok = desc;
                printk("Paging geheugen blok gevonden op %lx met grootte %lx pagina's\n", desc->PhysicalStart, desc->NumberOfPages);
            }
        }
    }
    kernel_geheugen_blok = geheugenblok_van_address((uint64_t)laad_geheugen);
    video_geheugen_blok = geheugenblok_van_address((uint64_t)meme->graphics_info->BaseAddress);
    if(allocatie_geheugen_blok == NULL)
    {
        printk("Niet genoeg geheugen gevonden voor allocatie\n");for(;;);
    }
    if(paging_geheugen_blok == NULL)
    {
        printk("Niet genoeg geheugen gevonden voor paging\n");for(;;);
    }
    if(kernel_geheugen_blok == NULL)
    {
        printk("Niet genoeg geheugen gevonden voor kernel\n");for(;;);
    }
    #ifdef ENABLE_PAGING
    // Snapshot van de originele grenzen van het paging blok, vóórdat
    // alloc_page() er pagina's uit verbruikt (die muteren de descriptor)
    uint64_t paging_blok_start = paging_geheugen_blok->PhysicalStart;
    uint64_t paging_blok_paginas = paging_geheugen_blok->NumberOfPages;
    #endif
    printk("De kernel begint op %lx en eindigd op %lx en beslaat dus %lx \n",_KernelStart, _KernelEnd, (_KernelEnd - _KernelStart));
    
    #ifdef ENABLE_GDT 
    // Null descriptor
    gdt.null = (GDTEntry){0, 0, 0, 0, 0, 0};

    // Kernel Code: Access 0x9A, Flags 0x20 (L-bit voor 64-bit)
    gdt.kernel_code = (GDTEntry){0, 0, 0, 0x9A, 0x20, 0};
    
    // Kernel Data: Access 0x92
    gdt.kernel_data = (GDTEntry){0, 0, 0, 0x92, 0, 0};

    // User Data: Access 0xF2
    gdt.user_data = (GDTEntry){0, 0, 0, 0xF2, 0, 0};

    // User Code: Access 0xFA, Flags 0x20
    gdt.user_code = (GDTEntry){0, 0, 0, 0xFA, 0x20, 0};

    // TSS initialisatie (leegmaken)
    for(unsigned long i = 0; i < sizeof(TSS); i++) ((uint8_t*)&tss)[i] = 0;
    tss.iopb_offset = sizeof(TSS);
    
    // Setup kernel stack for TSS (used when switching from ring 3 to ring 0)
    // Allocate a kernel stack for handling interrupts from user mode
    tss.rsp0 = (uint64_t)alloc_page() + 0x1000;  // Stack grows downward, so point to end
    
    write_tss(&gdt.tss, (uint64_t)&tss);

    GDTPointer gdt_ptr;
    gdt_ptr.limit = sizeof(gdt) - 1;
    gdt_ptr.base = (uint64_t)&gdt;

    extern void flush_gdt(GDTPointer* ptr);
    flush_gdt(&gdt_ptr);
    
    // Laad de TSS selector (0x28)
    asm volatile("ltr %%ax" : : "a"(0x28));
    #else 
    printk("waarschuwing: GDT is uitgeschakeld.\n");
    #endif 

    #ifdef ENABLE_PAGING
    master_page_table = alloc_page();
    //en nu de precieze mapping volgens de memory descriptors:
    //alles wat bruikbaar is, behalve reserved, unusable en MMIO
    //(MMIO zoals de LAPIC wordt hieronder expliciet gemapt)
    for(uint64_t offset = 0; offset < memory_info->mMapSize; offset += memory_info->mMapDescSize)
    {
        MemoryDescriptor *desc = (MemoryDescriptor *)((uint64_t)memory_info->mMap + offset);
        if(desc->Type != MEMORY_TYPE_RESERVED && desc->Type != MEMORY_TYPE_UNUSABLE_MEMORY && desc->Type != MEMORY_TYPE_MEMORY_MAPPED_IO && desc->Type != MEMORY_TYPE_MEMORY_MAPPED_IO_PORT_SPACE){
            define_page_memory_range_from_memory_descriptor(desc);
        }
    }
    // Het paging blok via de snapshot mappen: de descriptor zelf is al
    // gemuteerd door de alloc_page() aanroepen hierboven
    define_page_memory_range(paging_blok_start, paging_blok_paginas);
    define_page_memory_range_from_memory_descriptor(allocatie_geheugen_blok);
    define_page_memory_range_from_memory_descriptor(kernel_geheugen_blok);
    // LAPIC MMIO: zit niet als bruikbaar geheugen in de memory map,
    // cache-disabled mappen anders werkt de APIC onbetrouwbaar
    define_linear_memory_block((void*)LAPIC_BASE, 1);
    define_linear_memory_block((void*)IOAPIC_BASE, 1);
    // Framebuffer: cache-disabled mappen (WB op video geheugen is traag/corrupt)
    for(int i = 0 ; i < 16 ; i++){
        map_memory(master_page_table, (void*)((uint64_t)meme->graphics_info->BaseAddress + (i*PAGE_GAP_SIZE)), (void*)((uint64_t)meme->graphics_info->BaseAddress + (i*PAGE_GAP_SIZE)),0,1);
    }
    asm volatile ("mov %0, %%cr3" : : "r" (master_page_table));
    #else 
    printk("waarschuwing: Paging is uitgeschakeld.\n");
    #endif

    #ifdef ENABLE_INTERUPTS
    cli();
    reset_pic();
    memset(&idtr, 0, sizeof(IDTR));
    memset(idt, 0, sizeof(IDTDescEntry) * IDT_MAX_DESCRIPTORS);
    idtr.Offset = (uintptr_t)&idt[0];
    idtr.Limit = (uint16_t)sizeof(IDTDescEntry) * IDT_MAX_DESCRIPTORS - 1;
    idt_set_entry(&idt[0x00], (void (*)(void)) error_interrupt_handler_0x00_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x01], (void (*)(void)) error_interrupt_handler_0x01_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x02], (void (*)(void)) error_interrupt_handler_0x02_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x03], (void (*)(void)) error_interrupt_handler_0x03_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x04], (void (*)(void)) error_interrupt_handler_0x04_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x05], (void (*)(void)) error_interrupt_handler_0x05_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x06], (void (*)(void)) error_interrupt_handler_0x06_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x07], (void (*)(void)) error_interrupt_handler_0x07_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x08], (void (*)(void)) error_interrupt_handler_0x08_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x09], (void (*)(void)) error_interrupt_handler_0x09_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x0A], (void (*)(void)) error_interrupt_handler_0x0A_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x0B], (void (*)(void)) error_interrupt_handler_0x0B_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x0C], (void (*)(void)) error_interrupt_handler_0x0C_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x0D], (void (*)(void)) error_interrupt_handler_0x0D_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x0E], (void (*)(void)) error_interrupt_handler_0x0E_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x0F], (void (*)(void)) error_interrupt_handler_0x0F_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x10], (void (*)(void)) error_interrupt_handler_0x10_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x11], (void (*)(void)) error_interrupt_handler_0x11_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x12], (void (*)(void)) error_interrupt_handler_0x12_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x13], (void (*)(void)) error_interrupt_handler_0x13_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x14], (void (*)(void)) error_interrupt_handler_0x14_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x15], (void (*)(void)) error_interrupt_handler_0x15_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x16], (void (*)(void)) error_interrupt_handler_0x16_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x17], (void (*)(void)) error_interrupt_handler_0x17_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x18], (void (*)(void)) error_interrupt_handler_0x18_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x19], (void (*)(void)) error_interrupt_handler_0x19_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x1A], (void (*)(void)) error_interrupt_handler_0x1A_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x1B], (void (*)(void)) error_interrupt_handler_0x1B_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x1C], (void (*)(void)) error_interrupt_handler_0x1C_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x1D], (void (*)(void)) error_interrupt_handler_0x1D_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x1E], (void (*)(void)) error_interrupt_handler_0x1E_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    idt_set_entry(&idt[0x1F], (void (*)(void)) error_interrupt_handler_0x1F_, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    for(int i = IDT_OFFSET ; i < 0xFF ; i++)
    {
        idt_set_entry(&idt[i], (void (*)(void)) default_interrupt_handler, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    }
    current_task = 0;
    max_task = 1;
    memset(&ct, 0, sizeof(task_t)*50);
    memcpy(ct[0].name, "Kernel main loop", 32);
    idt_set_entry(&idt[LAPIC_TIMER_VECTOR], (void (*)(void)) taskswitchstub, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);
    asm volatile ("lidt %0" : : "m"(idtr));
    sti();
    #else 
    printk("waarschuwing: Interrupts zijn uitgeschakeld.\n");
    #endif
}