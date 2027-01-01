"""gruntz.verify.fingerprint_text - what a function's text is, as one hash.

The hash answers "has this function been edited?", and a rename or a new
layout is no edit. So the text is reduced to what a compiler is told:

  * comments, spacing and line breaks do not count (gruntz.core.cxx);
  * an identifier counts by its position among the identifiers of the
    function: the first distinct one is #1, the next #2, and so on. Macro and
    type names are identifiers;
  * keywords with the built-in types, literals, operators and punctuation
    count as they are written.

So a rename keeps the hash, and another statement, another literal or `int` in
the place of a named type changes it. Two things follow. One name exchanged for
another at every place of a function (`m_a` for `m_b`) is not told from a
rename. A rename that makes two names of a function one, or one two, is told as
an edit.

A function's text is found by its `RVA(addr, size)` label: everything from the
label to the closing brace of the body, wherever the file is, so overloads and
inline functions of a header have their own. `labels` reads a file's.
"""

from __future__ import annotations

import hashlib
import re

from gruntz.core import cxx

#: In front of every hash made by this rule; a hash without it was made from
#: the lines of the function as they are written.
RULE = "n1:"

KEYWORDS = frozenset("""
    asm auto bool break case catch char class const const_cast continue default
    delete do double dynamic_cast else enum explicit extern false float for
    friend goto if inline int long mutable namespace new operator private
    protected public register reinterpret_cast return short signed sizeof static
    static_cast struct switch template this throw true try typedef typeid
    typename union unsigned using virtual void volatile wchar_t while
    __asm _asm __based __cdecl _cdecl __declspec __except __fastcall _fastcall
    __finally __inline _inline __int8 __int16 __int32 __int64 __leave __stdcall
    _stdcall __try
""".split())
_DIRECTIVES = frozenset("define elif else endif error if ifdef ifndef include "
                        "line pragma undef".split())
_ASM = ("__asm", "_asm", "asm")
#: Labels that can stand between an RVA label and its function.
_LABELS = frozenset("RVA RVA_COMPGEN RVA_DYNINIT DATA DATA_MESSAGE_MAP".split())
_HEX = re.compile(r"0[xX][0-9a-fA-F]+\Z")


def _asm_words(tokens: list[str]) -> set[int]:
    """Indexes of the tokens inside `__asm { }` blocks."""
    inside: set[int] = set()
    for start, token in enumerate(tokens):
        if token in _ASM and tokens[start + 1:start + 2] == ["{"]:
            stop = closing(tokens, start + 1)
            inside.update(range(start + 2, stop if stop is not None else len(tokens)))
    return inside


def normalised(tokens: list[str]) -> list[str]:
    asm = _asm_words(tokens)
    # mnemonics and registers are no names of ours; an operand that the C++ of
    # the function names as well is
    outside = {token for index, token in enumerate(tokens) if index not in asm} \
        if asm else set()
    places: dict[str, str] = {}
    out = []
    for index, token in enumerate(tokens):
        if not cxx.is_identifier(token) or token in KEYWORDS \
                or (token in _DIRECTIVES and index and tokens[index - 1] == "#") \
                or (index in asm and token not in outside):
            out.append(token)
        else:
            out.append(places.setdefault(token, f"#{len(places) + 1}"))
    return out


def of_tokens(tokens: list[str]) -> str:
    text = "\x1f".join(normalised(tokens))
    return RULE + hashlib.sha1(text.encode("utf-8", "replace")).hexdigest()[:12]


def of_text(text: str) -> str:
    return of_tokens(cxx.tokens(text))


def closing(tokens: list[str], start: int) -> int | None:
    """The index that closes the bracket at `start`."""
    pairs = {"(": ")", "{": "}"}
    opening, close, depth = tokens[start], pairs[tokens[start]], 0
    for index in range(start, len(tokens)):
        if tokens[index] == opening:
            depth += 1
        elif tokens[index] == close:
            depth -= 1
            if not depth:
                return index
    return None


def body_span(tokens: list[str], start: int) -> tuple[int, int] | None:
    """[first, last] token of the function definition that follows a label;
    None when a declaration or nothing follows."""
    while tokens[start:start + 1] and tokens[start] in _LABELS \
            and tokens[start + 1:start + 2] == ["("]:
        stop = closing(tokens, start + 1)
        if stop is None:
            return None
        start = stop + 1
    if tokens[start:start + 1] == ["BEGIN_MESSAGE_MAP"]:
        # the SDK's macros write the function: the map is its text
        try:
            return start, tokens.index("END_MESSAGE_MAP", start)
        except ValueError:
            return None
    index = start
    while index < len(tokens):
        token = tokens[index]
        if token == "(":
            stop = closing(tokens, index)
            if stop is None:
                return None
            index = stop
        elif token == "{":
            stop = closing(tokens, index)
            return None if stop is None else (start, stop)
        elif token in (";", "}"):
            return None
        index += 1
    return None


def labels(tokens: list[str]) -> dict[int, tuple[int, int]]:
    """{retail address: [first, last] token of its function} of one file."""
    found = {}
    for index, token in enumerate(tokens):
        if token == "RVA" and tokens[index + 1:index + 2] == ["("] \
                and _HEX.match((tokens[index + 2:index + 3] or [""])[0]):
            stop = closing(tokens, index + 1)
            span = body_span(tokens, stop + 1) if stop is not None else None
            if span is not None:
                found[int(tokens[index + 2], 16)] = span
    return found


def read(text: str) -> tuple[str, dict[int, str]]:
    """(the hash of the whole file, {retail address: the hash of its function})."""
    tokens = cxx.tokens(text)
    return of_tokens(tokens), {
        rva: of_tokens(tokens[first:last + 1])
        for rva, (first, last) in labels(tokens).items()}
