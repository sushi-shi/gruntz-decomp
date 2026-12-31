#ifndef SRC_IO_FILESTREAM_H
#define SRC_IO_FILESTREAM_H

#include <rva.h>

class CFileLog {
public:
    void OpenLogFile(char* path);
    void CloseLogFile();

    void OpenGruntzLog();
    b32 IsLoggingEnabled();
};

extern CFile g_gruntzLogFile;

#endif // SRC_IO_FILESTREAM_H
