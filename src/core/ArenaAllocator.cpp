/*
 * core/ArenaAllocator.cpp - PSP-3008 Arena Allocator Implementation
 * 
 * Handles memory management with PSP large memory support.
 * Integrates with sceKernelDcacheWritebackInvalidateAll for DMA.
 */

#include "ArenaAllocator.hpp"

// PSP large memory is already configured via -DPSP_LARGE_MEMORY=1
// This file provides the implementation

/* ------------------------------------------------------- */
/* ArenaAllocator Implementation                         */
/* ------------------------------------------------------- */

ArenaAllocator::ArenaAllocator(size_t totalSize, void* startAddr)
    : m_base(reinterpret_cast<void*>(0)), m_used(0), m_total(totalSize)
{
    /* Align start address to 64 bytes for MIPS cache-line alignment */
    uintptr_t addr = reinterpret_cast<uintptr_t>(startAddr);
    uintptr_t aligned = (addr + 63) & ~static_cast<uintptr_t>(63);
    
    /* Calculate usable size - from aligned address to end */
    m_base = reinterpret_cast<void*>(aligned);
    m_total = reinterpret_cast<char*>(m_base) - reinterpret_cast<char*>(nullptr) + totalSize;
    m_used = 0;
    
    /* Debug output */
#ifdef HK_DEBUG
    //printf("[ARENA] Initialized: total=%zu bytes, base=0x%08X\n", m_total, reinterpret_cast<uintptr_t>(m_base));
#endif
}

ArenaAllocator::~ArenaAllocator() = default;

void* ArenaAllocator::allocate(size_t size, size_t align) {
    /* Align requested size to 64 bytes */
    size_t alignedSize = (size + 63) & ~static_cast<size_t>(63);
    
    /* Check if we have enough space */
    if (m_used + alignedSize > m_total) {
        return nullptr;  /* Out of memory */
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

void ArenaAllocator::deallocate(void* ptr, size_t size) noexcept {
    /* Arena allocator does not support individual deallocations.
    All memory is reclaimed by resetting the arena. */
    (void)ptr;
    (void)size;
}

void ArenaAllocator::reset() {
    m_used = 0;
    /* Invalidate cache for DMA transfers */
    // sceKernelDcacheWritebackInvalidateAll();
}

size_t ArenaAllocator::getUsed() const noexcept {
    return m_used;
}

size_t ArenaAllocator::getTotal() const noexcept {
    return m_total;
}

size_t ArenaAllocator::getFree() const noexcept {
    return m_total - m_used;
}

bool ArenaAllocator::canAllocate(size_t size) const noexcept {
    size_t alignedSize = (size + 63) & ~static_cast<size_t>(63);
    return (m_used + alignedSize) <= m_total;
}

/* ------------------------------------------------------- */
/* PoolAllocator Implementation                          */
/* ------------------------------------------------------- */

template<typename T>
PoolAllocator<T>::PoolAllocator(size_t count) : m_count(count), m_usedCount(0) {
    /* Pre-allocate memory for all elements */
    m_data = new (std::nothrow) char[count * sizeof(T)];
    if (!m_data) {
        m_count = 0;
        return;
    }
    
    /* Initialize free list: link all indices together */
    /* m_freeList[0] = first free index */
    /* m_freeList[1..] = next pointers stored at idx+1 position */
    /* m_freeList[count-1] = SIZE_MAX (sentinel) */
    
    if (m_count > 0) {
        m_freeList[0] = 0;  /* First free index is 0 */
        for (size_t i = 0; i < m_count - 1; ++i) {
            /* Store next pointer at position i+1 */
            /* Next index is i+1, stored at position (i+1)+1 = i+2 */
            /* But we use a compact format: m_freeList[idx+1] = next_idx */
            if (i + 2 < m_count) {
                m_freeList[i + 1] = i + 1;  /* Next free index */
            }
        }
        m_freeList[m_count - 1] = SIZE_MAX;  /* Last one points to invalid */
    }
}

template<typename T>
PoolAllocator<T>::~PoolAllocator() {
    if (m_data) {
        delete[] m_data;
        m_data = nullptr;
    }
}

template<typename T>
size_t PoolAllocator<T>::allocate() {
    if (m_count == 0 || m_freeList[0] == SIZE_MAX) {
        return SIZE_MAX;  /* Pool is full or empty */
    }
    
    /* Get index from free list */
    size_t idx = m_freeList[0];
    
    /* Advance free list to next free slot.
    The next index is stored at position idx+1 in the free list array. */
    if (idx + 1 < m_count) {
        m_freeList[0] = m_freeList[idx + 1];
    } else {
        m_freeList[0] = SIZE_MAX;  /* This was the last free element */
    }
    
    /* Mark as used */
    m_usedCount++;
    
    return idx;
}

template<typename T>
void PoolAllocator<T>::deallocate(size_t idx) {
    if (idx >= m_count) return;
    
    /* Put index back at front of free list.
    The next pointer that was at idx+1 becomes the new head. */
    m_freeList[0] = (idx + 1 < m_count) ? (idx + 1) : SIZE_MAX;
    
    /* Mark as free */
    m_usedCount--;
}

template<typename T>
void PoolAllocator<T>::reset() {
    /* Rebuild free list - all elements become free */
    if (m_count > 0) {
        m_freeList[0] = 0;
        for (size_t i = 0; i < m_count - 1; ++i) {
            m_freeList[i + 1] = i + 1;
        }
        m_freeList[m_count - 1] = SIZE_MAX;
        m_usedCount = 0;
    }
}

template<typename T>
size_t PoolAllocator<T>::getUsedCount() const noexcept {
    return m_usedCount;
}

template<typename T>
size_t PoolAllocator<T>::getFreeCount() const noexcept {
    return m_count - m_usedCount;
}

// Explicit template instantiation for commonly used types
template class PoolAllocator<float>;
template class PoolAllocator<int>;
template class PoolAllocator<uint32_t>;
template class PoolAllocator<uint16_t>;
template class PoolAllocator<uint8_t>;
template class PoolAllocator<void*>;
