#ifndef GRUNTZ_CGRUNTZSTATUSBAR_BUILDERS_H
#define GRUNTZ_CGRUNTZSTATUSBAR_BUILDERS_H

#define NEW_STATUS_BAR_ITEM(item, type, host, cmd, tab, rect, key, frame, flags)                   \
    item = new type;                                                                               \
    if (item->Init(this, host, cmd, tab, rect, key, frame, flags) == false) {                      \
        delete item;                                                                               \
        return false;                                                                              \
    }

#endif // GRUNTZ_CGRUNTZSTATUSBAR_BUILDERS_H
