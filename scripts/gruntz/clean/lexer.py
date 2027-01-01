"""Lexical removal of reconstruction annotations without touching literals.

The text reads as if the annotations had never been there: a label or a comment
that stood alone leaves no line behind, and a macro written over several lines
keeps its breaks.
"""

import re

#: A line break inside a word, or between the two characters that open or close
#: a comment. Every other break of a continued line stays where it is.
_SPLIT = re.compile(r'(?<=\w)\\\n(?=\w)|(?<=/)\\\n(?=[/*])|(?<=\*)\\\n(?=/)')
#: Stands where something was removed until `tidy` has put the lines in order.
GONE = '\1'
#: The label macros of include/rva.h, and the macro that tells our Clang tools
#: the class of a message map: {name: number of arguments}.
ARITY = {'RVA': 2, 'DATA': 1, 'RVA_COMPGEN': 3, 'RVA_DYNINIT': 3,
         'DATA_MESSAGE_MAP': 2, 'DATA_COMPGEN': 2, 'MFC_MESSAGE_MAP_CLASS': 1}


def tokens(text):
    i = 0
    while i < len(text):
        start = i
        if text.startswith('//', i):
            i = text.find('\n', i)
            if i < 0:
                i = len(text)
            while i < len(text) and text[i - 1] == '\\':
                end = text.find('\n', i + 1)
                i = len(text) if end < 0 else end
            yield 'comment', text[start:i]
        elif text.startswith('/*', i):
            end = text.find('*/', i + 2)
            if end < 0:
                raise ValueError('unterminated comment')
            i = end + 2
            yield 'comment', text[start:i]
        elif text[i] in '\"\'':
            quote = text[i]
            i += 1
            while i < len(text) and text[i] != quote:
                i += 2 if text[i] == '\\' else 1
            if i >= len(text):
                raise ValueError('unterminated literal')
            i += 1
            yield 'literal', text[start:i]
        elif text[i].isalpha() or text[i] == '_':
            i += 1
            while i < len(text) and (text[i].isalnum() or text[i] == '_'):
                i += 1
            yield 'word', text[start:i]
        elif text[i].isspace() or text.startswith('\\\n', i):
            i += 1 if text[i].isspace() else 2
            yield 'space', text[start:i]
        else:
            i += 1
            yield 'punctuation', text[start:i]


def without_clang(text):
    """The text as cl reads it where a condition asks for Clang: only the tools
    of the reconstruction compile with Clang."""
    output, conditions = [], []
    for line in text.split('\n'):
        directive = re.match(r'\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)', line)
        word, test = directive.groups() if directive else ('', '')
        test = re.sub(r'[\s\1]', '', test)
        mine = False
        if word in ('if', 'ifdef', 'ifndef'):
            mine = '__clang__' in test
            if mine:
                asked = {'ifdef': {'__clang__': False}, 'ifndef': {'__clang__': True},
                         'if': {'defined(__clang__)': False, '!defined(__clang__)': True}}
                if test not in asked[word]:
                    raise ValueError(f'unknown condition on Clang: #{word} {test}')
                conditions.append(asked[word][test])
            else:
                conditions.append(None)
        elif word and not conditions:
            raise ValueError(f'#{word} without a condition')
        elif word:
            mine = conditions[-1] is not None
            if word == 'elif' and (mine or '__clang__' in test):
                raise ValueError('unknown condition on Clang: #elif')
            if word == 'endif':
                conditions.pop()
            elif word == 'else' and mine:
                conditions[-1] = not conditions[-1]
        output.append(GONE if mine or False in conditions else line)
    if conditions:
        raise ValueError('a condition without its #endif')
    return '\n'.join(output)


