#ifndef RezMgr_H
#define RezMgr_H

// defines

#define RezMgrUserTitleSize 60

// Includes...

#include <RezMgr/rezfile.h>
#include <RezMgr/reztypes.h>

#include <stdio.h>

// forward class declerations
class CRezItm;
class CRezTyp;
class CRezDir;
class CRezMgr;
#include <RezMgr/rezhash.h>

// CRezItm

class CRezItm {
public:
    // functions for the general user
    // Returns the Name of this resource
    REZNAME GetName() {
        return m_sName;
    };
    // Returns the Type of this resource
    REZTYPE GetType();
    // Returns the Size of the data in this resource
    REZSIZE GetSize() {
        return m_nSize;
    };
    // Returns the directory path that this resource is contained in
    REZPATH GetPath(char* Buf, unsigned int BufSize);
    // Returns the name of the directory this resource is located in
    REZDIRNAME GetDir();
    // Returns the parent directory that contains this item
    CRezDir* GetParentDir() {
        return m_pParentDir;
    };
    // Last time resource was modified
    REZTIME GetTime() {
        return m_nTime;
    };

    // Copies the data from this resource to the specified location
    BOOL Get(BYTE* pBytes);
    // void version of get
    BOOL Get(void* pBytes) {
        BOOL result = Get((BYTE*)pBytes);
        return result;
    };
    // Copies a portion of the data from this resource to the specified location
    BOOL Get(BYTE* pBytes, DWORD startOffset, DWORD length);
    // void version of get
    BOOL Get(void* pBytes, DWORD startOffset, DWORD length) {
        BOOL result = Get((BYTE*)pBytes, startOffset, length);
        return result;
    };

    // Returns a pointer to the data for this item (loads from disk if not already in memory)
    BYTE* Load();
    // Frees the memory for this item
    BOOL UnLoad();
    // Returns TRUE if this item is currently in memory
    BOOL IsLoaded();

    // Get the current position inside this resource
    DWORD GetSeekPos() {
        return m_nCurPos;
    };
    // Set the current position inside this resource
    BOOL Seek(DWORD offset);
    // Read data in from this resource at the current position (SeekPos sets a new position) and advances the position
    DWORD Read(BYTE* pBytes, DWORD length, DWORD seekPos = 0xffffffff);
    // void version of read
    DWORD Read(void* pBytes, DWORD length, DWORD seekPos = 0xffffffff) {
        DWORD result = Read((BYTE*)pBytes, length, seekPos);
        return result;
    };
    // Returns TRUE if the current position is at or beyond the end off the resource data
    BOOL EndOfRes();
    // Returns the BYTE in the resource at the current position and advances the position
    char GetChar();

    // Set the current modification time for this resource
    void SetTime(REZTIME Time) {
        m_nTime = Time;
    };

    // functions that can be used to gain direct read access to the rez file (DANGER!!!!!)
    DWORD DirectRead_GetFileOffset() {
        return m_nFilePos;
    };

    // NOT IMPLEMENTED!!!!
    //  BOOL        DirectRead_IsPossible();
    //  FILE*       DirectRead_GetFileHandle();
    //  FILE*       DirectRead_ReleaseFileHandle();

private:
    // constructors and destructors
    CRezItm();

    // init and term
    void InitRezItm(
        CRezDir* pParentDir,
        REZNAME sName,
        REZID nID,
        CRezTyp* pType,
        REZDESC sDesc,
        REZSIZE nSize,
        DWORD nFilePos,
        REZTIME nTime,
        DWORD nNumKeys,
        REZKEYVAL* pKeyAry,
        CBaseRezFile* pRezFile
    );
    void TermRezItm();

    // friends
    friend class CRezTyp;
    friend class CRezDir;
    friend class CRezMgr;

    // internal functions
    // Mark the current modification time as now for this resource
    void MarkCurTime();

