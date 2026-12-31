#ifndef RezTypes_H
#define RezTypes_H

#include <RezMgr/RezTypeTag.h>

// Types specific to the resource manager

// The name of a resource directory (constant)
typedef const char* REZCDIRNAME;
// The name of a resource (constant)
typedef const char* REZCNAME;

// The name of a resource directory
typedef char* REZDIRNAME;
// The name of a resource
typedef char* REZNAME;
// The description for a resource
typedef char* REZDESC;
// The path of a resource
typedef char* REZPATH;
// The ID of a resource
typedef DWORD REZID;
// The type of a resource
typedef RezTypeTag REZTYPE;
// The size type for a resource
typedef DWORD REZSIZE;
// The index value for a resource key
typedef DWORD REZKEYINDEX;
// The value in a resource key
typedef DWORD REZKEYVAL;
// The time value for resources
typedef DWORD REZTIME;

#endif
