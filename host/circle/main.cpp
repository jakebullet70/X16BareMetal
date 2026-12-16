// The Pi kernel's entry. Circle's startup code calls main.

#include <circle/startup.h>
#include "kernel.h"

int
main(void)
{
	// main never returns: some of CKernel's members have no destructor.
	CKernel kernel;
	if (kernel.Initialize())
		kernel.Run();
	halt();
}
