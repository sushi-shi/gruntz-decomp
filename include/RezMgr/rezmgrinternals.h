#ifndef RezMgrInternals_H
#define RezMgrInternals_H

#include <Enums.h>
#include <RezMgr/rezmgr.h>

// file format data structures

#pragma pack(1)
struct FileMainHeaderStruct {
    char CR1;
    char LF1;
    char FileType[RezMgrUserTitleSize];
    char CR2;
    char LF2;
    char UserTitle[RezMgrUserTitleSize];
    char CR3;
    char LF3;
    char EOF1;
    // the file format version number only 1 is possible here right now
    DWORD FileFormatVersion;
    // Position of the root directory structure in the file
    DWORD RootDirPos;
    // Size of root directory
    DWORD RootDirSize;
    // Time Root dir was last updated
    DWORD RootDirTime;
    // Position of first directory in the file
    DWORD NextWritePos;
    // Time resource file was last updated
    DWORD Time;
    // Size of the largest key array in the resource file
    DWORD LargestKeyAry;
    // Size of the largest directory name in the resource file (including 0 terminator)
    DWORD LargestDirNameSize;
    // Size of the largest resource name in the resource file (including 0 terminator)
    DWORD LargestRezNameSize;
    // Size of the largest comment in the resource file (including 0 terminator)
    DWORD LargestCommentSize;
    // If 0 then data is not sorted if 1 then it is sorted
    BYTE IsSorted;
};

GZ_ENUM_CONST_BEGIN(FileDirEntryType)
    RESOURCE_ENTRY = 0,
    DIRECTORY_ENTRY = 1
GZ_ENUM_CONST_END(FileDirEntryType)

struct FileDirEntryDirHeader {
    // File positon of dir entry
    DWORD Pos;
    // Size of directory data
    DWORD Size;
    // Last time anything in directory was modified
    DWORD Time;
    //  char Name[];                // Name of this directory
};

struct FileDirEntryRezHeader {
    // File positon of dir entry
    DWORD Pos;
    // Size of directory data
    DWORD Size;
    // Last time this resource was modified
    DWORD Time;
    // Resource ID number
    DWORD ID;
    // Type of resource this is
    DWORD Type;
    // The number of keys to read in for this resource
    DWORD NumKeys;
    //  char Name[];                // The name of this resource
    //  char Comment[];             // The comment data for this resource
    //  DWORD Keys[];               // The key values for this resource
};

struct FileDirEntryHeader {
    DWORD Type;
    union {
        FileDirEntryRezHeader Rez;
        FileDirEntryDirHeader Dir;
    };
};
#pragma pack()

#endif
