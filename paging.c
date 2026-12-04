#include "paging.h"

void map_page(uint32_t *table1, uint32_t vaddr, paddr_t paddr, uint32_t flags) {
    if (!is_aligned(vaddr, PAGE_SIZE))
        PANIC("unaligned vaddr %x", vaddr);

    if (!is_aligned(paddr, PAGE_SIZE))
        PANIC("unaligned paddr %x", paddr);

    uint32_t vpn1 = (vaddr >> 22) & 0x3ff;

    //if the page is invalid
    if ((table1[vpn1] & PAGE_V) == 0) {
        // Create the 1st level page table if it doesn't exist.
        uint32_t pt_paddr = alloc_pages(1);
        table1[vpn1] = ((pt_paddr >> OFFSET_BITS) << 10) | PAGE_V;
    }

    // Set the 2nd level page table entry to map the physical page.
    uint32_t vpn0 = (vaddr >> OFFSET_BITS) & 0x3ff;
    uint32_t *table0 = (uint32_t *) ((table1[vpn1] >> 10) << OFFSET_BITS);
    table0[vpn0] = ((paddr >> OFFSET_BITS) << VIRT_BITS) | flags | PAGE_V;
}

