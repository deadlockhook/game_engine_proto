#include "os.h"
#include <platform.h>

void* __alloc_os_page(u64 size, u64& size_out, int perms)
{
#ifdef PLATFORM_WINDOWS_X64
	SYSTEM_INFO sys_info;
	GetSystemInfo(&sys_info);
	u64 page_size = (u64)sys_info.dwPageSize;
	u64 aligned_size = align_up(size, page_size);
	DWORD protect = 0;
	if (perms == (PAGE_PERM_READ | PAGE_PERM_WRITE | PAGE_PERM_EXECUTE))
	{
		protect = PAGE_EXECUTE_READWRITE;
	}
	else if (perms == (PAGE_PERM_READ | PAGE_PERM_WRITE))
	{
		protect = PAGE_READWRITE;
	}
	else if (perms == PAGE_PERM_READ)
	{
		protect = PAGE_READONLY;
	}
	else if (perms == PAGE_PERM_NONE)
	{
		protect = PAGE_NOACCESS;
	}
	else
	{
		size_out = 0;
		return nullptr;
	}
	void* ptr = VirtualAlloc(nullptr, aligned_size, MEM_COMMIT | MEM_RESERVE, protect);
	if (ptr)
	{
		size_out = aligned_size;
	}
	else
	{
		size_out = 0;
	}
	return ptr;
#else
	return nullptr;
#endif

}

void __free_os_page(void* ptr, u64 size)
{
#ifdef PLATFORM_WINDOWS_X64
	(void)size;
	VirtualFree(ptr, 0, MEM_RELEASE);
#endif
}

void __update_os_page_perms(void* ptr, int perms)
{
#ifdef PLATFORM_WINDOWS_X64
	DWORD protect = 0;
	if (perms == (PAGE_PERM_READ | PAGE_PERM_WRITE | PAGE_PERM_EXECUTE))
	{
		protect = PAGE_EXECUTE_READWRITE;
	}
	else if (perms == (PAGE_PERM_READ | PAGE_PERM_WRITE))
	{
		protect = PAGE_READWRITE;
	}
	else if (perms == PAGE_PERM_READ)
	{
		protect = PAGE_READONLY;
	}
	else if (perms == PAGE_PERM_NONE)
	{
		protect = PAGE_NOACCESS;
	}
	else
	{
		return;
	}
	DWORD old_protect;
	VirtualProtect(ptr, 0, protect, &old_protect);
#endif
}