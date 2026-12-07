#!/usr/bin/env python3
"""mq5_to_cpp.py - turn an MQL5 source file into a C++ include for the g++ harness.

usage: mq5_to_cpp.py <in.mq5> <out.inc> [--const-inputs]

Line-preserving, line-local rewrites (everything else is copied verbatim):

  #property ...                 -> dropped (empty line)
  input group "..."             -> dropped (empty line); same for "sinput group"
  input  T name = v; // text    -> T name = v; // text
  sinput T name = v;            -> T name = v;
      with --const-inputs       -> static const T name = v;
  [static] T name[];            -> [static] MqlArray<T> name;      (global, local or member)
  T &name[]   (parameter)       -> MqlArray<T> &name               ("const T &name[]" keeps its const)

The output starts with a '#line 1 "<in.mq5>"' directive and has exactly one
output line per input line, so g++ diagnostics point at the .mq5 file.
Text inside comments and string literals is never rewritten.
"""
import re
import sys

# words that can precede "name[];" without being a type
_NOT_A_TYPE = {
    "return", "delete", "new", "else", "case", "goto", "typedef", "using", "struct", "class",
    "enum", "union", "if", "while", "for", "do", "switch", "throw", "sizeof", "operator",
    "public", "private", "protected", "virtual", "const", "static", "extern", "input",
    "sinput", "template", "typename", "namespace", "break", "continue", "default",
}

_RE_PROPERTY = re.compile(r"^\s*#\s*property\b")
_RE_GROUP = re.compile(r"^\s*s?input\s+group\b")
_RE_INPUT = re.compile(r"^(\s*)(s?input)(\s+)(?=\S)")
_RE_DYN_DECL = re.compile(
    r"^(?P<lead>\s*(?:static\s+)?(?:const\s+)?)(?P<type>[A-Za-z_]\w*)(?P<gap>\s+)"
    r"(?P<name>[A-Za-z_]\w*)\s*\[\s*\]\s*;"
)
_RE_ARRAY_PARAM = re.compile(r"\b(?P<type>[A-Za-z_]\w*)(?P<gap>\s*&\s*)(?P<name>[A-Za-z_]\w*)\s*\[\s*\]")
_RE_NO_INIT = re.compile(r"^\s*([A-Za-z_]\w*)\s+([A-Za-z_]\w*)\s*;")


def read_source(path):
    """Read an .mq5 file: UTF-16 (MetaEditor default) or UTF-8/ANSI, any line endings."""
    with open(path, "rb") as fh:
        data = fh.read()
    if data.startswith(b"\xff\xfe") or data.startswith(b"\xfe\xff"):
        text = data.decode("utf-16")
    elif data.startswith(b"\xef\xbb\xbf"):
        text = data[3:].decode("utf-8", errors="replace")
    else:
        try:
            text = data.decode("utf-8")
        except UnicodeDecodeError:
            text = data.decode("cp1252", errors="replace")
    return text.replace("\r\n", "\n").replace("\r", "\n")


def mask_line(line, in_block):
    """Return (masked, in_block_after): `masked` has the same length as `line`,
    with comment text and string/char literal contents replaced by spaces."""
    out = []
    i, n = 0, len(line)
    while i < n:
        if in_block:
            end = line.find("*/", i)
            if end < 0:
                out.append(" " * (n - i))
                i = n
            else:
                out.append(" " * (end + 2 - i))
                i = end + 2
                in_block = False
            continue
        c = line[i]
        if c == "/" and i + 1 < n and line[i + 1] == "/":
            out.append(" " * (n - i))
            i = n
        elif c == "/" and i + 1 < n and line[i + 1] == "*":
            out.append("  ")
            i += 2
            in_block = True
        elif c in "\"'":
            j = i + 1
            while j < n and line[j] != c:
                j += 2 if line[j] == "\\" else 1
            if j >= n:                    # unterminated literal: blank the rest
                out.append(c + " " * (n - i - 1))
                i = n
            else:                         # keep the quotes, blank the contents
                out.append(c + " " * (j - i - 1) + c)
                i = j + 1
        else:
            out.append(c)
            i += 1
    return "".join(out), in_block


def convert_line(line, masked, const_inputs):
    """Rewrite one source line; `masked` is its comment/string-free twin."""
    # --- input / sinput declarations -------------------------------------
    m = _RE_INPUT.match(masked)
    if m:
        rest = line[m.end():]
        rest_masked = masked[m.end():]
        if const_inputs:
            ni = _RE_NO_INIT.match(rest_masked)
            if ni:  # "input int X;" has no initialiser: a const needs one
                rest = "%s %s = %s();%s" % (ni.group(1), ni.group(2), ni.group(1), rest[ni.end():])
            return m.group(1) + "static const " + rest
        return m.group(1) + rest

    # --- dynamic array declaration: Type name[]; --------------------------
    m = _RE_DYN_DECL.match(masked)
    if m and m.group("type") not in _NOT_A_TYPE:
        return "%sMqlArray<%s>%s%s;%s" % (
            m.group("lead"), m.group("type"), m.group("gap"), m.group("name"), line[m.end():])

    # --- array parameters: Type &name[] -----------------------------------
    pieces = []
    last = 0
    for m in _RE_ARRAY_PARAM.finditer(masked):
        if m.group("type") in _NOT_A_TYPE:
            continue
        pieces.append(line[last:m.start()])
        pieces.append("MqlArray<%s> &%s" % (m.group("type"), m.group("name")))
        last = m.end()
    if pieces:
        pieces.append(line[last:])
        return "".join(pieces)
    return line


def convert(text, source_name, const_inputs=False):
    out = ['#line 1 "%s"' % source_name.replace("\\", "/").replace('"', '\\"')]
    in_block = False
    lines = text.split("\n")
    if lines and lines[-1] == "":
        lines.pop()
    for line in lines:
        was_in_block = in_block
        masked, in_block = mask_line(line, in_block)
        if _RE_PROPERTY.match(masked) or _RE_GROUP.match(masked):
            # dropped line; keep a block comment that starts on it open
            out.append("/*" if (in_block and not was_in_block) else "")
            continue
        out.append(convert_line(line, masked, const_inputs))
    return "\n".join(out) + "\n"


def main(argv):
    args = [a for a in argv[1:] if not a.startswith("--")]
    flags = [a for a in argv[1:] if a.startswith("--")]
    unknown = [f for f in flags if f != "--const-inputs"]
    if len(args) != 2 or unknown:
        sys.stderr.write("usage: mq5_to_cpp.py <in.mq5> <out.inc> [--const-inputs]\n")
        return 2
    src, dst = args
    try:
        text = read_source(src)
    except OSError as exc:
        sys.stderr.write("mq5_to_cpp.py: cannot read %s: %s\n" % (src, exc))
        return 1
    result = convert(text, src, "--const-inputs" in flags)
    with open(dst, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(result)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
