#ifndef GRUNTZ_GRUNTZ_STATUSBARSERIALMACROS_H
#define GRUNTZ_GRUNTZ_STATUSBARSERIALMACROS_H

#define ARCHIVE_ITEM(item)                                                                         \
    if ((item) && (item)->Archive(ar, mode, typeId, payload) == false) {                           \
        return false;                                                                              \
    }

#endif // GRUNTZ_GRUNTZ_STATUSBARSERIALMACROS_H
