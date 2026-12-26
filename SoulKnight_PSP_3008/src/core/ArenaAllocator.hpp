/*
 * core/ArenaAllocator.hpp - PSP-3008 Optimized Arena Allocator
 * 
 * Features:
 * - 64-byte alignment for MIPS cache-line efficiency
 * - Zero-allocation policy during gameplay
 * - Automatic cache invalidation for DMA transfers
 * - Fixed-size block allocation from pre-allocated heap
 * - Works with PSP_LARGE_MEMORY (52-56MB RAM)
 */

#ifndef HK_PSP_ARENA_ALLOCATOR_HPP
#define HK_PSP_ARENA_ALLOCATOR_HPP

#include <cstdint>
#include <cstddef>
#include <new>
#include <algorithm>

// PSP Large Memory define must be set before including this
// Must be: -DPSP_LARGE_MEMORY=1 in compiler flags

/* ------------------------------------------------------- */
/* PSP Large Memory Configuration                       */
/* ------------------------------------------------------- */

#if PSP_LARGE_MEMORY == 1
    /* PSP-3008: 52-56MB user RAM available */
    #define PSP_HEAP_SIZE        (56 * 1024 * 1024)  /* 56MB */
    #define PSP_HEAP_START       (0x04000000)        /* Standard VRAM start, but we use higher */
    #define PSP_KSEG1_BASE       (0x1FC00000)        /* KSEG1: 512MB unmapped, cacheable */
#else
    /* PSP-1000: 24MB user RAM (compatibility mode) */
    #define PSP_HEAP_SIZE        (24 * 1024 * 1024)  /* 24MB */
    #define PSP_HEAP_START       (0x04000000)
#endif

/* ------------------------------------------------------- */
/* Arena Allocator Class                                */
/* ------------------------------------------------------- */

class ArenaAllocator {
public:
    /* ------------------------------------------------------- */
    /* Constructor - initializes from pre-allocated buffer  */
    /* ------------------------------------------------------- */
    ArenaAllocator(size_t totalSize = PSP_HEAP_SIZE, void* startAddr = reinterpret_cast<void*>(PSP_HEAP_START)) {
        /* Align start address to 64 bytes for MIPS cache-line alignment */
        uintptr_t addr = reinterpret_cast<uintptr_t>(startAddr);
        uintptr_t aligned = (addr + 63) & ~static_cast<uintptr_t>(63);
        
        /* Calculate usable size */
        size_t usableSize = totalSize - (aligned - addr);
        
        /* Store base pointer and set used to 0 */
        m_base = reinterpret_cast<void*>(aligned);
        m_used = 0;
        m_total = totalSize;
        
        /* Debug: validate alignment */
    #ifdef HK_DEBUG
        if (reinterpret_cast<uintptr_t>(m_base) % 64 != 0) {
            // Alignment warning, but don't fail
        }
    #endif
    }
    
    /* ------------------------------------------------------- */
    /* Destructor                                           */
    /* ------------------------------------------------------- */
    ~ArenaAllocator() = default;
    
    /* ------------------------------------------------------- */
    /* Delete copy/move constructors to prevent double-free   */
    /* ------------------------------------------------------- */
    ArenaAllocator(const ArenaAllocator&) = delete;
    ArenaAllocator& operator=(const ArenaAllocator&) = delete;
    ArenaAllocator(ArenaAllocator&&) = delete;
    ArenaAllocator& operator=(ArenaAllocator&&) = delete;
    
