// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

void freerange(void *pa_start, void *pa_end);

extern char end[]; // first address after kernel.
                   // defined by kernel.ld.

struct run {
  struct run *next;
};


struct spinlock cow_lock;
int cow_count[PHYSTOP/PGSIZE];

struct {
  struct spinlock lock;
  struct run *freelist;
} kmem;

void
kinit()
{
  for(int i = 0; i < PHYSTOP/PGSIZE; i++) {
    cow_count[i] = 0;
  }
  initlock(&kmem.lock, "kmem");
  initlock(&cow_lock,"ref");
  freerange(end, (void*)PHYSTOP);

}

void
freerange(void *pa_start, void *pa_end)
{
  char *p;
  p = (char*)PGROUNDUP((uint64)pa_start);
  for(; p + PGSIZE <= (char*)pa_end; p += PGSIZE)
    kfree(p);
}

// Free the page of physical memory pointed at by v,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)
void
kfree(void *pa)
{
  struct run *r;
  acquire(&cow_lock);
  if(cow_count[(uint64)pa/PGSIZE] >= 2) {
    cow_count[(uint64)pa/PGSIZE]--;
    release(&cow_lock);
    return;
  }
  release(&cow_lock);

  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");

  // Fill with junk to catch dangling refs.
  memset(pa, 1, PGSIZE);

  r = (struct run*)pa;

  acquire(&kmem.lock);
  r->next = kmem.freelist;
  kmem.freelist = r;
  release(&kmem.lock);
}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void *
kalloc(void)
{
  struct run *r;

  acquire(&kmem.lock);
  r = kmem.freelist;
  if(r)
    kmem.freelist = r->next;
  release(&kmem.lock);

  acquire(&cow_lock);
  cow_count[(uint64)r / PGSIZE] = 1;
  release(&cow_lock);

  if(r)
    memset((char*)r, 5, PGSIZE); // fill with junk
  return (void*)r;
}

/*
int 
cow_handler(pagetable_t pagetable, uint64 va) {
  if (va >= MAXVA) {
    return -1;
  }

  pte_t* pte = walk(pagetable, va, 0);

  if (pte == 0 || (*pte & PTE_V) == 0 || (*pte & PTE_U) == 0 || (*pte & PTE_COW) == 0) {
    return -1;
  }

  uint64 pa = PTE2PA(*pte);

  uint64 ka = (uint64)kalloc();

  if (ka == 0) {
    return -1;
  } else {
    memmove((char*)ka, (char*)pa, PGSIZE);                                                            

    uint64 flags = GET_PTE_COW(*pte);

    *pte = PA2PTE(ka) | flags | PTE_W;

    *pte &= (~PTE_COW);

    kfree((void*)pa);

    return 0;
  }
} */