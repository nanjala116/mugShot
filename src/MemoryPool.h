#ifndef MEMORY_POOL_H
#define MEMORY_POOL_H

#include <cstddef> // For std::size_t
#include <iostream> // For logging

// Define the Detection struct that our MemoryPool will manage.
// This struct will hold the bounding box information for a detected face.
struct Detection {
	int x, y, width, height;

	// Constructor to easily initialize a Detection object
	Detection(int _x = 0, int _y = 0, int _w = 0, int _h = 0)
		: x(_x)
		, y(_y)
		, width(_w)
		, height(_h) { }
};

/**
 * @brief A simple, fixed-size pool allocator for objects of type T.
 * This allocator pre-allocates a large, contiguous block of memory (the "pool")
 * and hands out fixed-size chunks from it. This is much faster than calling
 * global `new` for each small object, especially in real-time applications.
 *
 * @tparam T The type of object this pool will manage (e.g., Detection).
 */
template <typename T>
class MemoryPool {
public:
	/**
     * @brief Constructs a MemoryPool with a specified capacity.
     * @param capacity The maximum number of objects of type T that the pool can hold.
     */
	explicit MemoryPool(std::size_t capacity);

	/**
     * @brief Destroys the MemoryPool, freeing the entire pre-allocated memory block.
     */
	~MemoryPool();

	/**
     * @brief Allocates a chunk of raw memory from the pool.
     * @return A pointer to the allocated memory, or nullptr if the pool is exhausted.
     */
	void * allocate();

	/**
     * @brief Returns a chunk of memory to the pool, making it available for reuse.
     * @param ptr A pointer to the memory block to deallocate.
     */
	void deallocate(void * ptr);

	/**
     * @brief Returns the current number of active (allocated) objects in the pool.
     */
	std::size_t getActiveAllocations() const { return m_active_allocations; }

private:
	// Disable copy constructor and assignment operator to prevent accidental copies.
	MemoryPool(const MemoryPool &) = delete;
	MemoryPool & operator=(const MemoryPool &) = delete;

	char * m_pool_start; // Pointer to the beginning of the pre-allocated memory block.
	char * m_next_free_block; // Pointer to the next available free block in the pool.
	std::size_t m_capacity; // Total number of objects the pool can hold.
	std::size_t m_active_allocations; // Counter for currently allocated objects.
};

#endif // MEMORY_POOL_H
