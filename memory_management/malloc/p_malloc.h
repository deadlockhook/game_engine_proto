#pragma once
#include <types.h>

struct heap_page_t
{
	void* os_page;
	heap_page_t* next;
	heap_page_t* prev;
};

struct bucket_t
{
	u64 block_size;
	heap_page_t* page_list;
	u64 page_count;
};

struct alignas(default_alignment) allocation_header_t
{
	u64 magic;
	b8 free;
	u64 size;
	allocation_header_t* next;
	allocation_header_t* previous;
	heap_page_t* owner_page;
	bucket_t* owner_bucket;
};



void __perc_malloc_init();
void __perc_malloc_shutdown();

void* __perc_alloc(u64 size);
bool __perc_free(void* ptr);
void* __perc_realloc(void* ptr, u64 new_size);
void* __perc_calloc(u64 num, u64 size);

u64 __perc_get_allocation_size(void* ptr);
void __perc_debug_stats(u64& total_os_usage, u64& out_total_alloc_bytes, u64& out_total_used_bytes, u64& out_total_free_bytes, u64& out_num_allocations);

u64 __max_physical_memory();
u64 __physical_memory_in_use();