    // internal data members
    // Name of the resource
    REZNAME m_sName;
    // Resource type
    CRezTyp* m_pType;
    // The last time the data in the resource was updated (does not include keys or description)
    REZTIME m_nTime;
    // The size in bytes of the data in this resource
    REZSIZE m_nSize;
    // Pointer to the directory structure in memory that this resource is in (the parent)
    CRezDir* m_pParentDir;
    // File position in the resource file for this resources data (note, this is relative to m_nDataPos in the directory)
    DWORD m_nFilePos;
    // Current seek position within this resource
    DWORD m_nCurPos;
    // Hash element for by name hash table
    CRezItmHashByName m_heName;
    // Pointer to class that controls the base low level resource file that is associated with this resource
    CBaseRezFile* m_pRezFile;
    // Pointer to the data for this resoucre (if NULL then not in memory)
    BYTE* m_pData;
};

// CRezType

class CRezTyp {
public:
    REZTYPE GetType() {
        return m_nType;
    };

private:
    CRezTyp(
        REZTYPE nType,
        CRezDir* pParentDir,
        unsigned int nByIDNumHashBins,
        unsigned int nByNameNumHashBins
    );
    // non ID has table version
    CRezTyp(REZTYPE nType, CRezDir* pParentDir, unsigned int nByNameNumHashBins);
    ~CRezTyp();

    // friends
    friend class CRezItm;
    friend class CRezDir;
    friend class CRezMgr;

    // internal data members
    // The type
    REZTYPE m_nType;
    // The hash element for the typ hash table
    CRezTypeHash m_heType;
    // Hash table item info for by ID hash table
    CRezItmHashTableByID m_haID;
    // Hash table item info for by Name hash table
    CRezItmHashTableByName m_haName;
    // Pointer to the directory structure in memory that this type is in (the parent)
    CRezDir* m_pParentDir;
};

// CRezDir

class CRezDir {
public:
    // functions for the general user
    // Returns the name of this directory
    REZDIRNAME GetDirName() {
        return m_sDirName;
    };
    // Returns the parent directory that contains this directory (NULL if this is ROOT dir)
    CRezDir* GetParentDir() {
        return m_pParentDir;
    };
    // Returns the parent rez mgr that contains this directory
    CRezMgr* GetParentMgr() {
        return m_pRezMgr;
    };

    // get a resource item in this directory by name
    CRezItm* GetRez(REZCNAME sRes, REZTYPE Type);
    // gets a resource from an old style dos file name which includes the type in the extension
    CRezItm* GetRezFromDosName(char* sDosname);
    // gets a resource item from a full path and type
    CRezItm* GetRezFromPath(const char* sPath, REZTYPE type);
    // gets a resource item from a full path and extension
    CRezItm* GetRezFromDosPath(const char* sPath);

    // Load all resource in this directory
    BOOL Load(BOOL LoadAllSubDirs = FALSE);
    // Unload all resources in this directory
    BOOL UnLoad(BOOL UnLoadAllSubDirs = FALSE);
    // Returns TRUE if this whole directory of resources is currently loaded into memory
    BOOL IsLoaded() {
        return (m_pMemBlock != NULL);
    };

    // Returns a directory relative to this one unless starts with a \ or /
    CRezDir* GetDir(REZCDIRNAME sDir);
    // Returns a directory based on a full path
    CRezDir* GetDirFromPath(const char* pPath);
    // Returns the first subdirectory inside this one
    CRezDir* GetFirstSubDir();
    // Returns the next subdirectory inside this one
    CRezDir* GetNextSubDir(CRezDir* pRezDir);

    // Return a pointer to a CRezType object
    CRezTyp* GetRezTyp(REZTYPE Type);
    // Returns the first type of resource stored in this directory
    CRezTyp* GetFirstType();
    // Returns the next type of resource stored in this directory
    CRezTyp* GetNextType(CRezTyp* pRezType);

    // Returns the first resoruce of the specified type stored in this directory
    CRezItm* GetFirstItem(CRezTyp* pRezType);
    // Returns the next resource of the specified type stored in this directory
    CRezItm* GetNextItem(CRezItm* pRezItm);

