# ZTools typed callbacks: two type-erasing function-pointer casts

[ztools.h](../../../include/ZTools/ztools.h) keeps the two casts of the surviving
library design. `zSymTab<T>` stores its typed destructor and passes its typed
visit function through the erased `zPTree` interface.

## Every occurrence and its call chain

| Occurrence | Expression | Source type → destination type |
| --- | --- | --- |
| `zSymTab<T>` constructor | `reinterpret_cast<dtorf_t>(dtf)` | `void (*)(T*)` → `void (*)(void*)` |
| `zSymTab<T>::traverse` | `reinterpret_cast<stvf_t>(vf)` | `void (*)(const char*, T*, void*)` → `int (*)(const char*, void*, void*)` |

The destructor callback is stored in `zPtrColl::dtor`.
[zPTree::cleanup](../../../src/ZTools/ptree/ptctdt.cpp) invokes
`destroy(n->body)` when active cleanup is enabled; `destroy` calls that
pointer. The callback destroys the typed object and does not deallocate
storage; cleanup then deallocates the erased body and the node.

The traversal callback reaches
[zPTree::_trav](../../../src/ZTools/ptree/pttrav.cpp), which calls
`f(p->symbol, p->body, supplementary)` through the converted type.
[ButeMgr.h](../../../include/ButeMgr/ButeMgr.h) instantiates item and nested tag
tables; [ButeMgr.cpp](../../../src/ButeMgr/ButeMgr.cpp) traverses them through
`AuxTabItemsSave` and `NewTabsSave`.

## Language and ABI assessment

The [function-pointer conversion rule](https://eel.is/c++draft/expr.reinterpret.cast)
permits changing pointer types; the [call rule](https://eel.is/c++draft/expr.call#6)
requires a compatible function type at invocation. Substituting `void*` for
`T*` in a parameter, or `int` for a `void` result, does not make the function
types compatible, so both indirect calls are undefined behavior at the
language level. Shared `__cdecl`, identical pointer widths, matching x86
argument slots and an ignored result explain why the target ABI executes them
as intended. The casts allocate nothing and truncate nothing. A live,
correctly aligned `T` must underlie each active typed payload.

A typed adapter (a `void*` destructor wrapper and a stack-owned traversal
context) removes the undefined behavior but is a different program: it changes
the code of every `traverse` caller, which retail does not have. The casts are
therefore retained as the audited boundary of the original library.

## Source witness

The [NOLF ZTools header](https://github.com/osgcc/no-one-lives-forever/blob/dfbe22fb4cc01bf7e5f54a79174fa8f108dd2f54/LT2/lithshared/incs/ztools.h#L1205-L1274),
Git blob `8f548108894313b5b62d5cb6b17e6f078128cbd1`, contains both casts and the
`stvf_t` declaration with an implicit `int` result; the compiled library's
`zPTree::_trav` symbol confirms that result type. Adoption decisions are in
[the lineage ledger](../../../config/lithtech_lineage.tsv).
