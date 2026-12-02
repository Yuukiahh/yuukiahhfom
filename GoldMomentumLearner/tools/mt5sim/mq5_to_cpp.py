#!/usr/bin/env python3
"""mq5_to_cpp.py - translate an MQL5 Expert Advisor (single .mq5 file following the
GoldMomentumLearner coding contract, DESIGN_SPEC sec 13) into C++ for the mt5sim runtime.

Usage:  mq5_to_cpp.py <in.mq5> <out.cpp> [--class-name GMLExpert]

Transformations (DESIGN_SPEC sec 15):
  * `#property ...` and `input group "..."` lines are removed (blanked, line count is kept)
  * `input/sinput TYPE NAME = DEFAULT;`  ->
        `const TYPE NAME = mt5sim::Input<TYPE>("NAME", DEFAULT, "<label>", "TYPE");`
  * dynamic arrays `TYPE name[];` -> `mt5sim::MqlArray<TYPE> name;`  (`TYPE name[][N]` ->
    `mt5sim::MqlArray<mt5sim::Row<TYPE,N>>`)
  * fixed arrays `TYPE name[N]` (globals, locals and struct members) ->
    `mt5sim::FixArr<TYPE,N> name` (same layout, bounds checked; MQL5 aborts on out of range)
  * array parameters `[const] TYPE &name[]` -> `mt5sim::ArrRef<[const] TYPE> name`
  * everything is wrapped in `struct GMLExpert : mt5sim::ExpertBase { ... };` so that all
    globals become members (restart = delete + new = fresh, zero-initialised globals)
  * event handlers get `override`; every function gets `MT5SIM_FN("name");` (call stack for
    critical-error messages); `D'...'` / `C'...'` literals become numbers; `::f()` -> `f()`;
    top-level `static` is dropped; `const` scalar globals with constant initialisers become
    `static constexpr` (usable as array sizes)
  * `#line` directives map every C++ line back to the .mq5 line (compiler errors, UBSan,
    "array out of range ... (line N)" refer to the .mq5 source)
Rejected with an error (file:line: error: ...): static locals, `#include`/`#import`/`#resource`,
`(string)` casts, classes/templates/new/delete/this/operator/typedef/extern/virtual, C++-only
keywords used as identifiers, `EnumToString`, `"lit" + "lit"`, structs with strings, dynamic
arrays or functions, arrays passed by value, structs passed by value or returned, unsupported
event handlers, function prototypes are removed with a warning.
"""
import os
import re
import sys
import datetime as _dt

# ---------------------------------------------------------------------------------------
BUILTIN_TYPES = {
    "bool", "char", "uchar", "short", "ushort", "int", "uint", "long", "ulong", "float", "double",
    "string", "datetime", "color", "void",
}
ARITH_TYPES = BUILTIN_TYPES - {"string", "void"}
API_STRUCTS = {"MqlTick", "MqlRates", "MqlDateTime", "MqlTradeRequest", "MqlTradeResult"}
HANDLERS = {
    # name: (return type, list of accepted parameter type sequences)
    "OnInit": ("int", [[]]),
    "OnDeinit": ("void", [[["const", "int"]], [["int"]]]),
    "OnTick": ("void", [[]]),
    "OnTimer": ("void", [[]]),
    "OnTester": ("double", [[]]),
}
UNSUPPORTED_HANDLERS = {
    "OnTrade", "OnTradeTransaction", "OnChartEvent", "OnBookEvent", "OnTesterInit", "OnTesterPass",
    "OnTesterDeinit", "OnStart", "OnCalculate",
}
# C++ keywords that are not MQL5 keywords: an MQL5 identifier with one of these names breaks C++
CPP_ONLY_KEYWORDS = {
    "and", "or", "not", "xor", "bitand", "bitor", "compl", "and_eq", "or_eq", "xor_eq", "not_eq",
    "auto", "register", "export", "typename", "namespace", "union", "friend", "explicit", "inline",
    "mutable", "volatile", "signed", "unsigned", "typeid", "try", "catch", "throw", "asm", "goto",
    "nullptr", "constexpr", "decltype", "noexcept", "static_assert", "thread_local", "alignas",
    "alignof", "char16_t", "char32_t", "char8_t", "wchar_t", "dynamic_cast", "static_cast",
    "reinterpret_cast", "const_cast", "requires", "concept", "co_await", "co_return", "co_yield",
    "consteval", "constinit", "using",
}
# constructs the coding contract forbids (they are MQL5 keywords, so handled separately)
FORBIDDEN_KEYWORDS = {
    "class": "classes are not allowed (contract sec 13.2)",
    "template": "templates are not allowed (contract sec 13.2)",
    "typedef": "typedef / function pointers are not allowed (contract sec 13.2)",
    "new": "new/delete are not allowed (contract sec 13.2)",
    "delete": "new/delete are not allowed (contract sec 13.2)",
    "this": "'this' is not allowed (no classes, contract sec 13.2)",
    "operator": "operator overloading is not allowed (contract sec 13.2)",
    "virtual": "'virtual' is not allowed (no classes, contract sec 13.2)",
    "public": "access specifiers are not allowed (no classes, contract sec 13.2)",
    "private": "access specifiers are not allowed (no classes, contract sec 13.2)",
    "protected": "access specifiers are not allowed (no classes, contract sec 13.2)",
    "extern": "'extern' is not supported (use input)",
    "interface": "interfaces are not allowed (contract sec 13.2)",
}
FORBIDDEN_FUNCTIONS = {
    "EnumToString": "EnumToString is not allowed (contract sec 13.7): write an explicit name function",
}
# C library macros that would silently change the meaning of an identifier
C_MACRO_NAMES = {
    "errno", "EOF", "NAN", "INFINITY", "HUGE_VAL", "assert", "offsetof", "stdin", "stdout", "stderr",
    "EXIT_SUCCESS", "EXIT_FAILURE", "RAND_MAX", "BUFSIZ", "FILENAME_MAX", "CHAR_BIT", "MB_LEN_MAX",
    "isnan", "isinf", "isfinite", "signbit", "fpclassify", "unix", "linux",
}