def without_labels(parts):
    """The text of the tokens `parts` without the annotations."""
    output = []
    i = 0
    while i < len(parts):
        kind, word = parts[i]
        if kind == 'word' and word == 'OVERRIDE':
            output.append(GONE)
            i += 1
            continue
        if kind != 'word' or word not in ARITY:
            if kind == 'word' and (word.startswith(('RVA_', 'DATA_'))
                                   or word == 'GRUNTZ_EMIT_META'):
                raise ValueError(f'unknown reconstruction annotation: {word}')
            output.append(word)
            i += 1
            continue
        opening = i + 1
        while opening < len(parts) and parts[opening][0] == 'space':
            opening += 1
        if opening == len(parts) or parts[opening][1] != '(':
            raise ValueError(f'{word}: expected macro invocation')
        stack, args = ['('], []
        start = cursor = opening + 1
        while cursor < len(parts):
            token_kind, spelling = parts[cursor]
            if token_kind == 'punctuation':
                if spelling in '([{':
                    stack.append(spelling)
                elif spelling in ')]}':
                    if not stack or stack.pop() != {')': '(', ']': '[', '}': '{'}[spelling]:
                        raise ValueError(f'{word}: unbalanced arguments')
                    if not stack:
                        args.append(parts[start:cursor])
                        break
                elif spelling == ',' and len(stack) == 1:
                    args.append(parts[start:cursor])
                    start = cursor + 1
            cursor += 1
        else:
            raise ValueError(f'{word}: unterminated invocation')
        if len(args) != ARITY[word]:
            raise ValueError(f'{word}: expected {ARITY[word]} arguments, got {len(args)}')
        output.append(without_labels(args[1]).strip() if word == 'DATA_COMPGEN' else GONE)
        i = cursor + 1
    return ''.join(output)


def _closed(line):
    """A line with the gaps of what was removed from it closed."""
    line = re.sub(rf'^(\s*){GONE}[\s{GONE}]*', r'\1', line)

    def gap(match):
        before, after = line[:match.start()][-1:], line[match.end():][:1]
        return '' if before in ('', '(', '[') or after in ('', ';', ',', ')', ']') else ' '
    return re.sub(rf'\s*{GONE}[\s{GONE}]*', gap, line)


def tidy(text):
    """The lines without the gaps: a line from which everything was removed goes,
    and the blank lines around it become one, or none at the edge of a block and in
    front of an `else`."""
    output, empty, removed = [], 0, False
    for line in text.split('\n'):
        rest = line.replace(GONE, '').strip()
        if GONE in line and rest in ('', '\\'):
            if not rest and output and not empty and output[-1].endswith('\\'):
                output[-1] = output[-1][:-1].rstrip()       # the last line of a macro
            removed = True
            continue
        if not rest:
            empty += 1
            continue
        if GONE in line and rest == ';' and output and not empty:
            output[-1] += rest              # the annotation had a line of its own
            continue
        line = (_closed(line) if GONE in line else line).rstrip()
        edge = removed and (not output or re.search(r'\{$|^\s*(public|protected|private):$',
                                                    output[-1]) or re.match(r'\}|else\b', rest))
        if empty and output and not edge:
            output.append('')
        output.append(line)
        empty, removed = 0, False
    return '\n'.join(output) + '\n'


def clean_source(text):
    if '\0' in text or GONE in text:
        raise ValueError('control character in source')
    text = _SPLIT.sub('', text.replace('\r\n', '\n'))
    # Literals and license comments stand aside while the lines are worked on.
    kept = []

    def aside(kind, word):
        if kind == 'literal' or kind == 'comment' and re.search(
                r'copyright|SPDX-License|permission is hereby', word, re.I):
            kept.append(word)
            return f'\0{len(kept) - 1}\0'
        return GONE if kind == 'comment' else word
    text = ''.join(aside(kind, word) for kind, word in tokens(text))
    # rva.h also supplies the project's integer types: ProjectInts.h does that.
    text = re.sub(r'(?m)^(\s*#\s*include\s*)<rva\.h>', r'\1<ProjectInts.h>', text)
    text = re.sub(r'(?m)^\s*#\s*define\s+MFC_MESSAGE_MAP_CLASS\b.*$', GONE, without_clang(text))
    text = tidy(without_labels(list(tokens(text))))
    return re.sub(r'\0(\d+)\0', lambda match: kept[int(match[1])], text)
