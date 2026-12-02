// strings.cpp - MQL5 string, conversion, time and formatting functions.
#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <cstring>

#include "mt5sim_core.h"

namespace mt5sim {
namespace api {

static int64_t floorDiv(int64_t a, int64_t b) {
  int64_t q = a / b;
  if ((a % b != 0) && ((a < 0) != (b < 0))) q--;
  return q;
}

// ------------------------------------------------------------------------------------
// time
bool TimeToStruct(datetime value, MqlDateTime& dt) {
  MT5SIM_API_GUARD;
  int64_t days = floorDiv(value, 86400);
  int64_t sod = value - days * 86400;
  int y;
  unsigned m, d;
  CivilFromDays(days, y, m, d);
  dt.year = y;
  dt.mon = (int)m;
  dt.day = (int)d;
  dt.hour = (int)(sod / 3600);
  dt.min = (int)(sod / 60 % 60);
  dt.sec = (int)(sod % 60);
  dt.day_of_week = (int)((days + 4) % 7 + 7) % 7;
  dt.day_of_year = (int)(days - DaysFromCivil(y, 1, 1));
  return true;
}

datetime StructToTime(const MqlDateTime& dt) {
  MT5SIM_API_GUARD;
  int y = dt.year, mon = dt.mon;
  if (mon < 1 || mon > 12) {
    int k = (mon - 1) >= 0 ? (mon - 1) / 12 : -((12 - mon) / 12);
    y += k;
    mon -= k * 12;
  }
  int64_t days = DaysFromCivil(y, (unsigned)mon, 1) + (dt.day - 1);
  return (datetime)(days * 86400 + (int64_t)dt.hour * 3600 + (int64_t)dt.min * 60 + dt.sec);
}

string TimeToString(datetime value, int mode) {
  MT5SIM_API_GUARD;
  int64_t days = floorDiv(value, 86400);
  int64_t sod = value - days * 86400;
  int y;
  unsigned m, d;
  CivilFromDays(days, y, m, d);
  char buf[64];
  std::string s;
  if (mode & TIME_DATE) {
    snprintf(buf, sizeof buf, "%04d.%02u.%02u", y, m, d);
    s += buf;
  }
  if (mode & (TIME_MINUTES | TIME_SECONDS)) {
    if (!s.empty()) s += " ";
    if (mode & TIME_SECONDS)
      snprintf(buf, sizeof buf, "%02d:%02d:%02d", (int)(sod / 3600), (int)(sod / 60 % 60), (int)(sod % 60));
    else
      snprintf(buf, sizeof buf, "%02d:%02d", (int)(sod / 3600), (int)(sod / 60 % 60));
    s += buf;
  }
  return string(s);
}

datetime StringToTime(const string& value) {
  MT5SIM_API_GUARD;
  int64_t t = 0;
  if (!ParseServerTime(value.s, t)) return 0;
  return (datetime)t;
}

// ------------------------------------------------------------------------------------
// conversions
string IntegerToString(long number, int str_len, ushort fill_symbol) {
  MT5SIM_API_GUARD;
  std::string s = std::to_string(number);
  if (str_len > 0 && (int)s.size() < str_len) {
    char f = fill_symbol < 256 && fill_symbol != 0 ? (char)fill_symbol : ' ';
    s = std::string((size_t)(str_len - (int)s.size()), f) + s;
  }
  return string(s);
}

string DoubleToString(double value, int digits) {
  MT5SIM_API_GUARD;
  char buf[512];
  if (std::isnan(value)) return string("nan");
  if (std::isinf(value)) return string(value > 0 ? "inf" : "-inf");
  if (digits >= 0 && digits <= 16)
    snprintf(buf, sizeof buf, "%.*f", digits, value);
  else if (digits >= -16 && digits <= -1)
    snprintf(buf, sizeof buf, "%.*e", -digits, value);
  else
    snprintf(buf, sizeof buf, "%.8f", value);
  return string(buf);
}

double StringToDouble(const string& value) {
  MT5SIM_API_GUARD;
  const char* p = value.s.c_str();
  while (*p == ' ' || *p == '\t') p++;
  char* end = nullptr;
  double d = strtod(p, &end);
  if (end == p) return 0.0;
  return d;
}

long StringToInteger(const string& value) {
  MT5SIM_API_GUARD;
  const char* p = value.s.c_str();
  while (*p == ' ' || *p == '\t') p++;
  char* end = nullptr;
  long v = strtol(p, &end, 10);
  if (end == p) return 0;
  return v;
}

std::string EncodeString(const string& s, uint codepage) {
  (void)codepage;  // strings are ASCII in the contract; bytes are passed through
  return s.s;
}
string DecodeBytes(const unsigned char* p, int n, uint codepage) {
  (void)codepage;
  return string(std::string((const char*)p, (size_t)n));
}

// ------------------------------------------------------------------------------------
// string functions
int StringLen(const string& s) { return (int)s.s.size(); }

string StringSubstr(const string& s, int start, int length) {
  int n = (int)s.s.size();
  if (start < 0 || start >= n) return string();
  if (length < 0 || start + length > n) length = n - start;
  return string(s.s.substr((size_t)start, (size_t)length));
}

int StringFind(const string& s, const string& sub, int start) {
  if (start < 0) start = 0;
  if (sub.s.empty() || start > (int)s.s.size()) return -1;
  size_t p = s.s.find(sub.s, (size_t)start);
  return p == std::string::npos ? -1 : (int)p;
}

int StringReplace(string& str, const string& find, const string& replacement) {
  if (find.s.empty()) {
    SetLastErr(ERR_INVALID_PARAMETER);
    return -1;
  }
  std::string out;
  int count = 0;
  size_t pos = 0;
  for (;;) {
    size_t p = str.s.find(find.s, pos);
    if (p == std::string::npos) break;
    out.append(str.s, pos, p - pos);
    out += replacement.s;
    pos = p + find.s.size();
    count++;
  }
  out.append(str.s, pos, std::string::npos);
  str.s.swap(out);
  return count;
}

bool StringToUpper(string& s) {
  for (char& c : s.s) c = (char)toupper((unsigned char)c);
  return true;
}
bool StringToLower(string& s) {
  for (char& c : s.s) c = (char)tolower((unsigned char)c);
  return true;
}

ushort StringGetCharacter(const string& s, int pos) {
  if (pos < 0 || pos >= (int)s.s.size()) {
    SetLastErr(ERR_INVALID_PARAMETER);
    return 0;
  }
  return (ushort)(unsigned char)s.s[(size_t)pos];
}

bool StringSetCharacter(string& s, int pos, ushort ch) {
  int n = (int)s.s.size();
  char c = ch < 256 ? (char)ch : '?';
  if (pos < 0 || pos > n) {
    SetLastErr(ERR_INVALID_PARAMETER);
    return false;
  }
  if (ch == 0) {
    s.s.resize((size_t)pos);
    return true;
  }
  if (pos == n)
    s.s.push_back(c);
  else
    s.s[(size_t)pos] = c;
  return true;
}

string ShortToString(ushort code) {
  if (code == 0) return string();
  return string(std::string(1, code < 256 ? (char)code : '?'));
}
string CharToString(uchar code) {
  if (code == 0) return string();
  return string(std::string(1, (char)code));
}

static bool isTrimSpace(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' || c == '\f'; }
int StringTrimLeft(string& s) {
  size_t i = 0;
  while (i < s.s.size() && isTrimSpace(s.s[i])) i++;
  s.s.erase(0, i);
  return (int)i;
}
int StringTrimRight(string& s) {
  size_t n = s.s.size(), k = n;
  while (k > 0 && isTrimSpace(s.s[k - 1])) k--;
  s.s.resize(k);
  return (int)(n - k);
}
bool StringInit(string& s, int new_len, ushort ch) {
  if (new_len < 0) return false;
  s.s.assign((size_t)new_len, ch == 0 ? '\0' : (ch < 256 ? (char)ch : '?'));
  if (ch == 0) s.s.clear();
  return true;
}
int StringCompare(const string& a, const string& b, bool cs) {
  std::string x = a.s, y = b.s;
  if (!cs) {
    for (char& c : x) c = (char)tolower((unsigned char)c);
    for (char& c : y) c = (char)tolower((unsigned char)c);
  }
  int r = x.compare(y);
  return r < 0 ? -1 : (r > 0 ? 1 : 0);
}

int StringSplit_impl(const string& s, ushort sep, ArrRef<string> out) {
  std::vector<std::string> parts;
  if (!s.s.empty()) {
    char c = sep < 256 ? (char)sep : '\0';
    size_t pos = 0;
    for (;;) {
      size_t p = s.s.find(c, pos);
      if (p == std::string::npos) {
        parts.push_back(s.s.substr(pos));
        break;
      }
      parts.push_back(s.s.substr(pos, p - pos));
      pos = p + 1;
    }
  }
  int n = (int)parts.size();
  if (out.dynamic())
    out.dyn_->resize(n, 0);
  else if (n > out.size())
    n = out.size();
  for (int i = 0; i < n; i++) out[i] = string(parts[(size_t)i]);
  return n;
}

// ------------------------------------------------------------------------------------
// StringFormat engine
static const char* kindName(const FmtArg& a) {
  switch (a.kind) {
    case FmtArg::I32: return "int (32-bit)";
    case FmtArg::U32: return "uint (32-bit)";
    case FmtArg::I64: return "long (64-bit)";
    case FmtArg::U64: return "ulong (64-bit)";
    case FmtArg::DBL: return "double";
    case FmtArg::STR: return "string";
    case FmtArg::CSTR: return "string literal";
    case FmtArg::DATETIME: return "datetime (64-bit)";
    case FmtArg::BOOL: return "bool";
  }
  return "?";
}
static bool isInt(const FmtArg& a) {
  return a.kind == FmtArg::I32 || a.kind == FmtArg::U32 || a.kind == FmtArg::I64 || a.kind == FmtArg::U64 ||
         a.kind == FmtArg::DATETIME || a.kind == FmtArg::BOOL;
}
static bool is64(const FmtArg& a) { return a.kind == FmtArg::I64 || a.kind == FmtArg::U64 || a.kind == FmtArg::DATETIME; }
static long long sval(const FmtArg& a) {
  switch (a.kind) {
    case FmtArg::U32:
    case FmtArg::U64: return (long long)a.u;
    default: return a.i;
  }
}
static unsigned long long uval(const FmtArg& a, bool wide) {
  unsigned long long v = (a.kind == FmtArg::U32 || a.kind == FmtArg::U64) ? a.u : (unsigned long long)a.i;
  if (!wide) v &= 0xFFFFFFFFULL;
  return v;
}

[[noreturn]] static void fmtFail(const std::string& fmt, int argNo, const std::string& why) {
  ThrowEaFatal("StringFormat", "StringFormat/PrintFormat(\"" + fmt + "\"): argument " + std::to_string(argNo) + ": " + why);
}

std::string FormatImpl(const std::string& fmt, const FmtArg* args, int nargs) {
  std::string out;
  out.reserve(fmt.size() + 32);
  int ai = 0;
  const size_t n = fmt.size();
  for (size_t i = 0; i < n; i++) {
    char c = fmt[i];
    if (c != '%') {
      out.push_back(c);
      continue;
    }
    if (i + 1 < n && fmt[i + 1] == '%') {
      out.push_back('%');
      i++;
      continue;
    }
    size_t start = i;
    i++;
    std::string flags;
    while (i < n && strchr("-+ 0#", fmt[i])) flags.push_back(fmt[i++]);
    int width = -1, prec = -1;
    if (i < n && fmt[i] == '*') {
      if (ai >= nargs) fmtFail(fmt, ai + 1, "missing width argument for '*'");
      if (!isInt(args[ai])) fmtFail(fmt, ai + 1, std::string("width '*' needs an integer, got ") + kindName(args[ai]));
      width = (int)sval(args[ai++]);
      i++;
    } else {
      while (i < n && isdigit((unsigned char)fmt[i])) width = (width < 0 ? 0 : width) * 10 + (fmt[i++] - '0');
    }
    if (i < n && fmt[i] == '.') {
      i++;
      prec = 0;
      if (i < n && fmt[i] == '*') {
        if (ai >= nargs) fmtFail(fmt, ai + 1, "missing precision argument for '*'");
        if (!isInt(args[ai])) fmtFail(fmt, ai + 1, "precision '*' needs an integer");
        prec = (int)sval(args[ai++]);
        i++;
      } else {
        while (i < n && isdigit((unsigned char)fmt[i])) prec = prec * 10 + (fmt[i++] - '0');
      }
    }
    // size
    int size = 0;  // 0 default, 1 = 64-bit, -1 = short
    if (i + 2 < n && fmt.compare(i, 3, "I64") == 0) {
      size = 1;
      i += 3;
    } else if (i + 2 < n && fmt.compare(i, 3, "I32") == 0) {
      i += 3;
    } else if (i + 1 < n && fmt.compare(i, 2, "ll") == 0) {
      size = 1;
      i += 2;
    } else if (i + 1 < n && fmt.compare(i, 2, "hh") == 0) {
      size = -1;
      i += 2;
    } else if (i < n && (fmt[i] == 'l' || fmt[i] == 'h')) {
      size = fmt[i] == 'h' ? -1 : 0;  // 'l' = 32-bit (MSVC/MQL5 convention)
      i++;
    }
    if (i >= n) fmtFail(fmt, ai + 1, "incomplete conversion specification '" + fmt.substr(start) + "'");
    char conv = fmt[i];
    if (!strchr("diouxXcCeEfFgGaAsS", conv))
      fmtFail(fmt, ai + 1, std::string("unsupported conversion '%") + conv + "'");
    if (ai >= nargs) fmtFail(fmt, ai + 1, "not enough arguments for the format string");
    const FmtArg& a = args[ai];
    char spec[64];
    std::string base = "%" + flags;
    if (width >= 0) base += std::to_string(width);
    if (prec >= 0) base += "." + std::to_string(prec);
    char buf[1024];
    switch (conv) {
      case 'd':
      case 'i': {
        if (!isInt(a)) fmtFail(fmt, ai + 1, std::string(kindName(a)) + " passed to integer conversion %" + conv);
        if (is64(a) && size != 1)
          fmtFail(fmt, ai + 1, std::string(kindName(a)) + " needs a 64-bit format (%I64d / %lld), got %" + conv);
        // a 32-bit argument with %I64d is formatted correctly (MQL5 passes typed arguments)
        long long v = sval(a);
        if (size == -1) v = (long long)(short)v;
        snprintf(spec, sizeof spec, "%slld", base.c_str());
        snprintf(buf, sizeof buf, spec, v);
        out += buf;
        break;
      }
      case 'o':
      case 'u':
      case 'x':
      case 'X': {
        if (!isInt(a)) fmtFail(fmt, ai + 1, std::string(kindName(a)) + " passed to integer conversion %" + conv);
        if (is64(a) && size != 1)
          fmtFail(fmt, ai + 1, std::string(kindName(a)) + " needs a 64-bit format (%I64" + conv + "), got %" + conv);
        unsigned long long v = uval(a, is64(a) || size == 1);
        if (size == -1) v &= 0xFFFFULL;
        snprintf(spec, sizeof spec, "%sll%c", base.c_str(), conv);
        snprintf(buf, sizeof buf, spec, v);
        out += buf;
        break;
      }
      case 'c':
      case 'C': {
        if (!isInt(a)) fmtFail(fmt, ai + 1, std::string(kindName(a)) + " passed to %c");
        long long v = sval(a);
        char ch = (v > 0 && v < 256) ? (char)v : '?';
        int w = width > 1 ? width : 1;
        bool left = flags.find('-') != std::string::npos;
        if (!left) out.append((size_t)(w - 1), ' ');
        out.push_back(ch);
        if (left) out.append((size_t)(w - 1), ' ');
        break;
      }
      case 'e':
      case 'E':
      case 'f':
      case 'F':
      case 'g':
      case 'G':
      case 'a':
      case 'A': {
        if (a.kind != FmtArg::DBL)
          fmtFail(fmt, ai + 1, std::string(kindName(a)) + " passed to floating point conversion %" + conv);
        snprintf(spec, sizeof spec, "%s%c", base.c_str(), conv);
        snprintf(buf, sizeof buf, spec, a.d);
        out += buf;
        break;
      }
      case 's':
      case 'S': {
        if (a.kind != FmtArg::STR && a.kind != FmtArg::CSTR)
          fmtFail(fmt, ai + 1, std::string(kindName(a)) + " passed to %s (convert with IntegerToString/DoubleToString)");
        const std::string sv = a.kind == FmtArg::STR ? *a.s : std::string(a.cs);
        std::string t = prec >= 0 && (size_t)prec < sv.size() ? sv.substr(0, (size_t)prec) : sv;
        if (width > 0 && (int)t.size() < width) {
          if (flags.find('-') != std::string::npos)
            t += std::string((size_t)(width - (int)t.size()), ' ');
          else
            t = std::string((size_t)(width - (int)t.size()), ' ') + t;
        }
        out += t;
        break;
      }
    }
    ai++;
  }
  return out;
}

std::string PrintValueString(const FmtArg& a) {
  char buf[64];
  switch (a.kind) {
    case FmtArg::I32:
    case FmtArg::I64: return std::to_string(a.i);
    case FmtArg::U32:
    case FmtArg::U64: return std::to_string(a.u);
    case FmtArg::BOOL: return a.i ? "true" : "false";
    case FmtArg::DATETIME: return TimeToString((datetime)a.i, TIME_DATE | TIME_SECONDS).s;
    case FmtArg::DBL: {
      if (std::isnan(a.d)) return "nan";
      if (std::isinf(a.d)) return a.d > 0 ? "inf" : "-inf";
      snprintf(buf, sizeof buf, "%.16g", a.d);
      std::string s = buf;
      if (s.find_first_of(".e") == std::string::npos) s += ".0";
      return s;
    }
    case FmtArg::STR: return *a.s;
    case FmtArg::CSTR: return a.cs;
  }
  return "";
}

}  // namespace api
}  // namespace mt5sim