MULTI_OPS = ["<<=", ">>=", "...", "::", "->", "++", "--", "<<", ">>", "<=", ">=", "==", "!=", "&&", "||",
             "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^="]

NUM_RE = re.compile(r"0[xX][0-9a-fA-F]+[uUlL]*|(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?[fFuUlL]*")
ID_RE = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")


class Tok:
    __slots__ = ("kind", "text", "orig", "start", "end", "line")

    def __init__(self, kind, text, start, end, line):
        self.kind = kind
        self.text = text
        self.orig = text
        self.start = start
        self.end = end
        self.line = line

    def __repr__(self):
        return "Tok(%s,%r,%d)" % (self.kind, self.text, self.line)


class TranslateError(Exception):
    pass


# ---------------------------------------------------------------------------------------
def parse_datetime_literal(body):
    """MQL5 D'...' literal -> epoch seconds (server time, no time zone)."""
    s = body.strip()
    if s == "":
        raise ValueError("D'' (compilation time) is not deterministic")
    m = re.match(r"^(\d{4})\.(\d{1,2})\.(\d{1,2})(?:\s+(\d{1,2})(?::(\d{1,2})(?::(\d{1,2}))?)?)?$", s)
    if m:
        y, mo, d = int(m.group(1)), int(m.group(2)), int(m.group(3))
    else:
        m = re.match(r"^(\d{1,2})\.(\d{1,2})\.(\d{4})(?:\s+(\d{1,2})(?::(\d{1,2})(?::(\d{1,2}))?)?)?$", s)
        if not m:
            raise ValueError("unsupported datetime literal format %r" % s)
        d, mo, y = int(m.group(1)), int(m.group(2)), int(m.group(3))
    hh = int(m.group(4) or 0)
    mi = int(m.group(5) or 0)
    ss = int(m.group(6) or 0)
    t = _dt.datetime(y, mo, d, hh, mi, ss)
    return int((t - _dt.datetime(1970, 1, 1)).total_seconds())


def parse_color_literal(body):
    parts = [p.strip() for p in body.split(",")]
    if len(parts) != 3:
        raise ValueError("unsupported color literal %r" % body)
    vals = [int(p, 0) for p in parts]
    for v in vals:
        if v < 0 or v > 255:
            raise ValueError("color component out of range in %r" % body)
    return vals[0] + vals[1] * 256 + vals[2] * 65536


