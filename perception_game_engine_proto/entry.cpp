#include <types.h>
#include <platform.h>
#include "interface_libs.h"

int main()
{
	__init_debug_interface();
	__perc_malloc_init();

	//malloc vs perc_alloc test


	system("pause");
	return 0;
}