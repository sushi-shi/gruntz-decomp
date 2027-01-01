#ifndef GRUNTZ_CGRUNTZSTATUSBAR_BUILDERS_H
#define GRUNTZ_CGRUNTZSTATUSBAR_BUILDERS_H

#include <rva.h>

#include <Gruntz/GruntzStatusBar.h>
#include <Gruntz/SBI_Image.h>
#include <Gruntz/SBI_ImageSet.h>
#include <Gruntz/SBI_ImageSetAni.h>
#include <Gruntz/SbiConfig.h>
#include <Gruntz/StatusBarTabWidgets.h>
#include <Ints.h>
#include <MakeRect.h>

#define NEW_STATUS_BAR_ITEM(item, type, host, cmd, tab, rect, key, frame, flags)                   \
    item = new type;                                                                               \
    if (item->Init(this, host, cmd, tab, rect, key, frame, flags) == false) {                      \
        delete item;                                                                               \
        return 0;                                                                                  \
    }

#endif // GRUNTZ_CGRUNTZSTATUSBAR_BUILDERS_H
