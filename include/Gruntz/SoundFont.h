#ifndef GRUNTZ_GRUNTZ_SOUNDFONT_H
#define GRUNTZ_GRUNTZ_SOUNDFONT_H

#include <Ints.h>

i32 SF_Init();
void SF_Term();
i32 SF_Exist();
i32 SF_Load(char drive);

#endif // GRUNTZ_GRUNTZ_SOUNDFONT_H