    // Creates the specified directory inside the current directory (should not contain \ or /)
    CRezDir* CreateDir(REZDIRNAME sDir);
    // Creates the specified resource in the resource file
    CRezItm* CreateRez(REZID ID, REZNAME Name, REZTYPE Type);
    // Last time resource was modified in this dir
    REZTIME GetTime() {
        return m_nLastTimeModified;
    };

private:
    CRezDir(
        CRezMgr* pRezMgr,
        CRezDir* pParentDir,
        REZDIRNAME szDirName,
        DWORD nFilePos,
        DWORD nSize,
        REZTIME nTime,
        unsigned int nDirNumHashBins,
        unsigned int nTypNumHashBins
    );
    ~CRezDir();

    // friends
    friend class CRezItm;
    friend class CRezTyp;
    friend class CRezMgr;

    // internal functions
    // Recursivly read all directories in this dir into memory
    BOOL ReadAllDirs(CBaseRezFile* pRezFile, DWORD Pos, DWORD Size, BOOL bOverwriteItems);
    // Reads in directory block for this directory
    BOOL ReadDirBlock(CBaseRezFile* pRezFile, DWORD Pos, DWORD Size, BOOL bOverwriteItems);
    // Gets the type if it exists, creates it if it does not
    CRezTyp* GetOrMakeTyp(REZTYPE nType);
    // Determines if the given character is non-white space and non-seperator
    BOOL IsGoodChar(char c);
    CRezItm* CreateRezInternal(REZID nID, REZNAME sName, CRezTyp* pTyp, CBaseRezFile* pRezFile);
    BOOL RemoveRezInternal(CRezTyp* pTyp, CRezItm* pItm);

    // internal data members
    // The name of this directory
    REZDIRNAME m_sDirName;
    // Position in directory data block in file
    DWORD m_nDirPos;
    // Size of the directory data block
    DWORD m_nDirSize;
    // Position of resource items data for this directory
    DWORD m_nItemsPos;
    // Size of resource items data for this directory
    DWORD m_nItemsSize;
    // The last time that the data in a resource file in this directory was modified (does not include data in sub directories)
    REZTIME m_nLastTimeModified;
    // The parent CRezMgr class that this dir belongs to
    CRezMgr* m_pRezMgr;
    // The parent directory that this directory is in (if NULL is is root dir)
    CRezDir* m_pParentDir;
    // The hash element for the dir hash table
    CRezDirHash m_heDir;
    // Hash table of all of the directories contained in this directory
    CRezDirHashTable m_haDir;
    // Hash table of all of the types of resources in this directory
    CRezTypeHashTable m_haTypes;
    // Pointer to memory block (used if all resources allocated at once)
    BYTE* m_pMemBlock;
};

// CRezMgr

class CRezMgr {
public:
    // Creates an empty unopened rez mgr class
    CRezMgr();
    // Creates and opens a rez mgr class
    CRezMgr(const char* FileName, BOOL ReadOnly = TRUE, BOOL CreateNew = FALSE);
    // Disposes of a rez mgr class (closes it if necessary!)
    ~CRezMgr();

    // functions for the general user
    // Open the current resource file
    BOOL Open(const char* FileName, BOOL ReadOnly = TRUE, BOOL CreateNew = FALSE);
    // Open an additional resource file (the file is ReadOnly and not New by definition)
    BOOL OpenAdditional(const char* FileName, BOOL bOverwriteItems = FALSE);
    // Closes the current resource file (if bCompact is TRUE also compacts the resource file)
    BOOL Close(BOOL bCompact = FALSE);
    // Returns the root directory in the resource file
    CRezDir* GetRootDir();
    // Returns TRUE if resource file is open, FALSE if not
    BOOL IsOpen() {
        return m_bFileOpened;
    };
    // Checks if the files is actually open and try's to open it again if it is not
    BOOL VerifyFileOpen();
    // Last time anything in resource file was modified
    REZTIME GetTime() {
        return m_nLastTimeModified;
    };
    BOOL Reset();
    BOOL IsSorted() {
        return m_bIsSorted;
    };

