#include "MemoryPool.h"

//--------------------------------------------------------------
template <typename T>
MemoryPool<T>::MemoryPool(std::size_t capacity)
	: m_capacity(capacity)
	, m_active_allocations(0) {
	// Allocate one large contiguous block of memory on the heap.
	// This is where all our T objects will live.
	m_pool_start = new char[m_capacity * sizeof(T)];

	// Initialize the free list. We treat the pre-allocated pool
	// as a singly-linked list of free blocks.
	m_next_free_block = m_pool_start;
	for (std::size_t i = 0; i < m_capacity - 1; ++i) {
		char * current_block = m_pool_start + i * sizeof(T);
		char * next_block = m_pool_start + (i + 1) * sizeof(T);
		// Store the address of the next free block inside the current one.
		// We reinterpret the memory as a pointer-to-pointer to store the next address.
		*reinterpret_cast<char **>(current_block) = next_block;
	}
	// The last block in the list points to nullptr, signifying the end.
	char * last_block = m_pool_start + (m_capacity - 1) * sizeof(T);
	*reinterpret_cast<char **>(last_block) = nullptr;

	std::cout << "[MemoryPool] Initialized with capacity: " << m_capacity << " objects." << std::endl;
}

//--------------------------------------------------------------
template <typename T>
MemoryPool<T>::~MemoryPool() {
	// Free the entire pre-allocated memory block from the heap.
	delete[] m_pool_start;
	std::cout << "[MemoryPool] Destroyed. Total active allocations at exit: " << m_active_allocations << std::endl;
}

//--------------------------------------------------------------
template <typename T>
void * MemoryPool<T>::allocate() {
	if (!m_next_free_block) {
		// If m_next_free_block is nullptr, the pool is exhausted.
		std::cerr << "[MemoryPool] Error: Pool exhausted! Cannot allocate more memory." << std::endl;
		return nullptr;
	}

	// Get the current head of the free list (the next available block).
	char * allocated_block = m_next_free_block;

	// Advance the head of the free list to the next block.
	// The address of the next block was stored within the current block itself.
	m_next_free_block = *reinterpret_cast<char **>(allocated_block);

	m_active_allocations++;
	return allocated_block;
}

//--------------------------------------------------------------
template <typename T>
void MemoryPool<T>::deallocate(void * ptr) {
	if (!ptr) return; // Cannot deallocate a null pointer.

	// The block being returned now becomes the new head of the free list.
	// We store the old head's address inside this block.
	*reinterpret_cast<char **>(ptr) = m_next_free_block;
	m_next_free_block = static_cast<char *>(ptr);

	m_active_allocations--;
}

// Explicit template instantiation for common types to avoid linker errors.
// This is necessary because template implementations are in a .cpp file.
template class MemoryPool<Detection>;
