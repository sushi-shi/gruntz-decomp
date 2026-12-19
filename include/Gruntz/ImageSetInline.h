#ifndef GRUNTZ_IMAGESETINLINE_H
#define GRUNTZ_IMAGESETINLINE_H

#include <Gruntz/ImageSets.h>

#include <string.h>

// A WWD record can end with a byte array. Read each packed field without assuming alignment.
inline void ReadTileField(const void*& cursor, i32& field) {
    memcpy(&field, cursor, sizeof(field));
    cursor = static_cast<const u8*>(cursor) + sizeof(field);
}

#define READ_TILE_IMAGE_DIMENSIONS(record, fields)                                                 \
    const void* fields = &(record)->m_width;                                                       \
    ReadTileField(fields, m_width);                                                                \
    ReadTileField(fields, m_height);

#endif // GRUNTZ_IMAGESETINLINE_H