    // functions for accessing RezMgr with full paths
    // gets a resource item from a full path and type
    CRezItm* GetRezFromPath(const char* sPath, REZTYPE type);
    // gets a resource item from a full path and extension
    CRezItm* GetRezFromDosPath(const char* sPath);
    // Returns a directory based on a full path
    CRezDir* GetDirFromPath(const char* pPath);

    // function to modify how path access for RezMgr works
    // set the separator characters used when working with full paths (default : "/\_")
    void SetDirSeparators(const char* sDirSeparators);

    // functions the user can override if necessary
    // used for all memory allocation in resource manager (currently not used or implemented!)
    virtual void* Alloc(DWORD NumBytes);
    // used for all memory allocation in resoruce manager (currently not used or implemented!)
    virtual void Free(void* Ptr);
    // called whenever a disk error occurs (if user returns TRUE RezMgr trys again)
    virtual BOOL DiskError();

    // utility functions
    // Convert an ascii string to a rez type
    REZTYPE StrToType(char* pStr);
    // Convert a rez type to an ascii string
    void TypeToStr(REZTYPE nType, char* sType);

    // control for how ID numbers work
    // defaults to TRUE (if set to FALSE duplicate ID's will be handled according to the bOverwriteItems flag)
    void SetRenumberIDCollisions(BOOL bFlag);
    // defaults to 2000000000 and is incremented for every collision or resource in a raw directory that is loaded
    void SetNextIDNumber(DWORD nID);

    // lower case support (should call set right after constructor but before open)
    BOOL GetLowerCaseUsed() {
        return m_bLowerCaseUsed;
    };
    void SetLowerCaseUsed(BOOL bLowerCaseUsed) {
        m_bLowerCaseUsed = bLowerCaseUsed;
    };

    // support for accessing resources by ID (should call set right after constructor but before open)
    BOOL GetItemByIDUsed() {
        return m_bItemByIDUsed;
    };
    void SetItemByIDUsed(BOOL bItemByIDUsed) {
        m_bItemByIDUsed = bItemByIDUsed;
    };

    // set the number of bin values for creating hash tables (should call right after constructor but before open)
    void SetHashTableBins(
        unsigned int nByNameNumHashBins,
        unsigned int nByIDNumHashBins,
        unsigned int nDirNumHashBins,
        unsigned int nTypNumHashBins
    );

    // functions that the user should not typically use
    // For use in zmgr program to force the sorted flag
    void ForceIsSortedFlag(BOOL bFlag) {
        m_bIsSorted = bFlag;
    };
    void SetMaxOpenFilesInEmulatedDir(int nNumFiles) {
        m_nMaxOpenFilesInEmulatedDir = nNumFiles;
    };

private:
    friend class CRezDir;
    friend class CRezTyp;
    friend class CRezItm;

    // internal functions to access the resource file
    // THESE HAVE BEEN REPLACED WITH THE NEW CREZFILE CLASSES IN REZFILE.H
    //  DWORD       FileRead(DWORD Pos, DWORD Size, void* DataPtr);
    //  DWORD       FileWrite(DWORD Pos, DWORD Size, void* DataPtr);
    //  BOOL        FileOpen(const char* FileName, BOOL ReadOnly, BOOL CreateNew);
    //  BOOL        FileClose();
    //  BOOL        FileFlush();

    // class CRezItmChunk
    class CRezItmChunk : public CBaseListItem {
    public:
        CRezItmChunk* Next() {
            return (CRezItmChunk*)CBaseListItem::Next();
        };
        CRezItm* m_pRezItmAry;
    };

    // class CRezItmChunkList
    class CRezItmChunkList : public CBaseList {
    public:
        CRezItmChunk* GetFirst() {
            return (CRezItmChunk*)CBaseList::GetFirst();
        };
    };

