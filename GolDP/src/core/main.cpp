#include "core/gol.h"
#include "core/goldpexport.h"
#include "device/adapter.h"
#include "golerror.h"
#include "types.h"

#include <windows.h>

// GLOBAL: GOLDP 0x10063148
GolDPExport* g_golDPExport;

// FUNCTION: GOLDP 0x10006ff0
GolExport* GolEntry(GolImport* p_import)
{
	SetGolImport(p_import);
	g_fatalErrorMessage = p_import->m_fatalErrorMessage;
	g_golDPExport = new GolDPExport;
	return g_golDPExport;
}

// FUNCTION: GOLDP 0x100070b0
void GolExit()
{
	if (g_golDPExport) {
		delete g_golDPExport;
	}

	g_golDPExport = NULL;
}

// DllMain is not defined here: the original links LIBCMT's default DllMain (see crtsymbols.h).