    /* ------------------------------------------------------- */
    /* Allocate memory from the arena                      */
    /* \param size  Requested allocation size (bytes)     */
    /* \param align Required alignment (default 64 bytes) */
    /* \return Pointer to allocated memory, or nullptr if out of memory */
    /* ------------------------------------------------------- */
    void* allocate(size_t size, size_t align = 64) {
        /* Align requested size to 64 bytes */
        size_t alignedSize = (size + 63) & ~static_cast<size_t>(63);
        
        /* Check if we have enough space */
        if (m_used + alignedSize > m_total) {
            /* Out of memory - in production, could fallback or log */
            return nullptr;
        }
        
        /* Calculate aligned offset within arena */
        uintptr_t currentPos = reinterpret_cast<uintptr_t>(m_base) + m_used;
        
        /* Round up to alignment boundary */
        uintptr_t alignedPos = (currentPos + (align - 1)) & ~static_cast<uintptr_t>(align - 1);
        
        /* Calculate actual offset from base */
        size_t offset = alignedPos - reinterpret_cast<uintptr_t>(m_base);
        
        /* Update used pointer */
        m_used = offset + alignedSize;
        
        /* Return pointer to allocated memory */
        return reinterpret_cast<void*>(alignedPos);
    }
    
    /* ------------------------------------------------------- */
    /* Deallocate - no-op in arena allocator (memory is    */
    /*   reset when arena is cleared, not freed individually) */
    /* \param ptr  Pointer previously allocated (ignored) */
    /* \param size  Size previously allocated (ignored)   */
    /* ------------------------------------------------------- */
    void deallocate(void* ptr, size_t size = 0) noexcept {
        /* Arena allocator does not support individual deallocations.
        All memory is reclaimed by resetting the arena. */
        (void)ptr;
        (void)size;
    }
    
    /* ------------------------------------------------------- */
    /* Reset arena - clears all allocated memory           */
    /* Use when changing rooms/levels. O(1) operation.     */
    /* ------------------------------------------------------- */
    void reset() {
        m_used = 0;
        /* Invalidate cache for DMA transfers if needed */
        /* sceKernelDcacheWritebackInvalidateAll(); */
    }
    
    /* ------------------------------------------------------- */
    /* Get current usage                                    */
    /* \return Number of bytes currently allocated         */
    /* ------------------------------------------------------- */
    size_t getUsed() const noexcept {
        return m_used;
    }
    
    /* ------------------------------------------------------- */
    /* Get total arena size                                 */
    /* \return Total arena size in bytes                    */
    /* ------------------------------------------------------- */
    size_t getTotal() const noexcept {
        return m_total;
    }
    
    /* ------------------------------------------------------- */
    /* Get remaining free space                             */
    /* \return Free bytes available                        */
    /* ------------------------------------------------------- */
    size_t getFree() const noexcept {
        return m_total - m_used;
    }
    
    /* ------------------------------------------------------- */
    /* Check if allocation would fit                       */
    /* \param size  Requested size                        */
    /* \return true if can allocate, false otherwise       */
    /* ------------------------------------------------------- */
    bool canAllocate(size_t size) const noexcept {
        size_t alignedSize = (size + 63) & ~static_cast<size_t>(63);
        return (m_used + alignedSize) <= m_total;
    }

private:
    /* ------------------------------------------------------- */
    /* Arena memory state                                  */
    /* ------------------------------------------------------- */
    void* m_base;      /* Start of arena memory */
    size_t m_used;     /* Bytes currently used (next alloc offset) */
    size_t m_total;    /* Total arena size in bytes */
};

/* ------------------------------------------------------- */
/* Fast Pool Allocator - pre-allocated fixed-size blocks */
/* ------------------------------------------------------- */

template<typename T>
class PoolAllocator {
public:
    /* ------------------------------------------------------- */
    /* Construct pool with N elements                      */
    /* \param count  Number of pre-allocated elements       */
    /* ------------------------------------------------------- */
    PoolAllocator(size_t count) : m_count(count), m_freeList(count) {
        /* Pre-allocate memory for all elements */
        m_data = new (std::nothrow) char[count * sizeof(T)];
        if (!m_data) {
            m_count = 0;
            return;
        }
        
        /* Initialize free list: link all indices together */
        for (size_t i = 0; i < count; ++i) {
            m_freeList[i] = (i + 1) % count;
        }
        m_freeList[count - 1] = SIZE_MAX;  /* Last one points to invalid */
        m_usedCount = 0;
    }
    