# ---------------------------------------------------------------------------------------
class Translator:
    def __init__(self, src, path, class_name="GMLExpert"):
        self.src = src
        self.path = path
        self.class_name = class_name
        self.errors = []
        self.warnings = []
        self.toks = []
        self.edits = []  # (start_char, end_char, text)
        self.structs = []  # EA struct names (in order)
        self.enums = []  # (enum name, [value names])
        self.enum_names = set()
        self.constexpr_names = set()
        self.define_names = set()
        self.inputs = []
        self.functions = []

    # ---- diagnostics
    def err(self, line, msg):
        self.errors.append("%s:%d: error: %s" % (self.path, line, msg))

    def warn(self, line, msg):
        self.warnings.append("%s:%d: warning: %s" % (self.path, line, msg))

    # ---- tokenizer
    def tokenize(self):
        s = self.src
        n = len(s)
        i = 0
        line = 1
        at_line_start = True
        toks = []
        while i < n:
            c = s[i]
            if c == "\n":
                line += 1
                i += 1
                at_line_start = True
                continue
            if c in " \t\r\f\v":
                i += 1
                continue
            if c == "/" and i + 1 < n and s[i + 1] == "/":
                j = s.find("\n", i)
                i = n if j < 0 else j
                continue
            if c == "/" and i + 1 < n and s[i + 1] == "*":
                j = s.find("*/", i + 2)
                if j < 0:
                    self.err(line, "unterminated block comment")
                    j = n - 2
                line += s.count("\n", i, j + 2)
                i = j + 2
                continue
            if c == "#" and at_line_start:
                j = i
                start_line = line
                while True:
                    k = s.find("\n", j)
                    if k < 0:
                        k = n
                        break
                    # line continuation
                    if s[k - 1] == "\\" or (s[k - 1] == "\r" and s[k - 2] == "\\"):
                        j = k + 1
                        line += 1
                        continue
                    break
                toks.append(Tok("pp", s[i:k], i, k, start_line))
                i = k
                continue
            at_line_start = False
            if c == '"':
                j = i + 1
                while j < n and s[j] != '"':
                    if s[j] == "\\":
                        j += 1
                    elif s[j] == "\n":
                        self.err(line, "newline in string literal")
                        break
                    j += 1
                j = min(j, n - 1)
                toks.append(Tok("str", s[i:j + 1], i, j + 1, line))
                i = j + 1
                continue
            if c == "'":
                j = i + 1
                while j < n and s[j] != "'":
                    if s[j] == "\\":
                        j += 1
                    elif s[j] == "\n":
                        self.err(line, "newline in character literal")
                        break
                    j += 1
                toks.append(Tok("chr", s[i:j + 1], i, j + 1, line))
                i = j + 1
                continue
            if (c == "D" or c == "C") and i + 1 < n and s[i + 1] == "'" and (i == 0 or not (s[i - 1].isalnum() or s[i - 1] == "_")):
                j = s.find("'", i + 2)
                if j < 0 or "\n" in s[i:j]:
                    self.err(line, "unterminated %s'...' literal" % c)
                    j = s.find("\n", i)
                    if j < 0:
                        j = n - 1
                body = s[i + 2:j]
                kind = "dt" if c == "D" else "col"
                toks.append(Tok(kind, s[i:j + 1], i, j + 1, line))
                try:
                    if kind == "dt":
                        toks[-1].text = "((datetime)%dLL)" % parse_datetime_literal(body)
                    else:
                        toks[-1].text = "((color)%du)" % parse_color_literal(body)
                except ValueError as e:
                    self.err(line, str(e))
                i = j + 1
                continue
            if c.isdigit() or (c == "." and i + 1 < n and s[i + 1].isdigit()):
                m = NUM_RE.match(s, i)
                toks.append(Tok("num", m.group(0), i, m.end(), line))
                i = m.end()
                continue
            if c.isalpha() or c == "_":
                m = ID_RE.match(s, i)
                toks.append(Tok("id", m.group(0), i, m.end(), line))
                i = m.end()
                continue
            if ord(c) > 127:
                self.err(line, "non-ASCII character %r outside comments/strings (contract sec 13.1)" % c)
                i += 1
                continue
            for op in MULTI_OPS:
                if s.startswith(op, i):
                    toks.append(Tok("op", op, i, i + len(op), line))
                    i += len(op)
                    break
            else:
                toks.append(Tok("op", c, i, i + 1, line))
                i += 1
        self.toks = toks

    # ---- helpers
    def t(self, i):
        return self.toks[i] if 0 <= i < len(self.toks) else None

    def is_op(self, i, text):
        tk = self.t(i)
        return tk is not None and tk.kind == "op" and tk.text == text

    def is_id(self, i, text=None):
        tk = self.t(i)
        return tk is not None and tk.kind == "id" and (text is None or tk.text == text)

    def match_close(self, i):
        """index of the bracket matching the opening bracket at i"""
        pairs = {"(": ")", "[": "]", "{": "}"}
        open_ = self.toks[i].text
        close = pairs[open_]
        depth = 0
        for k in range(i, len(self.toks)):
            tk = self.toks[k]
            if tk.kind != "op":
                continue
            if tk.text == open_:
                depth += 1
            elif tk.text == close:
                depth -= 1
                if depth == 0:
                    return k
        raise TranslateError("%s:%d: error: unbalanced '%s'" % (self.path, self.toks[i].line, open_))

    def find_stmt_end(self, i, stop=(";",)):
        """first token index at nesting depth 0 whose text is in stop (searching from i)"""
        depth = 0
        for k in range(i, len(self.toks)):
            tk = self.toks[k]
            if tk.kind == "op":
                if tk.text in ("(", "[", "{"):
                    if depth == 0 and tk.text in stop:
                        return k
                    depth += 1
                elif tk.text in (")", "]", "}"):
                    if depth == 0:
                        return k if tk.text in stop else -1
                    depth -= 1
                elif depth == 0 and tk.text in stop:
                    return k
        return -1

    def is_type_name(self, name):
        return (name in BUILTIN_TYPES or name in API_STRUCTS or name in self.structs or name in self.enum_names
                or re.match(r"^ENUM_[A-Z0-9_]+$", name) is not None)

    def render(self, a, b):
        """text of tokens a..b (inclusive) with the original gaps and token replacements"""
        if a > b:
            return ""
        out = []
        pos = self.toks[a].start
        for k in range(a, b + 1):
            tk = self.toks[k]
            out.append(self.src[pos:tk.start])
            out.append(tk.text)
            pos = tk.end
        return "".join(out)

    def replace_span(self, a, b, text, keep_newlines=True):
        """replace tokens a..b (inclusive, including gaps between them) by text"""
        start = self.toks[a].start
        end = self.toks[b].end
        if keep_newlines:
            orig_nl = self.src.count("\n", start, end)
            new_nl = text.count("\n")
            if new_nl < orig_nl:
                text = text + "\n" * (orig_nl - new_nl)
        self.edits.append((start, end, text))

    def insert_after(self, i, text):
        e = self.toks[i].end
        self.edits.append((e, e, text))

    def blank_tokens(self, a, b):
        self.replace_span(a, b, "")

    # ---- generic declaration rewriting -------------------------------------------------
    def split_top(self, a, b, sep=","):
        """split token range a..b (inclusive) at depth-0 separators -> list of (start, end)"""
        parts = []
        depth = 0
        cur = a
        for k in range(a, b + 1):
            tk = self.toks[k]
            if tk.kind == "op":
                if tk.text in ("(", "[", "{"):
                    depth += 1
                elif tk.text in (")", "]", "}"):
                    depth -= 1
                elif tk.text == sep and depth == 0:
                    parts.append((cur, k - 1))
                    cur = k + 1
        parts.append((cur, b))
        return parts

    def count_init_elements(self, a, b):
        """number of top-level elements of a braced initializer at tokens a..b ({ ... })"""
        if not self.is_op(a, "{"):
            return None
        close = self.match_close(a)
        if close != b:
            return None
        if close == a + 1:
            return 0
        parts = self.split_top(a + 1, close - 1)
        if parts and parts[-1][0] > parts[-1][1]:  # trailing comma
            parts = parts[:-1]
        return len(parts)

    def init_depth(self, a, b):
        """brace nesting depth of an initializer"""
        d = 0
        md = 0
        for k in range(a, b + 1):
            if self.is_op(k, "{"):
                d += 1
                md = max(md, d)
            elif self.is_op(k, "}"):
                d -= 1
        return md

    def array_type(self, base, dims, line, first_count=None, allow_dynamic=True, what="array"):
        """dims: list of (expr text or '' for []) -> C++ type"""
        inner = base
        for k in range(len(dims) - 1, 0, -1):
            if dims[k] == "":
                self.err(line, "only the first dimension of an %s may be dynamic ([])" % what)
                return base
            inner = "mt5sim::FixArr<%s, (%s)>" % (inner, dims[k])
        d0 = dims[0]
        if d0 == "":
            if first_count is not None:
                return "mt5sim::FixArr<%s, %d>" % (inner, first_count)
            if not allow_dynamic:
                self.err(line, "dynamic arrays are not allowed here (contract sec 13.2: structs contain only "
                               "numbers and fixed-size numeric arrays)")
                return base
            return "mt5sim::MqlArray<%s>" % inner
        return "mt5sim::FixArr<%s, (%s)>" % (inner, d0)

    def rewrite_declaration(self, a, end, mode):
        """Declaration statement tokens a..end-1 (end = index of ';').
        mode: 'global' | 'local' | 'member'.  Returns nothing; registers edits."""
        k = a
        mods = []
        while self.is_id(k, "static") or self.is_id(k, "const"):
            mods.append(self.toks[k].text)
            k += 1
        line = self.toks[a].line
        if "static" in mods:
            if mode == "local":
                self.err(line, "static local variables are not supported (contract sec 13.3); use a global g_ variable")
                return
            if mode == "member":
                self.err(line, "static struct members are not allowed (contract sec 13.3)")
                return
        if not self.is_id(k):
            return
        type_idx = k
        base = self.toks[k].text
        k += 1
        if self.is_op(k, "&"):
            # reference declaration (not MQL5 for variables)
            self.err(line, "reference variables are not supported")
            return
        if k >= end:
            return
        decls = self.split_top(k, end - 1)
        infos = []
        any_dims = False
        for (da, db) in decls:
            if da > db or not self.is_id(da):
                return  # not a simple declaration (e.g. expression statement)
            name_idx = da
            j = da + 1
            dims = []
            while j <= db and self.is_op(j, "["):
                c = self.match_close(j)
                dims.append(self.render(j + 1, c - 1).strip() if c > j + 1 else "")
                j = c + 1
            init = None
            if j <= db:
                if not self.is_op(j, "="):
                    return  # something else (e.g. function call syntax) - leave untouched
                init = (j + 1, db)
            infos.append((name_idx, dims, init))
            if dims:
                any_dims = True
        if mode == "member":
            if base == "string":
                self.err(line, "structs must not contain strings (contract sec 13.2)")
            for (ni, dims, init) in infos:
                if init is not None:
                    self.err(line, "struct members cannot have initializers")
        is_const = "const" in mods
        constexpr = False
        if mode == "global" and is_const and base in ARITH_TYPES and not any_dims:
            constexpr = all(init is not None and self.is_constant_expr(init[0], init[1]) for (_, _, init) in infos)
            if constexpr:
                for (ni, _, _) in infos:
                    self.constexpr_names.add(self.toks[ni].text)
        drop_static = "static" in mods and mode == "global"
        if not any_dims and not constexpr and not drop_static:
            return
        prefix = "static constexpr " if constexpr else ("const " if is_const else "")
        parts = []
        for (ni, dims, init) in infos:
            name = self.toks[ni].text
            init_txt = ""
            if init is not None:
                init_txt = " = " + self.render(init[0], init[1]).strip()
            if dims:
                first_count = None
                if dims[0] == "" and init is not None:
                    first_count = self.count_init_elements(init[0], init[1])
                    if first_count is None:
                        self.err(self.toks[ni].line, "array '%s[]' with an initializer that is not a braced list" % name)
                        continue
                if len(dims) > 2 and init is not None:
                    pass  # FixArr has initializer_list constructors: nested braces work at any depth
                ty = self.array_type(base, dims, self.toks[ni].line, first_count,
                                     allow_dynamic=(mode != "member"))
                if ty.startswith("mt5sim::MqlArray") and init is not None:
                    self.err(self.toks[ni].line, "dynamic array cannot have an initializer")
                parts.append("%s%s %s%s" % (prefix if not ty.startswith("mt5sim::MqlArray") else
                                            ("" if not is_const else "const "), ty, name, init_txt))
            else:
                parts.append("%s%s %s%s" % (prefix, base, name, init_txt))
        self.replace_span(a, end - 1, "; ".join(parts))

    def is_constant_expr(self, a, b):
        for k in range(a, b + 1):
            tk = self.toks[k]
            if tk.kind in ("num", "chr", "dt", "col"):
                continue
            if tk.kind == "op":
                if tk.text in ("(", ")", "+", "-", "*", "/", "%", "<<", ">>", "&", "|", "^", "~", "!", "<", ">",
                               "<=", ">=", "==", "!=", "&&", "||", "?", ":"):
                    continue
                return False
            if tk.kind == "id":
                if tk.text in ("true", "false") or tk.text in self.constexpr_names or tk.text in self.define_names:
                    continue
                if tk.text in ARITH_TYPES and self.is_op(k - 1, "(") and self.is_op(k + 1, ")"):
                    continue  # cast
                if tk.text in ("INT_MAX", "INT_MIN", "LONG_MAX", "LONG_MIN", "UINT_MAX", "ULONG_MAX", "DBL_MAX",
                               "DBL_MIN", "DBL_EPSILON", "M_PI", "CHAR_MAX", "UCHAR_MAX", "SHORT_MAX", "USHORT_MAX"):
                    continue
                return False
            return False
        return True

    # ---- token-level checks (all code regions) ----------------------------------------
    def check_tokens(self, a, b, in_body):
        for k in range(a, b + 1):
            tk = self.toks[k]
            if tk.kind == "id":
                name = tk.text
                prev = self.t(k - 1)
                member_access = prev is not None and prev.kind == "op" and prev.text in (".", "->")
                if member_access:
                    continue
                if name in CPP_ONLY_KEYWORDS:
                    self.err(tk.line, "identifier '%s' is a C++ keyword (contract sec 13.10)" % name)
                elif name == "default" and not self.is_op(k + 1, ":"):
                    self.err(tk.line, "identifier 'default' is a C++ keyword (contract sec 13.10)")
                elif name in FORBIDDEN_KEYWORDS:
                    self.err(tk.line, "'%s': %s" % (name, FORBIDDEN_KEYWORDS[name]))
                elif name in FORBIDDEN_FUNCTIONS:
                    self.err(tk.line, FORBIDDEN_FUNCTIONS[name])
                elif name in C_MACRO_NAMES:
                    self.err(tk.line, "identifier '%s' collides with a C/C++ library macro; rename it" % name)
                elif name == "static" and in_body:
                    self.err(tk.line, "static local variables are not supported (contract sec 13.3)")
                elif name == "string" and self.is_op(k - 1, "(") and self.is_op(k + 1, ")"):
                    # (string)x cast - but not a parameter list like f(string) (never valid MQL5 anyway)
                    self.err(tk.line, "(string) casts are not allowed (contract sec 13.6): use IntegerToString/"
                                      "DoubleToString/TimeToString/StringFormat")
            elif tk.kind == "op" and tk.text == "::":
                prev = self.t(k - 1)
                if prev is None or prev.kind != "id":
                    tk.text = ""  # ::Func() -> Func()
                else:
                    self.err(tk.line, "scope resolution '%s::' is not supported" % prev.text)
            elif tk.kind == "str":
                if self.is_op(k + 1, "+") and self.t(k + 2) is not None and self.t(k + 2).kind == "str":
                    self.err(tk.line, "adding two string literals with '+' is not allowed (contract sec 13.6)")
            elif tk.kind == "pp" and in_body:
                self.handle_pp(k, in_body=True)

    # ---- preprocessor ---------------------------------------------------------------
    def handle_pp(self, k, in_body=False):
        tk = self.toks[k]
        m = re.match(r"#\s*([A-Za-z_]+)\s*(.*)", tk.text, re.S)
        if not m:
            return
        d = m.group(1)
        rest = m.group(2)
        if d == "property":
            tk.text = ""
        elif d in ("include", "import", "resource"):
            self.err(tk.line, "#%s is not supported (contract sec 13.1: single file)" % d)
            tk.text = ""
        elif d == "define":
            mm = re.match(r"([A-Za-z_][A-Za-z0-9_]*)", rest)
            if mm:
                self.define_names.add(mm.group(1))
                if mm.group(1) in CPP_ONLY_KEYWORDS:
                    self.err(tk.line, "macro name '%s' is a C++ keyword" % mm.group(1))
        elif d in ("ifdef", "ifndef", "if", "else", "elif", "endif", "undef"):
            pass
        else:
            self.err(tk.line, "unsupported preprocessor directive #%s" % d)

    # ---- inputs ---------------------------------------------------------------------
    def handle_input(self, i):
        tk = self.toks[i]
        if self.is_id(i + 1, "group"):
            # input group "Name"  (no semicolon)
            j = i + 2
            if self.t(j) is not None and self.t(j).kind == "str":
                self.blank_tokens(i, j)
                return j + 1
            self.err(tk.line, "malformed 'input group'")
            return i + 2
        end = self.find_stmt_end(i, (";",))
        if end < 0:
            self.err(tk.line, "input declaration without ';'")
            return len(self.toks)
        k = i + 1
        if self.is_id(k, "const"):
            k += 1
        if not self.is_id(k):
            self.err(tk.line, "malformed input declaration")
            return end + 1
        ty = self.toks[k].text
        if not self.is_type_name(ty):
            self.err(tk.line, "unknown input type '%s'" % ty)
        k += 1
        if not self.is_id(k):
            self.err(tk.line, "malformed input declaration")
            return end + 1
        name = self.toks[k].text
        k += 1
        if self.is_op(k, "["):
            self.err(tk.line, "input arrays are not supported")
            return end + 1
        init_txt = None
        if self.is_op(k, "="):
            if self.find_stmt_end(k + 1, (",", ";")) != end:
                self.err(tk.line, "declare one input per statement")
                return end + 1
            init_txt = self.render(k + 1, end - 1).strip()
            self.check_tokens(k + 1, end - 1, False)
            init_txt = self.render(k + 1, end - 1).strip()
        elif not (k == end):
            self.err(tk.line, "declare one input per statement")
            return end + 1
        if init_txt is None:
            init_txt = "%s()" % ty
        # label = trailing // comment on the same line
        line_end = self.src.find("\n", self.toks[end].end)
        if line_end < 0:
            line_end = len(self.src)
        rest = self.src[self.toks[end].end:line_end]
        label = ""
        mm = re.match(r"\s*//\s*(.*?)\s*$", rest)
        if mm:
            label = mm.group(1)
        label_c = label.replace("\\", "\\\\").replace('"', '\\"')
        self.inputs.append((name, ty, label))
        text = 'const %s %s = mt5sim::Input<%s>("%s", %s, "%s", "%s")' % (ty, name, ty, name, init_txt, label_c, ty)
        self.replace_span(i, end - 1, text)
        return end + 1

    # ---- structs / enums ------------------------------------------------------------
    def handle_struct(self, i):
        tk = self.toks[i]
        if not self.is_id(i + 1):
            self.err(tk.line, "anonymous structs are not supported")
            return i + 1
        name = self.toks[i + 1].text
        if self.is_op(i + 2, ";"):
            self.blank_tokens(i, i + 2)  # forward declaration
            return i + 3
        if self.is_op(i + 2, ":"):
            self.err(tk.line, "struct inheritance is not supported")
            return i + 2
        if not self.is_op(i + 2, "{"):
            self.err(tk.line, "malformed struct declaration")
            return i + 2
        if name in self.structs or name in API_STRUCTS:
            self.err(tk.line, "duplicate struct '%s'" % name)
        self.structs.append(name)
        close = self.match_close(i + 2)
        self.check_tokens(i + 3, close - 1, False)
        k = i + 3
        while k < close:
            if self.is_op(k, ";"):
                k += 1
                continue
            if self.t(k).kind == "pp":
                self.handle_pp(k)
                k += 1
                continue
            if self.is_id(k, "struct") or self.is_id(k, "enum") or self.is_id(k, "union"):
                self.err(self.t(k).line, "nested type definitions inside structs are not supported")
                k = self.find_stmt_end(k, (";",)) + 1 if self.find_stmt_end(k, (";",)) > 0 else close
                continue
            e = self.find_stmt_end(k, (";", "{"))
            if e < 0 or e > close:
                self.err(self.t(k).line, "malformed struct member")
                break
            if self.is_op(e, "{") or any(self.is_op(x, "(") for x in range(k, e)):
                self.err(self.t(k).line, "structs must not contain functions/constructors (contract sec 13.2)")
                if self.is_op(e, "{"):
                    e = self.match_close(e)
                k = e + 1
                continue
            # member declaration
            if not self.is_id(k) or not (self.is_type_name(self.t(k).text) or self.t(k).text in ("const", "static")):
                self.err(self.t(k).line, "unsupported struct member type '%s'" % self.t(k).text)
            self.rewrite_declaration(k, e, "member")
            k = e + 1
        end = close + 1
        if self.is_op(end, ";"):
            return end + 1
        self.err(tk.line, "missing ';' after struct definition (struct variables in the definition are not supported)")
        return end

    def handle_enum(self, i):
        tk = self.toks[i]
        if not self.is_id(i + 1) or not self.is_op(i + 2, "{"):
            self.err(tk.line, "malformed enum declaration (anonymous enums are not supported)")
            return i + 1
        name = self.toks[i + 1].text
        close = self.match_close(i + 2)
        self.check_tokens(i + 3, close - 1, False)
        values = []
        if close > i + 3:
            for (a, b) in self.split_top(i + 3, close - 1):
                if a > b:
                    continue
                if not self.is_id(a):
                    self.err(self.t(a).line, "malformed enumerator")
                    continue
                values.append(self.toks[a].text)
        self.enums.append((name, values))
        self.enum_names.add(name)
        end = close + 1
        if self.is_op(end, ";"):
            return end + 1
        self.err(tk.line, "missing ';' after enum definition")
        return end

    # ---- functions ------------------------------------------------------------------
    def handle_function(self, i, paren, end_tok):
        """i: first token of the declaration, paren: index of '(', end_tok: '{' or ';'"""
        name_idx = paren - 1
        name = self.toks[name_idx].text
        line = self.toks[i].line
        ret = [self.toks[k].text for k in range(i, name_idx)]
        rclose = self.match_close(paren)
        if self.is_op(end_tok, ";"):
            self.warn(line, "function prototype for '%s' removed (not needed, contract sec 13.3)" % name)
            self.blank_tokens(i, end_tok)
            return end_tok + 1
        if rclose + 1 != end_tok:
            between = " ".join(self.toks[k].text for k in range(rclose + 1, end_tok))
            self.err(line, "unexpected '%s' between parameter list and body of '%s'" % (between, name))
        self.check_tokens(i, rclose, False)
        # return type checks
        rtypes = [r for r in ret if r not in ("static", "const")]
        if "static" in ret:
            sidx = [k for k in range(i, name_idx) if self.toks[k].text == "static"]
            for k in sidx:
                self.toks[k].text = ""
        if "&" in rtypes:
            self.err(line, "functions must not return references")
        for r in rtypes:
            if r in self.structs or r in API_STRUCTS:
                self.err(line, "function '%s' returns a struct (contract sec 13.4: pass structs by reference)" % name)
        if name in UNSUPPORTED_HANDLERS:
            self.err(line, "event handler %s is not supported by mt5sim (contract sec 13.11)" % name)
        # parameters
        param_types = []
        if rclose > paren + 1:
            for (a, b) in self.split_top(paren + 1, rclose - 1):
                if a > b:
                    self.err(line, "empty parameter in '%s'" % name)
                    continue
                param_types.append(self.rewrite_param(a, b, name))
        is_handler = name in HANDLERS
        if is_handler:
            exp_ret, exp_params = HANDLERS[name]
            actual = [p for p in param_types]
            ok = rtypes == [exp_ret] and (actual in exp_params or (actual == [["void"]] and [] in exp_params))
            if not ok:
                self.err(line, "event handler %s must be declared as in contract sec 13.11 (%s %s(%s))" % (
                    name, exp_ret, name, "const int reason" if name == "OnDeinit" else ""))
            else:
                self.edits.append((self.toks[rclose].end, self.toks[rclose].end, " override"))
        self.functions.append(name)
        # body
        close = self.match_close(end_tok)
        self.insert_after(end_tok, ' MT5SIM_FN("%s");' % name)
        self.transform_body(end_tok + 1, close - 1)
        return close + 1

    def rewrite_param(self, a, b, fname):
        """returns the list of type tokens (for handler signature checks)"""
        toks = [self.toks[k] for k in range(a, b + 1)]
        texts = [t.text for t in toks]
        line = toks[0].line
        # default value
        eq = None
        depth = 0
        for k in range(a, b + 1):
            if self.is_op(k, "(") or self.is_op(k, "[") or self.is_op(k, "{"):
                depth += 1
            elif self.is_op(k, ")") or self.is_op(k, "]") or self.is_op(k, "}"):
                depth -= 1
            elif self.is_op(k, "=") and depth == 0:
                eq = k
                break
        decl_end = (eq - 1) if eq is not None else b
        k = a
        is_const = False
        if self.is_id(k, "const"):
            is_const = True
            k += 1
        if not self.is_id(k):
            self.err(line, "malformed parameter in '%s'" % fname)
            return texts
        base = self.toks[k].text
        k += 1
        is_ref = False
        if self.is_op(k, "&"):
            is_ref = True
            k += 1
        if k > decl_end:
            return [x for x in texts]  # unnamed parameter (e.g. `void`)
        if not self.is_id(k):
            self.err(line, "malformed parameter in '%s'" % fname)
            return texts
        pname = self.toks[k].text
        k += 1
        dims = []
        while k <= decl_end and self.is_op(k, "["):
            c = self.match_close(k)
            dims.append(self.render(k + 1, c - 1).strip() if c > k + 1 else "")
            k = c + 1
        if k <= decl_end:
            self.err(line, "malformed parameter '%s' in '%s'" % (pname, fname))
        if dims:
            if not is_ref:
                self.err(line, "array parameter '%s' must be passed by reference: TYPE &%s[] (contract sec 13.4)" % (pname, pname))
                return texts
            if dims[0] != "":
                self.err(line, "array parameter '%s': first dimension must be [] (contract sec 13.4)" % pname)
                return texts
            if eq is not None:
                self.err(line, "array parameters cannot have default values")
            elem = base
            for d in reversed(dims[1:]):
                if d == "":
                    self.err(line, "array parameter '%s': only the first dimension may be []" % pname)
                    return texts
                elem = "mt5sim::Row<%s, (%s)>" % (elem, d)
            if is_const:
                elem = "const " + elem
            self.replace_span(a, decl_end, "mt5sim::ArrRef<%s> %s" % (elem, pname))
            return ["array"]
        if (base in self.structs or base in API_STRUCTS) and not is_ref:
            self.err(line, "struct parameter '%s' must be passed by reference (contract sec 13.4)" % pname)
        sig = (["const"] if is_const else []) + [base] + (["&"] if is_ref else [])
        return sig

    # ---- function bodies ------------------------------------------------------------
    def transform_body(self, a, b):
        if a > b:
            return
        self.check_tokens(a, b, True)
        k = a
        while k <= b:
            tk = self.toks[k]
            if tk.kind == "id" and (tk.text == "const" or self.is_type_name(tk.text)):
                prev = self.t(k - 1)
                if prev is not None and prev.kind == "op" and prev.text in (".", "->"):
                    k += 1
                    continue
                j = k
                if tk.text == "const":
                    j = k + 1
                    if not (self.is_id(j) and self.is_type_name(self.toks[j].text)):
                        k += 1
                        continue
                # TYPE IDENT -> declaration
                if self.is_id(j + 1) and self.toks[j + 1].text not in ("const",):
                    if prev is not None and prev.kind == "id" and prev.text == "const" and tk.text != "const":
                        k += 1
                        continue
                    end = self.find_stmt_end(k, (";",))
                    if end < 0 or end > b + 1:
                        k += 1
                        continue
                    has_dims = any(self.is_op(x, "[") for x in range(j + 1, end))
                    if has_dims:
                        self.rewrite_declaration(k, end, "local")
                    k = end + 1
                    continue
            elif tk.kind == "id" and tk.text in ("struct", "enum"):
                self.err(tk.line, "type definitions inside functions are not supported")
            k += 1

    # ---- top level ------------------------------------------------------------------
    def translate_top(self):
        toks = self.toks
        i = 0
        n = len(toks)
        while i < n:
            tk = toks[i]
            if tk.kind == "pp":
                self.handle_pp(i)
                i += 1
                continue
            if tk.kind == "op" and tk.text == ";":
                i += 1
                continue
            if tk.kind == "id" and tk.text in ("input", "sinput"):
                i = self.handle_input(i)
                continue
            if tk.kind == "id" and tk.text == "struct":
                i = self.handle_struct(i)
                continue
            if tk.kind == "id" and tk.text == "enum":
                i = self.handle_enum(i)
                continue
            if tk.kind == "id" and tk.text in FORBIDDEN_KEYWORDS:
                self.err(tk.line, "'%s': %s" % (tk.text, FORBIDDEN_KEYWORDS[tk.text]))
                e = self.find_stmt_end(i, (";", "{"))
                if e < 0:
                    break
                i = (self.match_close(e) + 1) if self.is_op(e, "{") else e + 1
                continue
            # function or variable declaration
            e = self.find_stmt_end(i, (";", "{", "="))
            if e < 0:
                self.err(tk.line, "unexpected end of file / unbalanced brackets")
                break
            paren = None
            for k in range(i, e):
                if self.is_op(k, "("):
                    paren = k
                    break
            if paren is not None and self.is_op(e, "{") or (paren is not None and self.is_op(e, ";")):
                if paren == i or not self.is_id(paren - 1):
                    self.err(tk.line, "unexpected '(' at top level")
                    i = e + 1
                    continue
                # make sure the '(' belongs to the declarator (not to an initializer)
                i = self.handle_function(i, paren, e)
                continue
            end = self.find_stmt_end(i, (";",))
            if end < 0:
                self.err(tk.line, "declaration without ';'")
                break
            self.check_tokens(i, end - 1, False)
            if self.is_op(e, "{") and not any(self.is_op(x, "=") for x in range(i, e)):
                self.err(tk.line, "unexpected '{' at top level")
                i = self.match_close(e) + 1
                continue
            self.rewrite_declaration(i, end, "global")
            i = end + 1

    # ---- output ---------------------------------------------------------------------
    def apply_edits(self):
        edits = sorted(self.edits, key=lambda e: (e[0], e[1]))
        out = []
        pos = 0
        toks = self.toks
        ti = 0
        nt = len(toks)

        def render_chars(a, b):
            # original text a..b with token replacements for tokens fully inside
            nonlocal ti
            res = []
            p = a
            while ti < nt and toks[ti].start < a:
                ti += 1
            while ti < nt and toks[ti].end <= b:
                tk = toks[ti]
                res.append(self.src[p:tk.start])
                res.append(tk.text)
                p = tk.end
                ti += 1
            res.append(self.src[p:b])
            return "".join(res)

        for (s, e, text) in edits:
            if s < pos:
                raise TranslateError("internal error: overlapping edits at offset %d" % s)
            out.append(render_chars(pos, s))
            out.append(text)
            pos = e
            while ti < nt and toks[ti].start < pos:
                ti += 1
        out.append(render_chars(pos, len(self.src)))
        return "".join(out)

    def run(self, out_path):
        self.tokenize()
        try:
            self.translate_top()
        except TranslateError as e:
            self.errors.append(str(e))
        if self.errors:
            return None
        body = self.apply_edits()
        if body.count("\n") != self.src.count("\n"):
            raise TranslateError("internal error: line count changed (%d -> %d)" % (self.src.count("\n"), body.count("\n")))
        abs_in = os.path.abspath(self.path).replace("\\", "/")
        cn = self.class_name
        head = [
            "// Generated by tools/mt5sim/mq5_to_cpp.py from %s - DO NOT EDIT" % abs_in,
            '#include "mt5sim_ea.h"',
            "using namespace mt5sim::api;",
            "struct %s : mt5sim::ExpertBase {" % cn,
            '#line 1 "%s"' % abs_in,
        ]
        text = "\n".join(head) + "\n" + body
        if not text.endswith("\n"):
            text += "\n"
        nlines = text.count("\n")
        tail = ['#line %d "%s"' % (nlines + 2, os.path.abspath(out_path).replace("\\", "/")), "};", ""]
        tail.append("static const mt5sim::EnumEntry kMt5simEnums[] = {")
        for (ename, values) in self.enums:
            for v in values:
                tail.append('    {"%s", "%s", (long)%s::%s},' % (ename, v, cn, v))
        tail.append("    {nullptr, nullptr, 0}};")
        tail.append("static const mt5sim::StructSizeEntry kMt5simStructs[] = {")
        for s in self.structs:
            tail.append('    {"%s", sizeof(%s::%s)},' % (s, cn, s))
        tail.append("    {nullptr, 0}};")
        tail.append("mt5sim::ExpertBase* mt5sim_create_expert() { return new %s(); }" % cn)
        tail.append("const mt5sim::EaMeta& mt5sim_ea_meta() {")
        tail.append('  static const mt5sim::EaMeta m = {"%s", kMt5simEnums, kMt5simStructs};' % os.path.basename(self.path))
        tail.append("  return m;")
        tail.append("}")
        for s in self.structs:
            tail.append("static_assert(std::is_trivially_copyable<%s::%s>::value, \"struct %s must contain only numbers and "
                        "fixed-size numeric arrays\");" % (cn, s, s))
        return text + "\n".join(tail) + "\n"


