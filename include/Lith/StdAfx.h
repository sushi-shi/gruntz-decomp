#ifndef GRUNTZ_LITH_STDAFX_H
#define GRUNTZ_LITH_STDAFX_H

// The lith library's prelude. lith had no stdafx.h and no MFC: each of its
// sources includes "windows.h" and then its own header, which reads
// lithtypes.h. Its sources are Monolith's text and use none of the project's
// integer names; rva.h leaves them out here, so that the names in front of
// lith's functions are the ones the original had.

#define GRUNTZ_NO_PROJECT_INTS

#include <windows.h>

#include <Lith/lithtypes.h>

#endif // GRUNTZ_LITH_STDAFX_H
