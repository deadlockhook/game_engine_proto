#include "p_malloc.h"
#include <platform.h>
#include <atomic>
#include <cstring>

void __perc_malloc_init() 
{

}

void __perc_malloc_shutdown()
{

}

void* __perc_alloc(u64 size)
{

}

bool __perc_free(void* ptr)
{

}

void* __perc_realloc(void* ptr, u64 new_size)
{

}

void* __perc_calloc(u64 num, u64 size)
{

}

u64 __perc_get_allocation_size(void* ptr)
{

}

void __perc_debug_stats(u64& total_os_usage, u64& out_total_alloc_bytes, u64& out_total_used_bytes, u64& out_total_free_bytes, u64& out_num_allocations)
{

}

u64 __max_physical_memory()
{
	MEMORYSTATUSEX status;
	status.dwLength = sizeof(status);
	if (GlobalMemoryStatusEx(&status))
	{
		return (u64)status.ullTotalPhys;
	}
	return 0;
}

u64 __physical_memory_in_use()
{
	MEMORYSTATUSEX status;
	status.dwLength = sizeof(status);
	if (GlobalMemoryStatusEx(&status))
	{
		return (u64)(status.ullTotalPhys - status.ullAvailPhys);
	}
	return 0;
}