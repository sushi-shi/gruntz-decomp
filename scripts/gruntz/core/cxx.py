"""gruntz.core.cxx - C++ text as the tokens a compiler sees.

`tokens` drops comments, spacing and line breaks, so two spellings of one piece
of code that differ only in those give the same list. A preprocessor directive
ends at its line break, so that break stays, as a "\\n" token. The text may be
a fragment: an unterminated literal ends with its line.
"""

from __future__ import annotations

import re

_TOKEN = re.compile(r"""
    (?P<space>(?:[ \t\r\f\v]|\\\r?\n)+)
  | (?P<newline>\n)
  | (?P<comment>//(?:\\\r?\n|[^\n])*|/\*.*?(?:\*/|\Z))
  | L?"(?:\\.|[^"\\\n])*"? | L?'(?:\\.|[^'\\\n])*'?
  | [A-Za-z_]\w*
  | \.?\d(?:[eE][+-]|[\w.])*
  | <<=|>>=|\.\.\.|->\*|::|->|\+\+|--|<<|>>|[<>=!]=|&&|\|\||[-+*/%&|^]=|\.\*|\#\#
  | .
""", re.X | re.S)

_IDENTIFIER = re.compile(r"[A-Za-z_]\w*\Z")


def is_identifier(token: str) -> bool:
    return bool(_IDENTIFIER.match(token))


def tokens(text: str) -> list[str]:
    out: list[str] = []
    fresh, directive = True, False         # at the start of a line; inside a `#` line
    for match in _TOKEN.finditer(text):
        kind = match.lastgroup
        if kind == "newline":
            if directive:
                out.append("\n")
            fresh, directive = True, False
        elif kind is None:
            directive = directive or (fresh and match[0] == "#")
            out.append(match[0])
            fresh = False
    return out
