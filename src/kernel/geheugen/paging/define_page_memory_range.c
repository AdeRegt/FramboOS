#include "geheugen.h"

// Map een geheugenregio op basis van losse grenzen in plaats van een descriptor.
// Nodig voor het paging blok: alloc_page() mutereert de descriptor
// (NumberOfPages loopt terug, VirtualStart schuift op), dus een snapshot van
// de originele grenzen moet vóór de eerste alloc_page() genomen worden.
void define_page_memory_range(uint64_t physical_start, uint64_t number_of_pages){
    MemoryDescriptor desc;
    desc.PhysicalStart = physical_start;
    desc.NumberOfPages = number_of_pages;
    define_page_memory_range_from_memory_descriptor(&desc);
}
