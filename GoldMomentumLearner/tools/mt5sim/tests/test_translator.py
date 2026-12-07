#!/usr/bin/env python3
"""test_translator.py - tests of mq5_to_cpp.py (spec sec 15) and of the sec-14 API surface.

  * valid snippets translate and compile (g++ -fsyntax-only against the runtime headers)
  * forbidden constructs are rejected by the translator with a message naming the line
  * MQL5 API outside spec sec 14 (and C++ library functions) do not compile

usage: test_translator.py [--work DIR] [--cxx g++]
"""
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SIM = os.path.dirname(HERE)
TRANSLATOR = os.path.join(SIM, "mq5_to_cpp.py")
RUNTIME = os.path.join(SIM, "runtime")

HEADER = """
input int    InpA = 5;          // a
input double InpB = 1.5;        // b
int g_x = 0;
"""

OK_CASES = {
    "minimal": HEADER + """
int OnInit() { return(INIT_SUCCEEDED); }
void OnTick() { g_x++; }
""",
    "arrays_structs": HEADER + """
struct S { long id; double v[3]; uchar name[8]; };
S g_s[];
double g_buf[10];
void Fill(S &arr[], const double &vals[])
  {
   int n = ArraySize(vals);
   ArrayResize(arr, n);
   for(int i = 0; i < n; i++)
     {
      ZeroMemory(arr[i]);
      arr[i].id = (long)i;
      arr[i].v[0] = vals[i];
     }
  }
int OnInit()
  {
   double d[];
   ArrayResize(d, 3);
   ArrayInitialize(d, 2.0);
   Fill(g_s, d);
   Fill(g_s, g_buf);
   uchar raw[];
   StructToCharArray(g_s[0], raw);
   return(INIT_SUCCEEDED);
  }
""",
    "enums_datetime_string": """
enum ENUM_X { X_A = 0, // a
              X_B = 1  // b
            };
input ENUM_X   InpX = X_B;
input datetime InpT = D'2021.01.05 10:00';
input string   InpS = "s";
string g_name = "";
int OnInit()
  {
   g_name = StringFormat("%s_%I64d_%d", InpS, (long)InpT, (int)InpX);
   if(InpX == X_A) return(INIT_FAILED);
   return(INIT_SUCCEEDED);
  }
double OnTester() { return(0.0); }
void OnDeinit(const int reason) { Print("bye ", reason); }
""",
}

# construct -> expected fragment of the error message
REJECT_CASES = {
    "static_local": ("void F() { static int c = 0; c++; }\nint OnInit() { F(); return(INIT_SUCCEEDED); }", "static"),
    "include": ("#include <Trade\\Trade.mqh>\nint OnInit() { return(INIT_SUCCEEDED); }", "include"),
    "string_cast": ("int OnInit() { string s = (string)5; return(INIT_SUCCEEDED); }", "string"),
    "class": ("class C { public: int a; };\nint OnInit() { return(INIT_SUCCEEDED); }", "class"),
    "enum_to_string": ("enum E { E1 = 0 };\nint OnInit() { Print(EnumToString(E1)); return(INIT_SUCCEEDED); }",
                       "EnumToString"),
    "literal_plus_literal": ("int OnInit() { string s = \"a\" + \"b\"; return(INIT_SUCCEEDED); }", "literal"),
    "struct_with_string": ("struct S { string name; };\nint OnInit() { return(INIT_SUCCEEDED); }", "struct"),
    "new_delete": ("int OnInit() { int p = new int; return(INIT_SUCCEEDED); }", "new"),
}

