#pragma once
#include <types.h>

enum page_perms : int
{
	PAGE_PERM_NONE = 0,
	PAGE_PERM_READ = 1 << 0,
	PAGE_PERM_WRITE = 1 << 1,
	PAGE_PERM_EXECUTE = 1
};

void* __alloc_os_page(u64 size, u64& size_out, int perms = PAGE_PERM_READ | PAGE_PERM_WRITE | PAGE_PERM_EXECUTE);
void __free_os_page(void* ptr, u64 size);
void __update_os_page_perms(void* ptr, int perms);