#!/usr/bin/env python3
"""One-off helper: appends //@ markup to the rows of the field tables (see gen_schema.py). Not part of the build."""
import re, sys

def patch(path, ident, rows, before=None):
    raw = open(path, 'rb').read().decode('utf8')
    crlf = '\r\n' in raw
    nl = '\r\n' if crlf else '\n'
    m = None
    for cand in re.finditer(r'([ \t]*)D2BinFieldInputStrc\s+' + (ident or r'\w+') + r'\s*\[\s*\w*\s*\]\s*=\s*\{(.*?)\n\s*\};', raw, re.S):
        ls = cand.group(0).split('\n')
        def line(k):
            return next((l for l in ls if l.lstrip().startswith('{"' + k + '"')), None)
        if all(line(k) is not None and '//@' not in line(k) for k in rows):
            m = cand
            break
    assert m, (path, ident)
    block = m.group(0)
    lines = block.split('\n')
    done = set()
    for i, l in enumerate(lines):
        r = re.match(r'\s*\{\s*"([^"]*)"', l)
        if r and r.group(1) in rows and '//@' not in l:
            body = l.rstrip('\r')
            lines[i] = body + ' //@ ' + rows[r.group(1)] + ('\r' if crlf else '')
            done.add(r.group(1))
    missing = set(rows) - done
    assert not missing, (ident, missing)
    new = '\n'.join(lines)
    if before:
        ind = m.group(1)
        new = ''.join(ind + b + nl for b in before) + new.lstrip()
    raw = raw[:m.start()] + new + raw[m.end():]
    open(path, 'wb').write(raw.encode('utf8'))
