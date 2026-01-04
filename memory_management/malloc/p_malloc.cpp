#include "p_malloc.h"
#include <cstdlib>
#include <cstring>
#include <atomic>

struct slab_node_t
{
	void* memory;
	u64 size;
	slab_node_t* next;
};

struct bucket_state_t
{
	allocation_header_t* free_list;
	u64 block_size;
	u64 total_blocks;
	u64 free_blocks;
};

static constexpr u64 g_header_size = __align_up<u64>((u64)sizeof(allocation_header_t), (u64)default_alignment);
static constexpr u64 g_bucket_sizes[] = { 32ull, 64ull, 128ull, 256ull, 512ull, 1024ull, 2048ull };
static constexpr u64 g_bucket_count = sizeof(g_bucket_sizes) / sizeof(g_bucket_sizes[0]);
static constexpr u64 g_blocks_per_slab = 64ull;

static bucket_state_t g_buckets[g_bucket_count];
static slab_node_t* g_slabs = nullptr;
static std::atomic_flag g_lock = ATOMIC_FLAG_INIT;

static u64 g_total_os_usage = 0;
static u64 g_total_alloc_bytes = 0;
static u64 g_total_used_bytes = 0;
static u64 g_total_free_bytes = 0;
static u64 g_num_allocations = 0;

static forceinline void lock() { while (g_lock.test_and_set(std::memory_order_acquire)) {} }
static forceinline void unlock() { g_lock.clear(std::memory_order_release); }

static forceinline void* os_alloc(u64 size)
{
#if defined(_MSC_VER)
	return _aligned_malloc(size, default_alignment);
#else
	return aligned_alloc(default_alignment, align_up<u64>(size, (u64)default_alignment));
#endif
}

static forceinline void os_free(void* ptr)
{
#if defined(_MSC_VER)
	_aligned_free(ptr);
#else
	free(ptr);
#endif
}

static u64 get_bucket_index(u64 size)
{
	for (u64 i = 0; i < g_bucket_count; ++i)
	{
		if (size <= g_bucket_sizes[i])
		{
			return i;
		}
	}
	return g_bucket_count;
}

static bool ensure_slab(bucket_state_t& bucket)
{
	const u64 block_bytes = g_header_size + bucket.block_size;
	const u64 slab_bytes = block_bytes * g_blocks_per_slab;
	void* memory = os_alloc(slab_bytes);
	if (!memory)
	{
		return false;
	}

	slab_node_t* node = (slab_node_t*)malloc(sizeof(slab_node_t));
	if (!node)
	{
		os_free(memory);
		return false;
	}

	u8* cursor = (u8*)memory;
	for (u64 i = 0; i < g_blocks_per_slab; ++i)
	{
		allocation_header_t* header = (allocation_header_t*)(cursor + (block_bytes * i));
		header->free = true;
		header->size = 0;
		header->next = bucket.free_list;
		header->previous = nullptr;
		if (bucket.free_list)
		{
			bucket.free_list->previous = header;
		}
		bucket.free_list = header;
	}

	node->memory = memory;
	node->size = slab_bytes;
	node->next = g_slabs;
	g_slabs = node;

	bucket.total_blocks += g_blocks_per_slab;
	bucket.free_blocks += g_blocks_per_slab;
	g_total_os_usage += slab_bytes;
	g_total_free_bytes += bucket.block_size * g_blocks_per_slab;
	return true;
}

void __perc_malloc_init()
{
	lock();
	for (u64 i = 0; i < g_bucket_count; ++i)
	{
		g_buckets[i].free_list = nullptr;
		g_buckets[i].block_size = g_bucket_sizes[i];
		g_buckets[i].total_blocks = 0;
		g_buckets[i].free_blocks = 0;
	}
	g_slabs = nullptr;
	g_total_os_usage = 0;
	g_total_alloc_bytes = 0;
	g_total_used_bytes = 0;
	g_total_free_bytes = 0;
	g_num_allocations = 0;
	unlock();
}

void __perc_malloc_shutdown()
{
	lock();
	slab_node_t* slab = g_slabs;
	while (slab)
	{
		os_free(slab->memory);
		slab_node_t* next = slab->next;
		free(slab);
		slab = next;
	}
	g_slabs = nullptr;
	for (u64 i = 0; i < g_bucket_count; ++i)
	{
		g_buckets[i].free_list = nullptr;
		g_buckets[i].total_blocks = 0;
		g_buckets[i].free_blocks = 0;
	}
	g_total_os_usage = 0;
	g_total_alloc_bytes = 0;
	g_total_used_bytes = 0;
	g_total_free_bytes = 0;
	g_num_allocations = 0;
	unlock();
}

