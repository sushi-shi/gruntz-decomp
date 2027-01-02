#ifndef IMAGE_FILEIMAGEPARSE_H
#define IMAGE_FILEIMAGEPARSE_H

#include <RezMgr/rezmgr.h>

#define BEGIN_FILE_IMAGE_PARSE(source, format, bytes)                                              \
    FileImageFormat format;                                                                        \
    switch (static_cast<u32>(source->GetType())) {                                                 \
        case REZ_TAG_BMP:                                                                          \
            format = FMT_BMP;                                                                      \
            break;                                                                                 \
        case REZ_TAG_PCX:                                                                          \
            format = FMT_PCX;                                                                      \
            break;                                                                                 \
        case REZ_TAG_RID:                                                                          \
            format = FMT_RID;                                                                      \
            break;                                                                                 \
        case REZ_TAG_PID:                                                                          \
            format = FMT_PID;                                                                      \
            break;                                                                                 \
        default:                                                                                   \
            return 0;                                                                              \
    }                                                                                              \
    u8* bytes = source->Load();                                                                    \
    if (bytes == NULL) {                                                                           \
        return 0;                                                                                  \
    }

#endif // IMAGE_FILEIMAGEPARSE_H