# valid MQL5 that must NOT compile against the sec-14 API surface
COMPILE_FAIL_CASES = {
    "string_split": "int OnInit() { string p[]; StringSplit(\"a,b\", ',', p); return(INIT_SUCCEEDED); }",
    "bars": "int OnInit() { int n = Bars(_Symbol, PERIOD_M5); return(INIT_SUCCEEDED); }",
    "symbol_select": "int OnInit() { SymbolSelect(_Symbol, true); return(INIT_SUCCEEDED); }",
    "array_fill": "int OnInit() { int a[]; ArrayResize(a, 3); ArrayFill(a, 0, 3, 1); return(INIT_SUCCEEDED); }",
    "math_mod": "int OnInit() { double x = MathMod(5.0, 2.0); return(INIT_SUCCEEDED); }",
    "position_select_symbol": "int OnInit() { PositionSelect(_Symbol); return(INIT_SUCCEEDED); }",
    "cpp_library": "int OnInit() { double x = std::sqrt(2.0); return(INIT_SUCCEEDED); }",
    "string_plus_number": "int OnInit() { string s = \"a\"; s = s + 5; return(INIT_SUCCEEDED); }",
    "struct_by_value_format_long_d": "int OnInit() { long v = 5; string s = StringFormat(\"%d\", v); return(INIT_SUCCEEDED); }",
    # MetaEditor: "wrong parameters count" for a format call with only the format string
    "stringformat_no_args": "int OnInit() { string s = StringFormat(\"text\\r\\n\"); return(INIT_SUCCEEDED); }",
    "printformat_no_args": "int OnInit() { PrintFormat(\"text\"); return(INIT_SUCCEEDED); }",
}
# the last case compiles (it is a runtime check in mt5sim); it is listed to document that
EXPECT_COMPILE = {"struct_by_value_format_long_d"}


def translate(src, work, name):
    mq5 = os.path.join(work, name + ".mq5")
    cpp = os.path.join(work, name + ".cpp")
    with open(mq5, "w") as f:
        f.write(src)
    if os.path.exists(cpp):
        os.remove(cpp)
    p = subprocess.run([sys.executable, TRANSLATOR, mq5, cpp], capture_output=True, text=True)
    return p.returncode, p.stderr, cpp


def compile_only(cpp, cxx):
    p = subprocess.run([cxx, "-std=c++17", "-fsyntax-only", "-I", RUNTIME, cpp], capture_output=True, text=True)
    return p.returncode, p.stderr


def main():
    work = None
    cxx = "g++"
    args = sys.argv[1:]
    while args:
        a = args.pop(0)
        if a == "--work":
            work = args.pop(0)
        elif a == "--cxx":
            cxx = args.pop(0)
        else:
            print("unknown option", a)
            return 2
    if work is None:
        work = tempfile.mkdtemp(prefix="mt5sim_translator_")
    os.makedirs(work, exist_ok=True)
    fails = 0

    def report(ok, name, detail=""):
        nonlocal fails
        print(("PASS " if ok else "FAIL ") + name + ("" if ok or not detail else ": " + detail.strip()[:600]))
        if not ok:
            fails += 1

    for name, src in OK_CASES.items():
        rc, err, cpp = translate(src, work, "ok_" + name)
        if rc != 0:
            report(False, "translate_ok_" + name, err)
            continue
        rc, err = compile_only(cpp, cxx)
        report(rc == 0, "compile_ok_" + name, err)

    for name, (src, frag) in REJECT_CASES.items():
        rc, err, cpp = translate(src, work, "rej_" + name)
        ok = rc != 0 and frag.lower() in err.lower() and not os.path.exists(cpp)
        report(ok, "reject_" + name, "rc=%d stderr=%s" % (rc, err))

    for name, src in COMPILE_FAIL_CASES.items():
        rc, err, cpp = translate(src, work, "cf_" + name)
        if rc != 0:
            # rejected already by the translator: also acceptable (not valid for mt5sim)
            report(name not in EXPECT_COMPILE, "api_" + name, err)
            continue
        rc, err = compile_only(cpp, cxx)
        if name in EXPECT_COMPILE:
            report(rc == 0, "api_" + name + "_compiles", err)
        else:
            report(rc != 0, "api_" + name + "_is_compile_error", "compiled although not in spec sec 14")

    # the real EA (if present) must translate
    ea = os.path.join(os.path.dirname(os.path.dirname(SIM)), "GoldMomentumLearner.mq5")
    if os.path.exists(ea):
        cpp = os.path.join(work, "ea.cpp")
        p = subprocess.run([sys.executable, TRANSLATOR, ea, cpp], capture_output=True, text=True)
        report(p.returncode == 0, "translate_real_ea", p.stderr)
    print("translator tests: %d failed" % fails)
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
