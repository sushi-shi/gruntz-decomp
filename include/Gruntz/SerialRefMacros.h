#ifndef GRUNTZ_GRUNTZ_SERIALREFMACROS_H
#define GRUNTZ_GRUNTZ_SERIALREFMACROS_H

#include <DDrawMgr/WorkerLookup.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialCounter.h>

#include <string.h>

#define SERIAL_READ_FRAME_REF(ar, world, field)                                                    \
    do {                                                                                           \
        g_serialCounter++;                                                                         \
        i32 index;                                                                                 \
        char name[SERIAL_NAME_LEN];                                                                \
        (ar)->Read(name, SERIAL_NAME_LEN);                                                         \
        (ar)->Read(&index, sizeof(index));                                                         \
        if (strlen(name) != 0) {                                                                   \
            (field) = (world)->FindFrame(name, index);                                             \
        } else {                                                                                   \
            (field) = NULL;                                                                        \
        }                                                                                          \
    } while (0)

#define SERIAL_WRITE_FRAME_REF(ar, world, field)                                                   \
    do {                                                                                           \
        g_serialCounter++;                                                                         \
        i32 index = 0;                                                                             \
        char name[SERIAL_NAME_LEN];                                                                \
        memset(name, 0, sizeof(name));                                                             \
        if ((field) != NULL) {                                                                     \
            (world)->GetImageRegistry()->FindFrameIdentity(field, name, &index);                   \
        }                                                                                          \
        (ar)->Write(name, SERIAL_NAME_LEN);                                                        \
        (ar)->Write(&index, sizeof(index));                                                        \
    } while (0)

#define SERIAL_READ_IMAGE_SET_REF(ar, world, field)                                                \
    do {                                                                                           \
        g_serialCounter++;                                                                         \
        char name[SERIAL_NAME_LEN];                                                                \
        (ar)->Read(name, SERIAL_NAME_LEN);                                                         \
        if (strlen(name) != 0) {                                                                   \
            (field) = (world)->FindImageSet(name);                                                 \
        } else {                                                                                   \
            (field) = NULL;                                                                        \
        }                                                                                          \
    } while (0)

#define SERIAL_WRITE_IMAGE_SET_REF(ar, field)                                                      \
    do {                                                                                           \
        g_serialCounter++;                                                                         \
        char name[SERIAL_NAME_LEN];                                                                \
        memset(name, 0, sizeof(name));                                                             \
        if ((field) != NULL) {                                                                     \
            strcpy(name, (field)->GetName());                                                      \
        }                                                                                          \
        (ar)->Write(name, SERIAL_NAME_LEN);                                                        \
    } while (0)

#endif // GRUNTZ_GRUNTZ_SERIALREFMACROS_H