    // alloc and dealloc rez items
    CRezItm* AllocateRezItm();
    void DeAllocateRezItm(CRezItm* pItem);

    // other internal functions
    // For use by any internal function that wants to get the current time
    REZTIME GetCurTime();
    BOOL IsDirectory(const char* sFileName);
    BOOL ReadEmulationDirectory(
        CRezFileDirectoryEmulation* pRezFileEmulation,
        CRezDir* pDir,
        char* sParamPath,
        BOOL bOverwriteItems
    );

    // internal data members
    // Separator characters between directories (if NULL(default) use built in method)
    char* m_sDirSeparators;
    // If TRUE the the data is sorted and compacted by directory if FALSE then it is not
    BOOL m_bIsSorted;
    // If TRUE the resource file is opened
    BOOL m_bFileOpened;
    // m_pRezFile HAS BEEN REPLACED WITH A LIST OF FILES
    // List of low level resource files
    CBaseRezFileList m_lstRezFiles;
    // The number of rez files that are open
    DWORD m_nNumRezFiles;
    // Pointer the main RezFile (one opened with open!)
    CBaseRezFile* m_pPrimaryRezFile;
    // If TRUE then ID's of resources that collide will simply be re-numbered
    BOOL m_bRenumberIDCollisions;
    // Next ID number to use for allocating collisions and assigning to directories
    DWORD m_nNextIDNumToUse;
    // Maximum number of files that can be open at one time in a emulated dir
    int m_nMaxOpenFilesInEmulatedDir;
    //  FILE*       m_pRezFile;             // The system file pointer for the resource file
    // MOST OF THE REST OF THE VARIABLES BELOW ONLY APPLY TO THE FIRST RESOURCE FILE IN THE m_lstRezFiles LIST
    // The seek position in the file where the root directory is located
    DWORD m_nRootDirPos;
    // The size of the root directory
    DWORD m_nRootDirSize;
    // The last time the root dir was modified
    REZTIME m_nRootDirTime;
    // The next position in the file to write data out to
    DWORD m_nNextWritePos;
    // If TRUE then the resource file is only opend for reading
    BOOL m_bReadOnly;
    // Pointer to the root directory structure in the resource
    CRezDir* m_pRootDir;
    // The last time that any data in any resource in this resource file was modified (does not include key values and descriptions)
    REZTIME m_nLastTimeModified;
    // If TRUE we must write out the directories on close
    BOOL m_bMustReWriteDirs;
    // the file format version number only 1 is possible here right now
    DWORD m_nFileFormatVersion;
    // Size of the largest key array in the resource file
    DWORD m_nLargestKeyAry;
    // Size of the largest directory name in the resource file (including 0 terminator)
    DWORD m_nLargestDirNameSize;
    // Size of the largest resource name in the resource file (including 0 terminator)
    DWORD m_nLargestRezNameSize;
    // Size of the largest comment in the resource file (including 0 terminator)
    DWORD m_nLargestCommentSize;
    // Original file name user passed in to open the file
    char* m_sFileName;
    // If TRUE then lower case may be present in file and directory names (DEFAULT IS FALSE)
    BOOL m_bLowerCaseUsed;
    // If TRUE then Rez items can be accessed by their ID, if false then they can not be (DEFAULT IS FALSE)
    BOOL m_bItemByIDUsed;
    // number of hash bins in the ItmByName hash table
    unsigned int m_nByNameNumHashBins;
    // number of hash bins in the ItmByID hash table
    unsigned int m_nByIDNumHashBins;
    // number of hash bins in the Directory hash table
    unsigned int m_nDirNumHashBins;
    // number of hash bins in the Type hash table
    unsigned int m_nTypNumHashBins;
    // free list of RezItm's using the hash table element inside the RezItem
    CRezItmHashTableByName m_hashRezItmFreeList;
    // list of RezItm chunks
    CRezItmChunkList m_lstRezItmChunks;
    // number of rez items to allocate at once in a chunk
    unsigned int m_nRezItmChunkSize;
};

#endif
