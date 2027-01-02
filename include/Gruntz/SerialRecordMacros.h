#ifndef GRUNTZ_GRUNTZ_SERIALRECORDMACROS_H
#define GRUNTZ_GRUNTZ_SERIALRECORDMACROS_H

#define SERIAL_READ_OBJECT(field)                                                                           \
    do {                                                                                           \
        i32 id;                                                                                    \
        ++g_syncCount;                                                                             \
        ar->Read(&id, sizeof(id));                                                                 \
        CSprite* r = dir->GetDynamicMgr()->GetSpriteById(id);                                      \
        (field) = r;                                                                               \
        if (r == NULL && id != 0) {                                                                \
            return 0;                                                                              \
        }                                                                                          \
    } while (0)

#define SERIAL_READ_STRING(field)                                                                  \
    do {                                                                                           \
        ++g_syncCount;                                                                             \
        ar->Read(buf, SERIAL_NAME_LEN);                                                            \
        (field) = buf;                                                                             \
    } while (0)

#endif // GRUNTZ_GRUNTZ_SERIALRECORDMACROS_H
