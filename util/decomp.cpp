#include "decomp.h"

#include "compat.h"

// Only the COMPAT_MODE stubs use this. Under VC6 nothing does, and it would add 4 bytes to
// the .bss that neither original has (GolDP: before LIBCMT's ___fastflag, 0x10065ef4).
#ifdef COMPAT_MODE
undefined4 g_foldingDummyVariable;
#endif
