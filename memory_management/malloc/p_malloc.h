#pragma once
#include <types.h>

struct alignas(default_alignment) allocation_header_t
{
	b8 free;
	u64 size;
	allocation_header_t* next;
	allocation_header_t* previous;
};

//bucket sizes 32,64, 128, 256, 512, 1024, 2048, the rest goes to large allocations
//algorithm to use : simple node tree traversal

void __perc_malloc_init();
void __perc_malloc_shutdown();

void* __perc_alloc(u64 size);
bool __perc_free(void* ptr);
void* __perc_realloc(void* ptr, u64 new_size);
void* __perc_calloc(u64 num, u64 size);

u64 __perc_get_allocation_size(void* ptr);
void __perc_debug_stats(u64& total_os_usage, u64& out_total_alloc_bytes, u64& out_total_used_bytes, u64& out_total_free_bytes, u64& out_num_allocations);

