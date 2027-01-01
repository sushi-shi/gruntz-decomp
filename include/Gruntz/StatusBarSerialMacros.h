#ifndef GRUNTZ_GRUNTZ_STATUSBARSERIALMACROS_H
#define GRUNTZ_GRUNTZ_STATUSBARSERIALMACROS_H

#define SER(field)                                                                                 \
    if (field) {                                                                                   \
        if ((field)->Archive(ar, mode, typeId, payload) == false)                                  \
            return false;                                                                          \
    }

#endif // GRUNTZ_GRUNTZ_STATUSBARSERIALMACROS_H
