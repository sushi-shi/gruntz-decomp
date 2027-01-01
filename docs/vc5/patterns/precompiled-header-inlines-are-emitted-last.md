# Inline bodies from a precompiled header are emitted last

cl 5.0 writes a translation unit's functions in definition order. An inline
function that needs an out-of-line body is written after the function that
first required it: the inline virtuals of a class follow the first
constructor that stores its vtable, base classes first.

When the class comes from a precompiled header (`/Yu`), those bodies are
written at the end of the object instead, behind the unit's own functions and
its template instances. Bodies of classes the `.cpp` declares after the
precompiled part keep their place behind the constructor.

## Reproducer

```cpp
// pch.h, compiled once with /Ycpch.h
extern int g_reg;
int Ext(const char*);
struct Base {
    virtual ~Base() {}
    virtual int F() { return 1; }
};
struct Mid : Base {
    Mid(int* p, char);
    virtual int F() { return 2; }
    virtual ~Mid() {}
    virtual void G() {}
    int* m_p;
};
inline Mid::Mid(int* p, char) { m_p = p; if (!g_reg) { Ext("a"); g_reg = 1; } }

// t.cpp, compiled with /Yupch.h
#include "pch.h"
struct Der : Mid {
    Der(int* p);
    virtual int F() { return 3; }
    virtual void H();
};
Der::Der(int* p) : Mid(p, 0) { Ext("z"); }
void Der::H() { Ext("y"); }
void Other() { Ext("x"); }
```

Section order of `t.obj`, `/O2 /MT /GX /GR`:

| the header included as text | the header precompiled |
| --- | --- |
| `Der::Der` | `Der::Der` |
| `Base::~Base`, `Base::F`, `Base` scalar deleting destructor | `Der::F`, `Der` scalar deleting destructor, `Der::~Der` |
| `Mid::F`, `Mid::~Mid`, `Mid::G`, `Mid` scalar deleting destructor | `Der::H` |
| `Der::F`, `Der` scalar deleting destructor, `Der::~Der` | `Other` |
| `Der::H` | `Base::~Base`, `Base::F`, `Base` scalar deleting destructor |
| `Other` | `Mid::F`, `Mid::~Mid`, `Mid::G`, `Mid` scalar deleting destructor |

In a longer unit "last" is a place, not the end. Measured on `GruntzMgr.cpp`
with one inline function nobody needs, of *n* calls, in front of the unit's
first function:

| *n* | the destructor of `CGameMgr` (precompiled) stands behind |
| --: | :-- |
| 0 | `CGruntzMgr::LaunchApp` |
| 200 | `CGruntzMgr::BuildMoviePath` |
| 1,000 | `CGruntzMgr::EnsureStandardVideoMode` |
| 3,000 | `CGruntzMgr::OnCommand` |

The more bodies a unit and its own headers have in front, the earlier the
precompiled ones come: the back end orders the functions by the offset of their
body and compares the offset in the header's stream with the unit's own
([the rule and its numbers](../comdat-order.md#behind-a-precompiled-header-two-streams-one-comparison)).
Where retail has a precompiled body then says how many bytes of bodies stood in
front of it, and not in which header.

Inside one class the inline members defined in the class body come out in
the order it declares them (`Mid::F` ahead of `Mid::~Mid`), and the scalar
deleting destructor closes the group. Smaller classes can lose members to the
optimizer and show another grouping; read the order off a class whose
constructor does some work.

## The scalar deleting destructor

For a class from the precompiled header with a destructor that is declared
only (`K` with `virtual ~K();` and inline virtuals `F`, `G`):

| the unit defines | section order with `/Yu` |
| --- | --- |
| `K::K`, a function, `K::~K` | `K::K`, `K` scalar deleting destructor, the function, `K::~K`, ..., `K::F`, `K::G` |
| a function, `K::~K`, a function, `K::K` | the function, `K::~K`, `K` scalar deleting destructor, the function, `K::K`, ..., `K::F`, `K::G` |
| `K::~K` only; `K::K` is inline and used | the user of `K::K`, ..., `K::~K`, ..., `K::F`, `K::G`, `K` scalar deleting destructor |

It stays behind the first function of the unit that stores the vtable and
goes to the end only when an inline constructor is all that stores it. None
of the three puts it in front of the destructor.

An inline destructor that only the scalar deleting destructor needs is
written directly behind it, with or without a precompiled header: a class
with inline virtuals `F`, `G` and an inline or implicit `~K` gives `K::F`,
`K::G`, `K` scalar deleting destructor, `K::~K`. So a deleting destructor
directly in front of a destructor, in the trailing part of an object, is the
signature of a destructor that is inline in the header and not defined by the
`.cpp`. Where the pair stands among the members of its class is
[a matter of the source](../comdat-order.md#the-scalar-deleting-destructor).

## Which compiles write this order

| compile | order |
| --- | --- |
| `/Yu` from an image another file made with `/Yc` | the bodies of the image's classes behind the unit's own functions |
| `/YX`, the compile that makes the image | the same, for every header the source includes in front of its first declaration |
| `/YX` from an image an earlier file made | the image's bodies between the unit's functions, from the first user on |
| `/Gi`, no precompiled header | the unit's functions first, too, but a base class's bodies stay behind the constructor in reverse order |

`/YX` keeps an image whose headers are the first headers of the next source
and makes it again for any other source, so a project of files with unlike
include lists precompiles every file's own headers.

"Behind the unit's own functions" is not a law. In small units the bodies
come one at a time between the functions that follow the first user, and a
change of the image's content moves them: with one more header in the image,
`CWnd::BeginModalState` and `EndModalState` stand two functions later in
`battlezdlg`. The classes of the image decide which bodies are held back; the
whole content of the image decides where they land.

The image also counts as one more name in front of the unit
([names in front](../names-in-front.md)): the key of the first name behind
`/Yu` is one higher than without it, and with `/YX` it is the same. More than
that one count changes: some unchanged functions compile differently from
the image than from the same headers read as text.

## Signature

A command-line object whose band ends with the inline members of classes
several other units also emit, in class declaration order, after its template
instances. `actionarea` ends with `CUserBase`'s and `CUserLogic`'s inline
virtuals and `CUserLogic::BuildLogicTypeTable`; compiled against a
precompiled header holding `UserLogic.h` and `LogicTypeTableInline.h` it has
retail's function order, and its 32 functions are byte-equal to the plain
compile.

The order of an object's undefined symbols follows the order its functions
are written, so the same mechanism moves the references of those bodies
behind the unit's own ([candidate linking](../linker-flags.md)).

## Limits

- The observation shows that a precompiled header was used for the unit and
  that the class was inside it. It does not name the header file or list what
  else it held, and it does not tell `/Yu` from `/YX`.
- Only the first object on the link line that needs a class shows where its
  bodies stand; every later object's copy is discarded. So each class is one
  observation.
- A function body unchanged in bytes says nothing about the others: a
  precompiled header changes what the compiler has seen before the unit.
- Unused inline functions of the precompiled header leave no undefined symbol
  in the object.
