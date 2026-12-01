#include "geheugen.h"

void define_page_memory_range_from_memory_descriptor(MemoryDescriptor *desc){
    const uint64_t LARGE_PAGE_SIZE = 2 * 1024 * 1024; // 2 MiB
    uint64_t region_start = desc->PhysicalStart;
    uint64_t region_size = desc->NumberOfPages * MEMORY_PAGE_SIZE;
    uint64_t region_end = region_start + region_size;

    // Map elke 2 MiB pagina die de regio overlapt: start naar beneden afgerond,
    // einde naar boven afgerond, zodat kop en staart van de regio niet verloren gaan
    uint64_t aligned_start = region_start & ~(LARGE_PAGE_SIZE - 1);
    uint64_t aligned_end = (region_end + LARGE_PAGE_SIZE - 1) & ~(LARGE_PAGE_SIZE - 1);

    for(uint64_t addr = aligned_start; addr < aligned_end; addr += LARGE_PAGE_SIZE){
        map_memory(master_page_table, (void*)addr, (void*)addr,0,0);
    }
}