def read_source(path):
    with open(path, "rb") as f:
        raw = f.read()
    if raw.startswith(b"\xff\xfe") or raw.startswith(b"\xfe\xff"):
        text = raw.decode("utf-16")
    elif raw.startswith(b"\xef\xbb\xbf"):
        text = raw[3:].decode("utf-8")
    else:
        text = raw.decode("utf-8", errors="replace")
    return text.replace("\r\n", "\n").replace("\r", "\n")


def main(argv):
    args = [a for a in argv[1:]]
    class_name = "GMLExpert"
    if "--class-name" in args:
        k = args.index("--class-name")
        class_name = args[k + 1]
        del args[k:k + 2]
    if len(args) != 2:
        sys.stderr.write("usage: mq5_to_cpp.py <in.mq5> <out.cpp> [--class-name NAME]\n")
        return 2
    src_path, out_path = args
    try:
        src = read_source(src_path)
    except OSError as e:
        sys.stderr.write("mq5_to_cpp: cannot read %s: %s\n" % (src_path, e))
        return 2
    tr = Translator(src, src_path, class_name)
    try:
        out = tr.run(out_path)
    except TranslateError as e:
        sys.stderr.write(str(e) + "\n")
        return 1
    for w in tr.warnings:
        sys.stderr.write(w + "\n")
    if out is None:
        for e in tr.errors:
            sys.stderr.write(e + "\n")
        sys.stderr.write("mq5_to_cpp: %d error(s), no output written\n" % len(tr.errors))
        return 1
    tmp = out_path + ".tmp"
    with open(tmp, "w", newline="\n") as f:
        f.write(out)
    os.replace(tmp, out_path)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