void* __perc_alloc(u64 size)
{
	if (size == 0)
	{
		return nullptr;
	}

	u64 bucket_index = get_bucket_index(size);
	if (bucket_index == g_bucket_count)
	{
		u64 payload = align_up<u64>(size, (u64)default_alignment);
		u64 total = g_header_size + payload;
		void* memory = os_alloc(total);
		if (!memory)
		{
			return nullptr;
		}

		lock();
		allocation_header_t* header = (allocation_header_t*)memory;
		header->free = false;
		header->size = size;
		header->next = nullptr;
		header->previous = nullptr;
		g_total_os_usage += total;
		g_total_alloc_bytes += payload;
		g_total_used_bytes += size;
		++g_num_allocations;
		unlock();
		return (u8*)memory + g_header_size;
	}

	lock();
	bucket_state_t& bucket = g_buckets[bucket_index];
	if (!bucket.free_list)
	{
		if (!ensure_slab(bucket))
		{
			unlock();
			return nullptr;
		}
	}

	allocation_header_t* header = bucket.free_list;
	bucket.free_list = header->next;
	if (bucket.free_list)
	{
		bucket.free_list->previous = nullptr;
	}
	header->free = false;
	header->size = size;
	header->next = nullptr;
	header->previous = nullptr;

	--bucket.free_blocks;
	g_total_free_bytes -= bucket.block_size;
	g_total_alloc_bytes += bucket.block_size;
	g_total_used_bytes += size;
	++g_num_allocations;
	unlock();

	return (u8*)header + g_header_size;
}

bool __perc_free(void* ptr)
{
	if (!ptr)
	{
		return false;
	}

	allocation_header_t* header = (allocation_header_t*)((u8*)ptr - g_header_size);
	lock();
	if (header->free)
	{
		unlock();
		return false;
	}

	u64 size = header->size;
	u64 bucket_index = get_bucket_index(size);
	if (bucket_index == g_bucket_count)
	{
		u64 payload = align_up<u64>(size, (u64)default_alignment);
		u64 total = g_header_size + payload;
		g_total_os_usage -= total;
		g_total_alloc_bytes -= payload;
		g_total_used_bytes -= size;
		--g_num_allocations;
		unlock();
		os_free(header);
		return true;
	}

	bucket_state_t& bucket = g_buckets[bucket_index];
	header->free = true;
	header->next = bucket.free_list;
	header->previous = nullptr;
	if (bucket.free_list)
	{
		bucket.free_list->previous = header;
	}
	bucket.free_list = header;
	++bucket.free_blocks;

	g_total_alloc_bytes -= bucket.block_size;
	g_total_used_bytes -= size;
	g_total_free_bytes += bucket.block_size;
	--g_num_allocations;
	unlock();
	return true;
}

void* __perc_realloc(void* ptr, u64 new_size)
{
	if (!ptr)
	{
		return __perc_alloc(new_size);
	}
	if (new_size == 0)
	{
		__perc_free(ptr);
		return nullptr;
	}

	allocation_header_t* header = (allocation_header_t*)((u8*)ptr - g_header_size);
	u64 old_size = header->size;
	u64 bucket_index = get_bucket_index(old_size);
	if (bucket_index == g_bucket_count)
	{
		u64 old_capacity = align_up<u64>(old_size, (u64)default_alignment);
		if (new_size <= old_capacity)
		{
			lock();
			g_total_used_bytes -= old_size;
			g_total_used_bytes += new_size;
			header->size = new_size;
			unlock();
			return ptr;
		}
	}

	if (bucket_index < g_bucket_count)
	{
		u64 capacity = g_bucket_sizes[bucket_index];
		if (new_size <= capacity)
		{
			lock();
			g_total_used_bytes -= old_size;
			g_total_used_bytes += new_size;
			header->size = new_size;
			unlock();
			return ptr;
		}
	}

	void* new_ptr = __perc_alloc(new_size);
	if (!new_ptr)
	{
		return nullptr;
	}
	memcpy(new_ptr, ptr, old_size < new_size ? old_size : new_size);
	__perc_free(ptr);
	return new_ptr;
}

void* __perc_calloc(u64 num, u64 size)
{
	if (num == 0 || size == 0)
	{
		return nullptr;
	}
	u64 total = num * size;
	if (size != 0 && total / size != num)
	{
		return nullptr;
	}
	void* ptr = __perc_alloc(total);
	if (ptr)
	{
		memset(ptr, 0, total);
	}
	return ptr;
}

u64 __perc_get_allocation_size(void* ptr)
{
	if (!ptr)
	{
		return 0;
	}
	allocation_header_t* header = (allocation_header_t*)((u8*)ptr - g_header_size);
	return header->size;
}

void __perc_debug_stats(u64& total_os_usage, u64& out_total_alloc_bytes, u64& out_total_used_bytes, u64& out_total_free_bytes, u64& out_num_allocations)
{
	lock();
	total_os_usage = g_total_os_usage;
	out_total_alloc_bytes = g_total_alloc_bytes;
	out_total_used_bytes = g_total_used_bytes;
	out_total_free_bytes = g_total_free_bytes;
	out_num_allocations = g_num_allocations;
	unlock();
}