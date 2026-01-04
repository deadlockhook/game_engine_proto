#pragma once

#define PLATFORM_WINDOWS_X64
//#define PLATFORM_LINUX_X64

#define STATIC_LIBS

#ifdef PLATFORM_WINDOWS_X64
#include <windows.h>
#include <intrin.h>
#include <iostream>
#define DEFAULT_PAGE_SIZE 0x1000
#endif


