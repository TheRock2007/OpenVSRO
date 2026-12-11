"""Update one module setting while preserving unrelated Server.cfg bytes."""
import re


def masked_code(text):
    pattern = r'"(?:\\.|[^"\\])*"|//[^\r\n]*|/\*.*?\*/'
    return re.sub(pattern, lambda m: ''.join(c if c in '\r\n' else ' ' for c in m.group()), text, flags=re.S)


def set_block_value(path, block, key, value):
    raw = open(path, 'rb').read()
    text = raw.decode('latin-1')
    newline = '\r\n' if '\r\n' in text else '\n'
    code = masked_code(text)
    depth = 0
    previous = None
    start = end = None
    for token in re.finditer(r'[A-Za-z_]\w*|[{}]', code):
        word = token.group()
        if word == '{':
            if depth == 0 and previous == block:
                start = token.end()
            depth += 1
        elif word == '}':
            depth -= 1
            if depth < 0:
                raise ValueError('Unbalanced Server.cfg braces')
            if start is not None and depth == 0:
                end = token.start()
                break
        elif depth == 0:
            previous = word
    if start is None or end is None:
        raise ValueError('No complete %s block in %s' % (block, path))
    if any(c in value for c in '\r\n"'):
        raise ValueError('Configuration values must fit a single quoted line')
    found = None
    level = 1
    # Match keys only at the module's own nesting depth.
    offset = start
    for line in code[start:end].splitlines(True):
        if level == 1 and re.match(r'^\s*' + re.escape(key) + r'\s+', line):
            found = (offset, offset + len(line.rstrip('\r\n')))
        level += line.count('{') - line.count('}')
        offset += len(line)
    entry = '\t%-31s "%s"' % (key, value)
    if found:
        text = text[:found[0]] + entry + text[found[1]:]
        result = 'replaced'
    else:
        line_start = max(text.rfind('\n', 0, end), text.rfind('\r', 0, end)) + 1
        if text[line_start:end].strip():
            text = text[:end] + newline + entry + newline + text[end:]
        else:
            text = text[:line_start] + entry + newline + text[line_start:]
        result = 'added'
    with open(path, 'wb') as stream:
        stream.write(text.encode('latin-1'))
    return result