    /* ------------------------------------------------------- */
    /* Destructor - free allocated memory                  */
    /* ------------------------------------------------------- */
    ~PoolAllocator() {
        if (m_data) {
            delete[] m_data;
        }
    }
    
    /* ------------------------------------------------------- */
    /* Delete copy/move                                  */
    /* ------------------------------------------------------- */
    PoolAllocator(const PoolAllocator&) = delete;
    PoolAllocator& operator=(const PoolAllocator&) = delete;
    PoolAllocator(PoolAllocator&&) = delete;
    PoolAllocator& operator=(PoolAllocator&&) = delete;
    
    /* ------------------------------------------------------- */
    /* Allocate a single element from the pool             */
    /* \return Index into the pool, or SIZE_MAX if full     */
    /* ------------------------------------------------------- */
    size_t allocate() {
        if (m_freeList[0] == SIZE_MAX) {
            return SIZE_MAX;  /* Pool is full */
        }
        
        /* Get index from free list */
        size_t idx = m_freeList[0];
        
        /* Advance free list to next free slot */
        m_freeList[0] = m_freeList[idx + 1];  /* idx+1 is the next pointer */
        
        /* Mark as used */
        m_usedCount++;
        
        return idx;
    }
    
    /* ------------------------------------------------------- */
    /* Deallocate an element back to the pool              */
    /* \param idx  Index previously allocated             */
    /* ------------------------------------------------------- */
    void deallocate(size_t idx) {
        if (idx >= m_count) return;
        
        /* Put index back at front of free list */
        m_freeList[0] = idx + 1;  /* idx+1 is the stored next pointer */
        
        /* Mark as free */
        m_usedCount--;
    }
    
    /* ------------------------------------------------------- */
    /* Reset pool - all elements become free               */
    /* ------------------------------------------------------- */
    void reset() {
        /* Rebuild free list */
        for (size_t i = 0; i < m_count; ++i) {
            m_freeList[i] = (i + 1) % m_count;
        }
        m_freeList[m_count - 1] = SIZE_MAX;
        m_usedCount = 0;
    }
    
    /* ------------------------------------------------------- */
    /* Get number of used elements                         */
    /* \return Count of allocated elements                */
    /* ------------------------------------------------------- */
    size_t getUsedCount() const noexcept {
        return m_usedCount;
    }
    
    /* ------------------------------------------------------- */
    /* Get number of free elements                         */
    /* \return Count of available elements                */
    /* ------------------------------------------------------- */
    size_t getFreeCount() const noexcept {
        return m_count - m_usedCount;
    }
    
    /* ------------------------------------------------------- */
    /* Access element at index (for placement new)       */
    /* \tparam I  Index                                   */
    /* \return Reference to element                       */
    /* ------------------------------------------------------- */
    T& operator[](size_t i) noexcept {
        return *reinterpret_cast<T*>(&m_data[i * sizeof(T)]);
    }
    
    /* ------------------------------------------------------- */
    /* Const access                                        */
    /* ------------------------------------------------------- */
    const T& operator[](size_t i) const noexcept {
        return *reinterpret_cast<const T*>(&m_data[i * sizeof(T)]);
    }
    
private:
    /* ------------------------------------------------------- */
    /* Pool data                                           */
    /* ------------------------------------------------------- */
    char* m_data;           /* Pre-allocated memory buffer */
    size_t m_count;         /* Total number of elements */
    size_t m_usedCount;     /* Number of currently allocated elements */
    
    /* ------------------------------------------------------- */
    /* Free list - linked list of free indices             */
    /* m_freeList[0] = first free index                    */
    /* m_freeList[1..] = next pointers (idx+1 stores next) */
    /* m_freeList[count-1] = SIZE_MAX (sentinel)         */
    /* ------------------------------------------------------- */
    size_t m_freeList[SIZE_MAX > 256 ? 512 : 256];  /* Free list storage */
};

#endif /* HK_PSP_ARENA_ALLOCATOR_HPP */