// mt5sim_api.h - MQL5 language/runtime surface emulated in C++ (spec sec 14).
//
// Everything an Expert Advisor may use lives in namespace mt5sim::api (pulled in by the
// translated EA with a using-directive) plus a few global typedefs (uchar, ushort, uint,
// ulong, datetime, color, string).  Only functions/constants that are really implemented
// are declared: any other MQL5 API use is a compile error by construction.
//
// The EA translation unit sees exactly the function set of DESIGN_SPEC sec 14.  A few
// further MQL5 functions are implemented for the simulator's own use and tests; they are
// declared only when MT5SIM_EXTENDED_API is defined (the runtime defines it, the EA does
// not), so an EA that uses them fails to compile.
#pragma once

#include <cfloat>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
#include <xmmintrin.h>

// ------------------------------------------------------------------------------------
// MQL5 basic type names (global, like in MQL5).  `ulong`, `uint`, `ushort` are also
// declared by glibc's <sys/types.h> with identical definitions, which is legal C++.
typedef unsigned char uchar;
typedef unsigned short ushort;
typedef unsigned int uint;
typedef unsigned long ulong;
typedef long long datetime;   // distinct from `long` so that CopyRates(int/datetime) overloads resolve like MQL5
typedef unsigned int color;

namespace mt5sim {

// ------------------------------------------------------------------------------------
// Fatal EA errors (MQL5 "critical runtime error": zero divide, array out of range, ...)
struct EaFatalError {
  char kind[64];
  char msg[1536];
};
[[noreturn]] void ThrowEaFatal(const char* kind, const std::string& detail);

// Function-scope stack maintained by MT5SIM_FN (inserted by the translator into every EA
// function) so that fatal errors can name the EA function that failed.
struct FnFrame {
  const char* name;
  int line;
};
enum { kFnStackMax = 512 };
extern FnFrame g_fnStack[kFnStackMax];
extern int g_fnDepth;
struct FnScope {
  FnScope(const char* n, int line) {
    if (g_fnDepth < kFnStackMax) {
      g_fnStack[g_fnDepth].name = n;
      g_fnStack[g_fnDepth].line = line;
    }
    ++g_fnDepth;
  }
  ~FnScope() { --g_fnDepth; }
  FnScope(const FnScope&) = delete;
  FnScope& operator=(const FnScope&) = delete;
};
std::string FnStackString();
[[noreturn]] void ArrayOutOfRange(long long index, long long size, int line);
void SetLastErr(int code);  // sets the MQL5 _LastError

// ------------------------------------------------------------------------------------
// FP-trap handling: while EA code runs, MXCSR has the invalid-operation and divide-by-zero
// exceptions unmasked (MQL5 "zero divide").  API shims that do FP work mask them again.
extern bool g_trapsActive;
struct ApiGuard {
  unsigned saved;
  bool active;
  ApiGuard() : saved(0), active(g_trapsActive) {
    if (active) {
      saved = _mm_getcsr();
      _mm_setcsr((saved & ~0x3Fu) | 0x1F80u);
    }
  }
  ~ApiGuard() {
    if (active) _mm_setcsr(saved & ~0x3Fu);
  }
  ApiGuard(const ApiGuard&) = delete;
  ApiGuard& operator=(const ApiGuard&) = delete;
};
#define MT5SIM_API_GUARD ::mt5sim::ApiGuard mt5sim_api_guard_

namespace api {

// ------------------------------------------------------------------------------------
// NULL: in MQL5 NULL is usable as 0 and as "NULL string".  The EA translation unit
// redefines the NULL macro to this object (see mt5sim_ea.h).
struct MqlNullT {
  constexpr operator long() const { return 0; }
};
constexpr MqlNullT MqlNull{};

template <class T>
using enable_if_arith_t = typename std::enable_if<std::is_arithmetic<T>::value, int>::type;

// ------------------------------------------------------------------------------------
// string: MQL5 string semantics.  Numbers are NOT implicitly convertible (compile error),
// use IntegerToString/DoubleToString/StringFormat like the spec requires.
class MqlString {
 public:
  std::string s;

  MqlString() {}
  MqlString(const char* p) : s(p ? p : "") {}
  MqlString(MqlNullT) {}
  explicit MqlString(const std::string& x) : s(x) {}
  explicit MqlString(std::string&& x) : s(std::move(x)) {}
  MqlString(const MqlString&) = default;
  MqlString(MqlString&&) noexcept = default;
  template <class T, enable_if_arith_t<T> = 0>
  MqlString(T) = delete;  // numbers are not implicitly convertible to string

  MqlString& operator=(const MqlString&) = default;
  MqlString& operator=(MqlString&&) noexcept = default;
  MqlString& operator=(const char* p) {
    s = p ? p : "";
    return *this;
  }
  MqlString& operator=(MqlNullT) {
    s.clear();
    return *this;
  }
  template <class T, enable_if_arith_t<T> = 0>
  MqlString& operator=(T) = delete;

  MqlString& operator+=(const MqlString& o) {
    s += o.s;
    return *this;
  }
  MqlString& operator+=(const char* p) {
    if (p) s += p;
    return *this;
  }
  template <class T, enable_if_arith_t<T> = 0>
  MqlString& operator+=(T) = delete;

  const char* c_str() const { return s.c_str(); }
  int len() const { return (int)s.size(); }
};

inline MqlString operator+(const MqlString& a, const MqlString& b) {
  MqlString r(a);
  r.s += b.s;
  return r;
}
inline MqlString operator+(MqlString&& a, const MqlString& b) {
  a.s += b.s;
  return std::move(a);
}
inline MqlString operator+(const MqlString& a, const char* b) {
  MqlString r(a);
  if (b) r.s += b;
  return r;
}
inline MqlString operator+(MqlString&& a, const char* b) {
  if (b) a.s += b;
  return std::move(a);
}
inline MqlString operator+(const char* a, const MqlString& b) {
  MqlString r(a);
  r.s += b.s;
  return r;
}
template <class T, enable_if_arith_t<T> = 0>
MqlString operator+(const MqlString&, T) = delete;
template <class T, enable_if_arith_t<T> = 0>
MqlString operator+(T, const MqlString&) = delete;

#define MT5SIM_STRCMP_OPS(OP)                                                                  \
  inline bool operator OP(const MqlString& a, const MqlString& b) { return a.s OP b.s; }       \
  inline bool operator OP(const MqlString& a, const char* b) { return a.s OP std::string(b ? b : ""); } \
  inline bool operator OP(const char* a, const MqlString& b) { return std::string(a ? a : "") OP b.s; }  \
  template <class T, enable_if_arith_t<T> = 0>                                                 \
  bool operator OP(const MqlString&, T) = delete;                                              \
  template <class T, enable_if_arith_t<T> = 0>                                                 \
  bool operator OP(T, const MqlString&) = delete;
MT5SIM_STRCMP_OPS(==)
MT5SIM_STRCMP_OPS(!=)
MT5SIM_STRCMP_OPS(<)
MT5SIM_STRCMP_OPS(>)
MT5SIM_STRCMP_OPS(<=)
MT5SIM_STRCMP_OPS(>=)
#undef MT5SIM_STRCMP_OPS

}  // namespace api
}  // namespace mt5sim

typedef mt5sim::api::MqlString string;

namespace mt5sim {
namespace api {

// ------------------------------------------------------------------------------------
// Array index: captures the source line of the subscript (via __builtin_LINE, which honours
// the #line directives of the translated EA) so that "array out of range" names the line.
struct Idx {
  long long i;
  int line;
  template <class T, typename std::enable_if<std::is_integral<T>::value || std::is_enum<T>::value, int>::type = 0>
  Idx(T v, int l = __builtin_LINE()) : i((long long)v), line(l) {}
};

// ------------------------------------------------------------------------------------
// Dynamic array (MQL5 `TYPE name[];`), bounds checked.
template <class T>
class MqlArray {
  using Store = typename std::conditional<std::is_same<T, bool>::value, unsigned char, T>::type;
  std::vector<Store> v_;

 public:
  typedef T value_type;
  MqlArray() {}
  int size() const { return (int)v_.size(); }
  T* data() { return reinterpret_cast<T*>(v_.data()); }
  const T* data() const { return reinterpret_cast<const T*>(v_.data()); }
  T& operator[](Idx x) {
    if ((unsigned long long)x.i >= (unsigned long long)v_.size()) ArrayOutOfRange(x.i, (long long)v_.size(), x.line);
    return reinterpret_cast<T*>(v_.data())[x.i];
  }
  const T& operator[](Idx x) const {
    if ((unsigned long long)x.i >= (unsigned long long)v_.size()) ArrayOutOfRange(x.i, (long long)v_.size(), x.line);
    return reinterpret_cast<const T*>(v_.data())[x.i];
  }
  int resize(int n, int reserve) {
    if (n < 0) return -1;
    if (reserve > 0 && (size_t)n + (size_t)reserve > v_.capacity()) v_.reserve((size_t)n + (size_t)reserve);
    v_.resize((size_t)n);  // new elements value-initialized (zero)
    return n;
  }
  void free() {
    std::vector<Store>().swap(v_);
  }
};

// Fixed-size array (MQL5 `TYPE name[N]`, also struct members): layout identical to T[N],
// trivially copyable when T is, bounds checked.  The translator emits FixArr<T,N> for every
// fixed array declaration; `TYPE name[A][B]` becomes FixArr<FixArr<TYPE,B>,A>.
template <class T, int N>
struct FixArr {
  T v[N];
  FixArr() = default;
  FixArr(std::initializer_list<T> l) {
    if ((int)l.size() > N) ThrowEaFatal("initialization", "too many initializers for array of size " + std::to_string(N));
    int k = 0;
    for (const T& x : l) v[k++] = x;
    for (; k < N; k++) v[k] = T();
  }
  T& operator[](Idx x) {
    if ((unsigned long long)x.i >= (unsigned long long)N) ArrayOutOfRange(x.i, N, x.line);
    return v[x.i];
  }
  const T& operator[](Idx x) const {
    if ((unsigned long long)x.i >= (unsigned long long)N) ArrayOutOfRange(x.i, N, x.line);
    return v[x.i];
  }
};
// Row of a 2-D array (`TYPE name[][N]` dynamic or `TYPE name[M][N]` fixed)
template <class T, int N>
using Row = FixArr<T, N>;
template <class T>
struct RowTraits {
  static constexpr int cols = 1;
  typedef T scalar;
};
template <class T, int N>
struct RowTraits<FixArr<T, N> > {
  static constexpr int cols = N * RowTraits<T>::cols;
  typedef typename RowTraits<T>::scalar scalar;
};

// Array parameter (MQL5 `TYPE &name[]` / `const TYPE &name[]`): binds to dynamic arrays,
// fixed C arrays and other ArrRefs.  T may be const.
template <class T>
class ArrRef {
 public:
  typedef typename std::remove_const<T>::type U;
  MqlArray<U>* dyn_;
  T* fix_;
  int fixN_;

  ArrRef(MqlArray<U>& a) : dyn_(&a), fix_(nullptr), fixN_(0) {}
  template <class V = T, typename std::enable_if<std::is_const<V>::value, int>::type = 0>
  ArrRef(const MqlArray<U>& a) : dyn_(const_cast<MqlArray<U>*>(&a)), fix_(nullptr), fixN_(0) {}
  template <size_t N>
  ArrRef(U (&a)[N]) : dyn_(nullptr), fix_(a), fixN_((int)N) {}
  template <size_t N, class V = T, typename std::enable_if<std::is_const<V>::value, int>::type = 0>
  ArrRef(const U (&a)[N]) : dyn_(nullptr), fix_(a), fixN_((int)N) {}
  template <int N>
  ArrRef(FixArr<U, N>& a) : dyn_(nullptr), fix_(a.v), fixN_(N) {}
  template <int N, class V = T, typename std::enable_if<std::is_const<V>::value, int>::type = 0>
  ArrRef(const FixArr<U, N>& a) : dyn_(nullptr), fix_(a.v), fixN_(N) {}
  template <class V = T, typename std::enable_if<std::is_const<V>::value, int>::type = 0>
  ArrRef(const ArrRef<U>& o) : dyn_(o.dyn_), fix_(o.fix_), fixN_(o.fixN_) {}
  ArrRef(const ArrRef&) = default;
  ArrRef& operator=(const ArrRef&) = delete;  // MQL5 array parameters cannot be rebound

  bool dynamic() const { return dyn_ != nullptr; }
  int size() const { return dyn_ ? dyn_->size() : fixN_; }
  T* data() const { return dyn_ ? (T*)dyn_->data() : fix_; }
  T& operator[](Idx x) const {
    long long n = size();
    if ((unsigned long long)x.i >= (unsigned long long)n) ArrayOutOfRange(x.i, n, x.line);
    return data()[x.i];
  }
  // resize (dynamic only); fixed arrays: only the same size is accepted
  int resize(int n, int reserve) const {
    static_assert(!std::is_const<T>::value, "cannot resize a const array");
    if (dyn_) return dyn_->resize(n, reserve);
    return n == fixN_ ? n : -1;
  }
};

// ---- array traits: map MqlArray<T>, T[N], ArrRef<T> to ArrRef -------------------------
template <class T>
inline ArrRef<T> to_ref(MqlArray<T>& a) { return ArrRef<T>(a); }
template <class T>
inline ArrRef<const T> to_ref(const MqlArray<T>& a) { return ArrRef<const T>(a); }
template <class T, size_t N>
inline ArrRef<T> to_ref(T (&a)[N]) { return ArrRef<T>(a); }
template <class T, int N>
inline ArrRef<T> to_ref(FixArr<T, N>& a) { return ArrRef<T>(a); }
template <class T, int N>
inline ArrRef<const T> to_ref(const FixArr<T, N>& a) { return ArrRef<const T>(a); }
template <class T>
inline ArrRef<T> to_ref(const ArrRef<T>& a) { return a; }

template <class A>
struct is_mql_array : std::false_type {};
template <class T>
struct is_mql_array<MqlArray<T> > : std::true_type {};
template <class T, size_t N>
struct is_mql_array<T[N]> : std::true_type {};
template <class T>
struct is_mql_array<ArrRef<T> > : std::true_type {};
template <class T, int N>
struct is_mql_array<FixArr<T, N> > : std::true_type {};
template <class A>
using arr_elem_t = typename std::remove_const<typename std::remove_reference<decltype(to_ref(std::declval<A&>())[0])>::type>::type;
template <class A>
using enable_if_array_t = typename std::enable_if<is_mql_array<typename std::remove_cv<A>::type>::value, int>::type;

// ------------------------------------------------------------------------------------
// Constants
enum ENUM_TIMEFRAMES {
  PERIOD_CURRENT = 0, PERIOD_M1 = 1, PERIOD_M2 = 2, PERIOD_M3 = 3, PERIOD_M4 = 4, PERIOD_M5 = 5,
  PERIOD_M6 = 6, PERIOD_M10 = 10, PERIOD_M12 = 12, PERIOD_M15 = 15, PERIOD_M20 = 20, PERIOD_M30 = 30,
  PERIOD_H1 = 16385, PERIOD_H2 = 16386, PERIOD_H3 = 16387, PERIOD_H4 = 16388, PERIOD_H6 = 16390,
  PERIOD_H8 = 16392, PERIOD_H12 = 16396, PERIOD_D1 = 16408, PERIOD_W1 = 32769, PERIOD_MN1 = 49153
};
enum ENUM_DAY_OF_WEEK { SUNDAY = 0, MONDAY = 1, TUESDAY = 2, WEDNESDAY = 3, THURSDAY = 4, FRIDAY = 5, SATURDAY = 6 };
enum ENUM_INIT_RETCODE { INIT_SUCCEEDED = 0, INIT_FAILED = 1, INIT_PARAMETERS_INCORRECT = 32767, INIT_AGENT_NOT_SUITABLE = 32766 };

static const int REASON_PROGRAM = 0;
static const int REASON_REMOVE = 1;
static const int REASON_RECOMPILE = 2;
static const int REASON_CHARTCHANGE = 3;
static const int REASON_CHARTCLOSE = 4;
static const int REASON_PARAMETERS = 5;
static const int REASON_ACCOUNT = 6;
static const int REASON_TEMPLATE = 7;
static const int REASON_INITFAILED = 8;
static const int REASON_CLOSE = 9;

enum ENUM_MQL_INFO_INTEGER {
  MQL_PROGRAM_TYPE = 2, MQL_DLLS_ALLOWED = 3, MQL_TRADE_ALLOWED = 4, MQL_DEBUG = 5, MQL_TESTER = 6,
  MQL_OPTIMIZATION = 7, MQL_VISUAL_MODE = 8, MQL_PROFILER = 10, MQL_FRAME_MODE = 12, MQL_SIGNALS_ALLOWED = 14,
  MQL_FORWARD = 16
};
enum ENUM_TERMINAL_INFO_INTEGER {
  TERMINAL_BUILD = 5, TERMINAL_CONNECTED = 6, TERMINAL_DLLS_ALLOWED = 7, TERMINAL_TRADE_ALLOWED = 8,
  TERMINAL_MAXBARS = 11
};
enum ENUM_ACCOUNT_INFO_INTEGER {
  ACCOUNT_LOGIN = 0, ACCOUNT_TRADE_MODE = 32, ACCOUNT_LEVERAGE = 35, ACCOUNT_LIMIT_ORDERS = 47,
  ACCOUNT_MARGIN_SO_MODE = 44, ACCOUNT_TRADE_ALLOWED = 33, ACCOUNT_TRADE_EXPERT = 34,
  ACCOUNT_MARGIN_MODE = 54, ACCOUNT_CURRENCY_DIGITS = 55, ACCOUNT_FIFO_CLOSE = 56
};
enum ENUM_ACCOUNT_INFO_DOUBLE {
  ACCOUNT_BALANCE = 37, ACCOUNT_CREDIT = 38, ACCOUNT_PROFIT = 39, ACCOUNT_EQUITY = 40, ACCOUNT_MARGIN = 41,
  ACCOUNT_MARGIN_FREE = 42, ACCOUNT_MARGIN_LEVEL = 43, ACCOUNT_MARGIN_SO_CALL = 45, ACCOUNT_MARGIN_SO_SO = 46
};
enum ENUM_ACCOUNT_INFO_STRING { ACCOUNT_NAME = 1, ACCOUNT_SERVER = 3, ACCOUNT_CURRENCY = 36, ACCOUNT_COMPANY = 2 };
enum ENUM_ACCOUNT_MARGIN_MODE {
  ACCOUNT_MARGIN_MODE_RETAIL_NETTING = 0, ACCOUNT_MARGIN_MODE_EXCHANGE = 1, ACCOUNT_MARGIN_MODE_RETAIL_HEDGING = 2
};
enum ENUM_ACCOUNT_TRADE_MODE { ACCOUNT_TRADE_MODE_DEMO = 0, ACCOUNT_TRADE_MODE_CONTEST = 1, ACCOUNT_TRADE_MODE_REAL = 2 };

enum ENUM_SYMBOL_INFO_DOUBLE {
  SYMBOL_BID = 1, SYMBOL_BIDHIGH = 2, SYMBOL_BIDLOW = 3, SYMBOL_ASK = 4, SYMBOL_ASKHIGH = 5, SYMBOL_ASKLOW = 6,
  SYMBOL_LAST = 7, SYMBOL_POINT = 16, SYMBOL_TRADE_TICK_VALUE = 26, SYMBOL_TRADE_TICK_VALUE_PROFIT = 53,
  SYMBOL_TRADE_TICK_VALUE_LOSS = 54, SYMBOL_TRADE_TICK_SIZE = 27, SYMBOL_TRADE_CONTRACT_SIZE = 28,
  SYMBOL_VOLUME_MIN = 34, SYMBOL_VOLUME_MAX = 35, SYMBOL_VOLUME_STEP = 36, SYMBOL_VOLUME_LIMIT = 55,
  SYMBOL_SWAP_LONG = 38, SYMBOL_SWAP_SHORT = 39, SYMBOL_MARGIN_INITIAL = 42, SYMBOL_MARGIN_MAINTENANCE = 43
};
enum ENUM_SYMBOL_INFO_INTEGER {
  SYMBOL_SELECT = 0, SYMBOL_VISIBLE = 76, SYMBOL_DIGITS = 17, SYMBOL_SPREAD_FLOAT = 41, SYMBOL_SPREAD = 18,
  SYMBOL_TRADE_CALC_MODE = 29, SYMBOL_TRADE_MODE = 30, SYMBOL_TRADE_STOPS_LEVEL = 31,
  SYMBOL_TRADE_FREEZE_LEVEL = 32, SYMBOL_TRADE_EXEMODE = 33, SYMBOL_SWAP_MODE = 37,
  SYMBOL_SWAP_ROLLOVER3DAYS = 40, SYMBOL_EXPIRATION_MODE = 49, SYMBOL_FILLING_MODE = 50,
  SYMBOL_ORDER_MODE = 71, SYMBOL_TIME = 15
};
enum ENUM_SYMBOL_INFO_STRING {
  SYMBOL_CURRENCY_BASE = 22, SYMBOL_CURRENCY_PROFIT = 23, SYMBOL_CURRENCY_MARGIN = 24, SYMBOL_DESCRIPTION = 20,
  SYMBOL_PATH = 21
};
enum ENUM_SYMBOL_TRADE_MODE {
  SYMBOL_TRADE_MODE_DISABLED = 0, SYMBOL_TRADE_MODE_LONGONLY = 1, SYMBOL_TRADE_MODE_SHORTONLY = 2,
  SYMBOL_TRADE_MODE_CLOSEONLY = 3, SYMBOL_TRADE_MODE_FULL = 4
};
enum ENUM_SYMBOL_TRADE_EXECUTION {
  SYMBOL_TRADE_EXECUTION_REQUEST = 0, SYMBOL_TRADE_EXECUTION_INSTANT = 1, SYMBOL_TRADE_EXECUTION_MARKET = 2,
  SYMBOL_TRADE_EXECUTION_EXCHANGE = 3
};
static const int SYMBOL_FILLING_FOK = 1;
static const int SYMBOL_FILLING_IOC = 2;
static const int SYMBOL_FILLING_BOC = 4;

enum ENUM_ORDER_TYPE {
  ORDER_TYPE_BUY = 0, ORDER_TYPE_SELL = 1, ORDER_TYPE_BUY_LIMIT = 2, ORDER_TYPE_SELL_LIMIT = 3,
  ORDER_TYPE_BUY_STOP = 4, ORDER_TYPE_SELL_STOP = 5, ORDER_TYPE_BUY_STOP_LIMIT = 6,
  ORDER_TYPE_SELL_STOP_LIMIT = 7, ORDER_TYPE_CLOSE_BY = 8
};
enum ENUM_ORDER_TYPE_FILLING { ORDER_FILLING_FOK = 0, ORDER_FILLING_IOC = 1, ORDER_FILLING_RETURN = 2, ORDER_FILLING_BOC = 3 };
enum ENUM_ORDER_TYPE_TIME { ORDER_TIME_GTC = 0, ORDER_TIME_DAY = 1, ORDER_TIME_SPECIFIED = 2, ORDER_TIME_SPECIFIED_DAY = 3 };
enum ENUM_ORDER_STATE {
  ORDER_STATE_STARTED = 0, ORDER_STATE_PLACED = 1, ORDER_STATE_CANCELED = 2, ORDER_STATE_PARTIAL = 3,
  ORDER_STATE_FILLED = 4, ORDER_STATE_REJECTED = 5, ORDER_STATE_EXPIRED = 6
};
enum ENUM_ORDER_REASON {
  ORDER_REASON_CLIENT = 0, ORDER_REASON_MOBILE = 1, ORDER_REASON_WEB = 2, ORDER_REASON_EXPERT = 3,
  ORDER_REASON_SL = 4, ORDER_REASON_TP = 5, ORDER_REASON_SO = 6
};
enum ENUM_ORDER_PROPERTY_INTEGER {
  ORDER_TICKET = 1, ORDER_TIME_SETUP = 2, ORDER_TYPE = 3, ORDER_STATE = 4, ORDER_TIME_EXPIRATION = 5,
  ORDER_TIME_DONE = 6, ORDER_TIME_SETUP_MSC = 7, ORDER_TIME_DONE_MSC = 8, ORDER_TYPE_FILLING = 9,
  ORDER_TYPE_TIME = 10, ORDER_MAGIC = 11, ORDER_REASON = 12, ORDER_POSITION_ID = 13, ORDER_POSITION_BY_ID = 14
};
enum ENUM_ORDER_PROPERTY_DOUBLE {
  ORDER_VOLUME_INITIAL = 1, ORDER_VOLUME_CURRENT = 2, ORDER_PRICE_OPEN = 3, ORDER_SL = 4, ORDER_TP = 5,
  ORDER_PRICE_CURRENT = 6, ORDER_PRICE_STOPLIMIT = 7
};
enum ENUM_ORDER_PROPERTY_STRING { ORDER_SYMBOL = 1, ORDER_COMMENT = 2, ORDER_EXTERNAL_ID = 3 };

enum ENUM_POSITION_TYPE { POSITION_TYPE_BUY = 0, POSITION_TYPE_SELL = 1 };
enum ENUM_POSITION_REASON { POSITION_REASON_CLIENT = 0, POSITION_REASON_MOBILE = 1, POSITION_REASON_WEB = 2, POSITION_REASON_EXPERT = 3 };
enum ENUM_POSITION_PROPERTY_INTEGER {
  POSITION_TICKET = 1, POSITION_TIME = 2, POSITION_TIME_MSC = 3, POSITION_TIME_UPDATE = 4,
  POSITION_TIME_UPDATE_MSC = 5, POSITION_TYPE = 6, POSITION_MAGIC = 7, POSITION_IDENTIFIER = 8, POSITION_REASON = 9
};
enum ENUM_POSITION_PROPERTY_DOUBLE {
  POSITION_VOLUME = 1, POSITION_PRICE_OPEN = 2, POSITION_SL = 3, POSITION_TP = 4, POSITION_PRICE_CURRENT = 5,
  POSITION_SWAP = 6, POSITION_PROFIT = 7
};
enum ENUM_POSITION_PROPERTY_STRING { POSITION_SYMBOL = 1, POSITION_COMMENT = 2, POSITION_EXTERNAL_ID = 3 };

enum ENUM_DEAL_TYPE {
  DEAL_TYPE_BUY = 0, DEAL_TYPE_SELL = 1, DEAL_TYPE_BALANCE = 2, DEAL_TYPE_CREDIT = 3, DEAL_TYPE_CHARGE = 4,
  DEAL_TYPE_CORRECTION = 5, DEAL_TYPE_BONUS = 6, DEAL_TYPE_COMMISSION = 7
};
enum ENUM_DEAL_ENTRY { DEAL_ENTRY_IN = 0, DEAL_ENTRY_OUT = 1, DEAL_ENTRY_INOUT = 2, DEAL_ENTRY_OUT_BY = 3 };
enum ENUM_DEAL_REASON {
  DEAL_REASON_CLIENT = 0, DEAL_REASON_MOBILE = 1, DEAL_REASON_WEB = 2, DEAL_REASON_EXPERT = 3, DEAL_REASON_SL = 4,
  DEAL_REASON_TP = 5, DEAL_REASON_SO = 6, DEAL_REASON_ROLLOVER = 7, DEAL_REASON_VMARGIN = 8, DEAL_REASON_SPLIT = 9
};
enum ENUM_DEAL_PROPERTY_INTEGER {
  DEAL_TICKET = 1, DEAL_ORDER = 2, DEAL_TIME = 3, DEAL_TIME_MSC = 4, DEAL_TYPE = 5, DEAL_ENTRY = 6,
  DEAL_MAGIC = 7, DEAL_REASON = 8, DEAL_POSITION_ID = 9
};
enum ENUM_DEAL_PROPERTY_DOUBLE {
  DEAL_VOLUME = 1, DEAL_PRICE = 2, DEAL_COMMISSION = 3, DEAL_SWAP = 4, DEAL_PROFIT = 5, DEAL_FEE = 6,
  DEAL_SL = 7, DEAL_TP = 8
};
enum ENUM_DEAL_PROPERTY_STRING { DEAL_SYMBOL = 1, DEAL_COMMENT = 2, DEAL_EXTERNAL_ID = 3 };

enum ENUM_TRADE_REQUEST_ACTIONS {
  TRADE_ACTION_DEAL = 1, TRADE_ACTION_PENDING = 5, TRADE_ACTION_SLTP = 6, TRADE_ACTION_MODIFY = 7,
  TRADE_ACTION_REMOVE = 8, TRADE_ACTION_CLOSE_BY = 10
};

static const uint TRADE_RETCODE_REQUOTE = 10004;
static const uint TRADE_RETCODE_REJECT = 10006;
static const uint TRADE_RETCODE_CANCEL = 10007;
static const uint TRADE_RETCODE_PLACED = 10008;
static const uint TRADE_RETCODE_DONE = 10009;
static const uint TRADE_RETCODE_DONE_PARTIAL = 10010;
static const uint TRADE_RETCODE_ERROR = 10011;
static const uint TRADE_RETCODE_TIMEOUT = 10012;
static const uint TRADE_RETCODE_INVALID = 10013;
static const uint TRADE_RETCODE_INVALID_VOLUME = 10014;
static const uint TRADE_RETCODE_INVALID_PRICE = 10015;
static const uint TRADE_RETCODE_INVALID_STOPS = 10016;
static const uint TRADE_RETCODE_TRADE_DISABLED = 10017;
static const uint TRADE_RETCODE_MARKET_CLOSED = 10018;
static const uint TRADE_RETCODE_NO_MONEY = 10019;
static const uint TRADE_RETCODE_PRICE_CHANGED = 10020;
static const uint TRADE_RETCODE_PRICE_OFF = 10021;
static const uint TRADE_RETCODE_INVALID_EXPIRATION = 10022;
static const uint TRADE_RETCODE_ORDER_CHANGED = 10023;
static const uint TRADE_RETCODE_TOO_MANY_REQUESTS = 10024;
static const uint TRADE_RETCODE_NO_CHANGES = 10025;
static const uint TRADE_RETCODE_SERVER_DISABLES_AT = 10026;
static const uint TRADE_RETCODE_CLIENT_DISABLES_AT = 10027;
static const uint TRADE_RETCODE_LOCKED = 10028;
static const uint TRADE_RETCODE_FROZEN = 10029;
static const uint TRADE_RETCODE_INVALID_FILL = 10030;
static const uint TRADE_RETCODE_CONNECTION = 10031;
static const uint TRADE_RETCODE_ONLY_REAL = 10032;
static const uint TRADE_RETCODE_LIMIT_ORDERS = 10033;
static const uint TRADE_RETCODE_LIMIT_VOLUME = 10034;
static const uint TRADE_RETCODE_INVALID_ORDER = 10035;
static const uint TRADE_RETCODE_POSITION_CLOSED = 10036;
static const uint TRADE_RETCODE_INVALID_CLOSE_VOLUME = 10038;
static const uint TRADE_RETCODE_CLOSE_ORDER_EXIST = 10039;
static const uint TRADE_RETCODE_LIMIT_POSITIONS = 10040;
static const uint TRADE_RETCODE_REJECT_CANCEL = 10041;
static const uint TRADE_RETCODE_LONG_ONLY = 10042;
static const uint TRADE_RETCODE_SHORT_ONLY = 10043;
static const uint TRADE_RETCODE_CLOSE_ONLY = 10044;
static const uint TRADE_RETCODE_FIFO_CLOSE = 10045;

enum ENUM_STATISTICS {
  STAT_INITIAL_DEPOSIT = 0, STAT_WITHDRAWAL = 1, STAT_PROFIT = 2, STAT_GROSS_PROFIT = 3, STAT_GROSS_LOSS = 4,
  STAT_MAX_PROFITTRADE = 5, STAT_MAX_LOSSTRADE = 6, STAT_CONPROFITMAX = 7, STAT_CONPROFITMAX_TRADES = 8,
  STAT_MAX_CONWINS = 9, STAT_MAX_CONPROFIT_TRADES = 10, STAT_CONLOSSMAX = 11, STAT_CONLOSSMAX_TRADES = 12,
  STAT_MAX_CONLOSSES = 13, STAT_MAX_CONLOSS_TRADES = 14, STAT_BALANCEMIN = 15, STAT_BALANCE_DD = 16,
  STAT_BALANCEDD_PERCENT = 17, STAT_BALANCE_DDREL_PERCENT = 18, STAT_BALANCE_DD_RELATIVE = 19,
  STAT_EQUITYMIN = 20, STAT_EQUITY_DD = 21, STAT_EQUITYDD_PERCENT = 22, STAT_EQUITY_DDREL_PERCENT = 23,
  STAT_EQUITY_DD_RELATIVE = 24, STAT_EXPECTED_PAYOFF = 25, STAT_PROFIT_FACTOR = 26, STAT_RECOVERY_FACTOR = 27,
  STAT_SHARPE_RATIO = 28, STAT_MIN_MARGINLEVEL = 29, STAT_CUSTOM_ONTESTER = 30, STAT_DEALS = 31, STAT_TRADES = 32,
  STAT_PROFIT_TRADES = 33, STAT_LOSS_TRADES = 34, STAT_SHORT_TRADES = 35, STAT_LONG_TRADES = 36,
  STAT_PROFIT_SHORTTRADES = 37, STAT_PROFIT_LONGTRADES = 38
};

static const uint COPY_TICKS_INFO = 1;
static const uint COPY_TICKS_TRADE = 2;
static const uint COPY_TICKS_ALL = 0xFFFFFFFFu;  // -1 in MQL5
static const uint TICK_FLAG_BID = 2;
static const uint TICK_FLAG_ASK = 4;
static const uint TICK_FLAG_LAST = 8;
static const uint TICK_FLAG_VOLUME = 16;
static const uint TICK_FLAG_BUY = 32;
static const uint TICK_FLAG_SELL = 64;

static const int TIME_DATE = 1;
static const int TIME_MINUTES = 2;
static const int TIME_SECONDS = 4;

static const uint CP_ACP = 0;
static const uint CP_OEMCP = 1;
static const uint CP_UTF8 = 65001;

static const int FILE_READ = 1;
static const int FILE_WRITE = 2;
static const int FILE_BIN = 4;
static const int FILE_CSV = 8;
static const int FILE_TXT = 16;
static const int FILE_ANSI = 32;
static const int FILE_UNICODE = 64;
static const int FILE_SHARE_READ = 128;
static const int FILE_SHARE_WRITE = 256;
static const int FILE_REWRITE = 512;
static const int FILE_COMMON = 4096;
static const int INVALID_HANDLE = -1;
// SEEK_SET/SEEK_CUR/SEEK_END: the C macros have the MQL5 values 0/1/2.

static const int WHOLE_ARRAY = -1;
static const int WRONG_VALUE = -1;
static const double EMPTY_VALUE = DBL_MAX;
static const int USHORT_MAX_ = 65535;
static const int CHARTS_MAX = 100;

// error codes (GetLastError)
static const int ERR_SUCCESS = 0;
static const int ERR_INTERNAL_ERROR = 4001;
static const int ERR_WRONG_INTERNAL_PARAMETER = 4002;
static const int ERR_INVALID_PARAMETER = 4003;
static const int ERR_NOT_ENOUGH_MEMORY = 4004;
static const int ERR_STRUCT_WITHOBJECTS_ORCLASS = 4005;
static const int ERR_INVALID_ARRAY = 4006;
static const int ERR_ARRAY_RESIZE_ERROR = 4007;
static const int ERR_STRING_RESIZE_ERROR = 4008;
static const int ERR_NOTINITIALIZED_STRING = 4009;
static const int ERR_INVALID_DATETIME = 4010;
static const int ERR_ARRAY_BAD_SIZE = 4011;
static const int ERR_SMALL_ARRAY = 4012;
static const int ERR_STRING_SMALL_LEN = 4013;
static const int ERR_FUNCTION_NOT_ALLOWED = 4014;
static const int ERR_TOO_MANY_TIMERS = 4019;
static const int ERR_MARKET_UNKNOWN_SYMBOL = 4301;
static const int ERR_MARKET_NOT_SELECTED = 4302;
static const int ERR_MARKET_WRONG_PROPERTY = 4303;
static const int ERR_MARKET_LASTTIME_UNKNOWN = 4304;
static const int ERR_HISTORY_NOT_FOUND = 4401;
static const int ERR_HISTORY_WRONG_PROPERTY = 4402;
static const int ERR_HISTORY_TIMEOUT = 4403;
static const int ERR_HISTORY_BARS_LIMIT = 4404;
static const int ERR_HISTORY_LOAD_ERRORS = 4405;
static const int ERR_HISTORY_SMALL_BUFFER = 4407;
static const int ERR_TRADE_POSITION_NOT_FOUND = 4753;
static const int ERR_TRADE_ORDER_NOT_FOUND = 4754;
static const int ERR_TRADE_DEAL_NOT_FOUND = 4755;
static const int ERR_TRADE_SEND_FAILED = 4756;
static const int ERR_TRADE_CALC_FAILED = 4758;
static const int ERR_TOO_MANY_FILES = 5001;
static const int ERR_WRONG_FILENAME = 5002;
static const int ERR_TOO_LONG_FILENAME = 5003;
static const int ERR_CANNOT_OPEN_FILE = 5004;
static const int ERR_FILE_CACHEBUFFER_ERROR = 5005;
static const int ERR_CANNOT_DELETE_FILE = 5006;
static const int ERR_INVALID_FILEHANDLE = 5007;
static const int ERR_WRONG_FILEHANDLE = 5008;
static const int ERR_FILE_NOTTOWRITE = 5009;
static const int ERR_FILE_NOTTOREAD = 5010;
static const int ERR_FILE_NOTBIN = 5011;
static const int ERR_FILE_NOTTXT = 5012;
static const int ERR_FILE_NOTTXTORCSV = 5013;
static const int ERR_FILE_NOTCSV = 5014;
static const int ERR_FILE_READERROR = 5015;
static const int ERR_FILE_BINSTRINGSIZE = 5016;
static const int ERR_INCOMPATIBLE_FILE = 5017;
static const int ERR_FILE_IS_DIRECTORY = 5018;
static const int ERR_FILE_NOT_EXIST = 5019;
static const int ERR_FILE_CANNOT_REWRITE = 5020;
static const int ERR_WRONG_DIRECTORYNAME = 5021;
static const int ERR_DIRECTORY_NOT_EXIST = 5022;
static const int ERR_FILE_ISNOT_DIRECTORY = 5023;
static const int ERR_CANNOT_DELETE_DIRECTORY = 5024;
static const int ERR_CANNOT_CLEAN_DIRECTORY = 5025;
static const int ERR_FILE_WRITEERROR = 5026;
static const int ERR_FILE_ENDOFFILE = 5027;
static const int ERR_USER_ERROR_FIRST = 65536;

// ------------------------------------------------------------------------------------
// Structures
struct MqlDateTime {
  int year;
  int mon;
  int day;
  int hour;
  int min;
  int sec;
  int day_of_week;
  int day_of_year;
};
struct MqlTick {
  datetime time;
  double bid;
  double ask;
  double last;
  ulong volume;
  long time_msc;
  uint flags;
  double volume_real;
};
struct MqlRates {
  datetime time;
  double open;
  double high;
  double low;
  double close;
  long tick_volume;
  int spread;
  long real_volume;
};
struct MqlTradeRequest {
  ENUM_TRADE_REQUEST_ACTIONS action;
  ulong magic;
  ulong order;
  string symbol;
  double volume;
  double price;
  double stoplimit;
  double sl;
  double tp;
  ulong deviation;
  ENUM_ORDER_TYPE type;
  ENUM_ORDER_TYPE_FILLING type_filling;
  ENUM_ORDER_TYPE_TIME type_time;
  datetime expiration;
  string comment;
  ulong position;
  ulong position_by;
  MqlTradeRequest()
      : action((ENUM_TRADE_REQUEST_ACTIONS)0), magic(0), order(0), volume(0), price(0), stoplimit(0), sl(0), tp(0),
        deviation(0), type(ORDER_TYPE_BUY), type_filling(ORDER_FILLING_FOK), type_time(ORDER_TIME_GTC),
        expiration(0), position(0), position_by(0) {}
};
struct MqlTradeResult {
  uint retcode;
  ulong deal;
  ulong order;
  double volume;
  double price;
  double bid;
  double ask;
  string comment;
  uint request_id;
  int retcode_external;
  MqlTradeResult()
      : retcode(0), deal(0), order(0), volume(0), price(0), bid(0), ask(0), request_id(0), retcode_external(0) {}
};

// ------------------------------------------------------------------------------------
// Common functions
int GetLastError();
void ResetLastError();
#ifdef MT5SIM_EXTENDED_API
void SetUserError(ushort user_error);
#endif  // MT5SIM_EXTENDED_API
bool IsStopped();
int MQLInfoInteger(ENUM_MQL_INFO_INTEGER property_id);
int TerminalInfoInteger(ENUM_TERMINAL_INFO_INTEGER property_id);
long AccountInfoInteger(ENUM_ACCOUNT_INFO_INTEGER property_id);
double AccountInfoDouble(ENUM_ACCOUNT_INFO_DOUBLE property_id);
string AccountInfoString(ENUM_ACCOUNT_INFO_STRING property_id);
bool EventSetTimer(int seconds);
void EventKillTimer();
double TesterStatistics(ENUM_STATISTICS statistic_id);
#ifdef MT5SIM_EXTENDED_API
void Sleep(int milliseconds);
#endif  // MT5SIM_EXTENDED_API

// ---- time
datetime TimeCurrent();
#ifdef MT5SIM_EXTENDED_API
datetime TimeCurrent(MqlDateTime& dt_struct);
#endif  // MT5SIM_EXTENDED_API
datetime TimeTradeServer();
#ifdef MT5SIM_EXTENDED_API
datetime TimeTradeServer(MqlDateTime& dt_struct);
#endif  // MT5SIM_EXTENDED_API
datetime TimeLocal();
#ifdef MT5SIM_EXTENDED_API
datetime TimeLocal(MqlDateTime& dt_struct);
datetime TimeGMT();
#endif  // MT5SIM_EXTENDED_API
bool TimeToStruct(datetime value, MqlDateTime& dt_struct);
datetime StructToTime(const MqlDateTime& dt_struct);
string TimeToString(datetime value, int mode = TIME_DATE | TIME_MINUTES);
#ifdef MT5SIM_EXTENDED_API
datetime StringToTime(const string& value);
#endif  // MT5SIM_EXTENDED_API
uint GetTickCount();
ulong GetTickCount64();
ulong GetMicrosecondCount();

// ---- strings & conversion
string IntegerToString(long number, int str_len = 0, ushort fill_symbol = ' ');
string DoubleToString(double value, int digits = 8);
double StringToDouble(const string& value);
long StringToInteger(const string& value);
int StringLen(const string& string_value);
string StringSubstr(const string& string_value, int start_pos, int length = -1);
int StringFind(const string& string_value, const string& match_substring, int start_pos = 0);
int StringReplace(string& str, const string& find, const string& replacement);
bool StringToUpper(string& string_var);
bool StringToLower(string& string_var);
ushort StringGetCharacter(const string& string_value, int pos);
bool StringSetCharacter(string& string_var, int pos, ushort character);
string ShortToString(ushort symbol_code);
#ifdef MT5SIM_EXTENDED_API
string CharToString(uchar char_code);
int StringTrimLeft(string& string_var);
int StringTrimRight(string& string_var);
bool StringInit(string& string_var, int new_len = 0, ushort character = 0);
int StringCompare(const string& string1, const string& string2, bool case_sensitive = true);
#endif  // MT5SIM_EXTENDED_API

#ifdef MT5SIM_EXTENDED_API
// StringSplit(string, separator, result[])
int StringSplit_impl(const string& s, ushort sep, ArrRef<string> out);
template <class A, enable_if_array_t<A> = 0>
int StringSplit(const string& string_value, ushort separator, A& result) {
  static_assert(std::is_same<arr_elem_t<A>, string>::value, "StringSplit: result must be a string array");
  return StringSplit_impl(string_value, separator, to_ref(result));
}
#endif  // MT5SIM_EXTENDED_API

std::string EncodeString(const string& s, uint codepage);           // MQL string -> bytes
string DecodeBytes(const unsigned char* p, int n, uint codepage);  // bytes -> MQL string
template <class A, enable_if_array_t<A> = 0>
int StringToCharArray(const string& text_string, A& array, int start = 0, int count = -1, uint codepage = CP_ACP) {
  typedef arr_elem_t<A> E;
  static_assert(std::is_same<E, uchar>::value || std::is_same<E, char>::value,
                "StringToCharArray: array must be uchar[] (or char[])");
  MT5SIM_API_GUARD;
  auto r = to_ref(array);
  std::string bytes = EncodeString(text_string, codepage);
  int len = (int)bytes.size();
  // count=-1: whole string INCLUDING the terminating zero (MQL5 semantics)
  int n = (count < 0 || count > len + 1) ? len + 1 : count;
  if (start < 0) return 0;
  if (r.dynamic()) {
    if (r.size() < start + n) r.dyn_->resize(start + n, 0);  // grow only
  } else {
    if (start >= r.size()) return 0;
    if (start + n > r.size()) n = r.size() - start;
  }
  E* p = r.data();
  for (int i = 0; i < n; i++) p[start + i] = i < len ? (E)bytes[(size_t)i] : (E)0;
  return n;
}
template <class A, enable_if_array_t<A> = 0>
string CharArrayToString(const A& array, int start = 0, int count = -1, uint codepage = CP_ACP) {
  typedef arr_elem_t<A> E;
  static_assert(std::is_same<E, uchar>::value || std::is_same<E, char>::value,
                "CharArrayToString: array must be uchar[] (or char[])");
  MT5SIM_API_GUARD;
  auto r = to_ref(array);
  int sz = r.size();
  if (start < 0 || start >= sz) return string();
  int end = (count < 0 || start + count > sz) ? sz : start + count;
  const E* p = r.data();
  int n = 0;
  while (start + n < end && p[start + n] != 0) n++;
  return DecodeBytes(reinterpret_cast<const unsigned char*>(p + start), n, codepage);
}

// ---- StringFormat / Print / Comment
struct FmtArg {
  enum Kind { I32, U32, I64, U64, DBL, STR, CSTR, DATETIME, BOOL } kind;
  long long i;
  unsigned long long u;
  double d;
  const std::string* s;
  const char* cs;
};
inline FmtArg MakeFmtArg(bool v) { FmtArg a{FmtArg::BOOL, v ? 1 : 0, 0, 0, nullptr, nullptr}; return a; }
inline FmtArg MakeFmtArg(char v) { FmtArg a{FmtArg::I32, v, 0, 0, nullptr, nullptr}; return a; }
inline FmtArg MakeFmtArg(signed char v) { FmtArg a{FmtArg::I32, v, 0, 0, nullptr, nullptr}; return a; }
inline FmtArg MakeFmtArg(unsigned char v) { FmtArg a{FmtArg::I32, v, 0, 0, nullptr, nullptr}; return a; }
inline FmtArg MakeFmtArg(short v) { FmtArg a{FmtArg::I32, v, 0, 0, nullptr, nullptr}; return a; }
inline FmtArg MakeFmtArg(unsigned short v) { FmtArg a{FmtArg::I32, v, 0, 0, nullptr, nullptr}; return a; }
inline FmtArg MakeFmtArg(int v) { FmtArg a{FmtArg::I32, v, 0, 0, nullptr, nullptr}; return a; }
inline FmtArg MakeFmtArg(unsigned int v) { FmtArg a{FmtArg::U32, 0, v, 0, nullptr, nullptr}; return a; }
inline FmtArg MakeFmtArg(long v) { FmtArg a{FmtArg::I64, v, 0, 0, nullptr, nullptr}; return a; }
inline FmtArg MakeFmtArg(unsigned long v) { FmtArg a{FmtArg::U64, 0, v, 0, nullptr, nullptr}; return a; }
inline FmtArg MakeFmtArg(long long v) { FmtArg a{FmtArg::DATETIME, v, 0, 0, nullptr, nullptr}; return a; }
inline FmtArg MakeFmtArg(unsigned long long v) { FmtArg a{FmtArg::U64, 0, v, 0, nullptr, nullptr}; return a; }
inline FmtArg MakeFmtArg(float v) { FmtArg a{FmtArg::DBL, 0, 0, v, nullptr, nullptr}; return a; }
inline FmtArg MakeFmtArg(double v) { FmtArg a{FmtArg::DBL, 0, 0, v, nullptr, nullptr}; return a; }
inline FmtArg MakeFmtArg(const MqlString& v) { FmtArg a{FmtArg::STR, 0, 0, 0, &v.s, nullptr}; return a; }
inline FmtArg MakeFmtArg(const char* v) { FmtArg a{FmtArg::CSTR, 0, 0, 0, nullptr, v ? v : ""}; return a; }
inline FmtArg MakeFmtArg(MqlNullT) { FmtArg a{FmtArg::CSTR, 0, 0, 0, nullptr, ""}; return a; }
template <class E, typename std::enable_if<std::is_enum<E>::value, int>::type = 0>
inline FmtArg MakeFmtArg(E v) { FmtArg a{FmtArg::I32, (long long)v, 0, 0, nullptr, nullptr}; return a; }

std::string FormatImpl(const std::string& fmt, const FmtArg* args, int nargs);
std::string PrintValueString(const FmtArg& a);
void PrintImpl(const std::string& line);
void CommentImpl(const std::string& text);

// MetaEditor rejects StringFormat/PrintFormat with only the format string ("wrong parameters count"):
// at least one argument after the format string is required (use a plain string otherwise)
template <class... A>
string StringFormat(const string& format, const A&... args) {
  static_assert(sizeof...(A) >= 1, "StringFormat: MetaEditor needs at least one argument after the format string");
  MT5SIM_API_GUARD;
  FmtArg arr[sizeof...(A) + 1] = {MakeFmtArg(args)...};
  return string(FormatImpl(format.s, arr, (int)sizeof...(A)));
}
template <class... A>
void PrintFormat(const string& format, const A&... args) {
  static_assert(sizeof...(A) >= 1, "PrintFormat: MetaEditor needs at least one argument after the format string");
  MT5SIM_API_GUARD;
  FmtArg arr[sizeof...(A) + 1] = {MakeFmtArg(args)...};
  PrintImpl(FormatImpl(format.s, arr, (int)sizeof...(A)));
}
template <class... A>
void Print(const A&... args) {
  MT5SIM_API_GUARD;
  FmtArg arr[sizeof...(A) + 1] = {MakeFmtArg(args)...};
  std::string line;
  for (int i = 0; i < (int)sizeof...(A); i++) line += PrintValueString(arr[i]);
  PrintImpl(line);
}
template <class... A>
void Comment(const A&... args) {
  MT5SIM_API_GUARD;
  FmtArg arr[sizeof...(A) + 1] = {MakeFmtArg(args)...};
  std::string line;
  for (int i = 0; i < (int)sizeof...(A); i++) line += PrintValueString(arr[i]);
  CommentImpl(line);
}

// ---- math
template <class T, enable_if_arith_t<T> = 0>
inline T MathAbs(T v) { return v < 0 ? (T)(-v) : v; }
template <class A, class B, enable_if_arith_t<A> = 0, enable_if_arith_t<B> = 0>
inline typename std::common_type<A, B>::type MathMax(A a, B b) {
  typedef typename std::common_type<A, B>::type R;
  return (R)a > (R)b ? (R)a : (R)b;
}
template <class A, class B, enable_if_arith_t<A> = 0, enable_if_arith_t<B> = 0>
inline typename std::common_type<A, B>::type MathMin(A a, B b) {
  typedef typename std::common_type<A, B>::type R;
  return (R)a < (R)b ? (R)a : (R)b;
}
double MathSqrt(double v);
double MathPow(double base, double exponent);
double MathExp(double v);
double MathLog(double v);
#ifdef MT5SIM_EXTENDED_API
double MathLog10(double v);
#endif  // MT5SIM_EXTENDED_API
double MathFloor(double v);
double MathCeil(double v);
double MathRound(double v);
double MathSin(double v);
double MathCos(double v);
#ifdef MT5SIM_EXTENDED_API
double MathTan(double v);
double MathArctan(double v);
double MathArcsin(double v);
double MathArccos(double v);
double MathTanh(double v);
double MathMod(double a, double b);
#endif  // MT5SIM_EXTENDED_API
bool MathIsValidNumber(double v);
double NormalizeDouble(double value, int digits);

// ---- arrays
template <class A, enable_if_array_t<A> = 0>
inline int ArraySize(const A& a) {
  auto r = to_ref(a);
  return r.size() * RowTraits<arr_elem_t<A> >::cols;
}
#ifdef MT5SIM_EXTENDED_API
template <class A, enable_if_array_t<A> = 0>
inline int ArrayRange(const A& a, int dim) {
  auto r = to_ref(a);
  if (dim == 0) return r.size();
  if (dim == 1 && RowTraits<arr_elem_t<A> >::cols > 1) return RowTraits<arr_elem_t<A> >::cols;
  return -1;
}
#endif  // MT5SIM_EXTENDED_API
template <class A, enable_if_array_t<A> = 0>
inline int ArrayResize(A& a, int new_size, int reserve_size = 0) {
  auto r = to_ref(a);
  int n = r.resize(new_size, reserve_size);
  if (n < 0) {
    SetLastErr(4007);  // ERR_ARRAY_RESIZE_ERROR
    return -1;
  }
  return n * RowTraits<arr_elem_t<A> >::cols;
}
template <class A, enable_if_array_t<A> = 0>
inline void ArrayFree(A& a) {
  auto r = to_ref(a);
  if (r.dynamic()) r.dyn_->free();
}
#ifdef MT5SIM_EXTENDED_API
template <class A, enable_if_array_t<A> = 0>
inline bool ArrayIsDynamic(const A& a) {
  return to_ref(a).dynamic();
}
#endif  // MT5SIM_EXTENDED_API
template <class A, class V, enable_if_array_t<A> = 0>
inline int ArrayInitialize(A& a, V value) {
  typedef arr_elem_t<A> E;
  typedef typename RowTraits<E>::scalar S;
  static_assert(std::is_arithmetic<S>::value, "ArrayInitialize: numeric arrays only");
  static_assert(sizeof(E) == sizeof(S) * RowTraits<E>::cols, "ArrayInitialize: unexpected layout");
  auto r = to_ref(a);
  int n = r.size() * RowTraits<E>::cols;
  S* p = reinterpret_cast<S*>(r.data());
  for (int i = 0; i < n; i++) p[i] = (S)value;
  return n;
}
#ifdef MT5SIM_EXTENDED_API
template <class A, class V, enable_if_array_t<A> = 0>
inline void ArrayFill(A& a, int start, int count, V value) {
  typedef arr_elem_t<A> E;
  auto r = to_ref(a);
  for (int i = start; i < start + count; i++) r[i] = (E)value;
}
#endif  // MT5SIM_EXTENDED_API
template <class D, class S, enable_if_array_t<D> = 0, enable_if_array_t<S> = 0>
inline int ArrayCopy(D& dst, const S& src, int dst_start = 0, int src_start = 0, int count = WHOLE_ARRAY) {
  typedef arr_elem_t<D> ED;
  typedef arr_elem_t<S> ES;
  static_assert(std::is_same<ED, ES>::value || (std::is_arithmetic<ED>::value && std::is_arithmetic<ES>::value),
                "ArrayCopy: incompatible array types");
  auto d = to_ref(dst);
  auto s = to_ref(src);
  int ssz = s.size();
  if (src_start < 0 || dst_start < 0) return 0;
  if (src_start >= ssz) return 0;
  int n = ssz - src_start;
  if (count >= 0 && count < n) n = count;
  if (n <= 0) return 0;
  // copy via temporary (overlap-safe)
  std::vector<ED> tmp;
  tmp.reserve((size_t)n);
  for (int i = 0; i < n; i++) tmp.push_back((ED)s.data()[src_start + i]);
  if (d.size() < dst_start + n) {
    if (d.dynamic())
      d.dyn_->resize(dst_start + n, 0);
    else
      n = d.size() - dst_start;
  }
  if (n <= 0) return 0;
  ED* dp = d.data();
  for (int i = 0; i < n; i++) dp[dst_start + i] = tmp[(size_t)i];
  return n;
}

// ---- ZeroMemory
template <class T>
inline void ZeroMemory(T& v) {
  if constexpr (std::is_same<T, MqlString>::value) {
    v.s.clear();
  } else if constexpr (is_mql_array<T>::value && !std::is_array<T>::value) {
    auto r = to_ref(v);
    typedef arr_elem_t<T> E;
    for (int i = 0; i < r.size(); i++) ZeroMemory(r.data()[i]);
    (void)sizeof(E);
  } else if constexpr (std::is_array<T>::value) {
    for (size_t i = 0; i < std::extent<T>::value; i++) ZeroMemory(v[i]);
  } else if constexpr (std::is_trivially_copyable<T>::value) {
    std::memset((void*)&v, 0, sizeof(T));
  } else {
    v = T();
  }
}

// ---- struct <-> uchar[]
bool StructToCharArray_impl(const void* p, size_t sz, ArrRef<uchar> arr, uint start_pos);
bool CharArrayToStruct_impl(void* p, size_t sz, ArrRef<const uchar> arr, uint start_pos);
template <class S, class A, enable_if_array_t<A> = 0>
inline bool StructToCharArray(const S& struct_object, A& char_array, uint start_pos = 0) {
  static_assert(std::is_trivially_copyable<S>::value && !std::is_array<S>::value,
                "StructToCharArray: only simple structs (numbers and fixed numeric arrays) are allowed");
  static_assert(std::is_class<S>::value, "StructToCharArray: argument must be a struct");
  static_assert(std::is_same<arr_elem_t<A>, uchar>::value, "StructToCharArray: array must be uchar[]");
  return StructToCharArray_impl(&struct_object, sizeof(S), to_ref(char_array), start_pos);
}
template <class S, class A, enable_if_array_t<A> = 0>
inline bool CharArrayToStruct(S& struct_object, const A& char_array, uint start_pos = 0) {
  static_assert(std::is_trivially_copyable<S>::value && !std::is_array<S>::value,
                "CharArrayToStruct: only simple structs (numbers and fixed numeric arrays) are allowed");
  static_assert(std::is_class<S>::value, "CharArrayToStruct: argument must be a struct");
  static_assert(std::is_same<arr_elem_t<A>, uchar>::value, "CharArrayToStruct: array must be uchar[]");
  return CharArrayToStruct_impl(&struct_object, sizeof(S), to_ref(char_array), start_pos);
}

// ---- symbols / market info
double SymbolInfoDouble(const string& name, ENUM_SYMBOL_INFO_DOUBLE prop_id);
#ifdef MT5SIM_EXTENDED_API
bool SymbolInfoDouble(const string& name, ENUM_SYMBOL_INFO_DOUBLE prop_id, double& double_var);
#endif  // MT5SIM_EXTENDED_API
long SymbolInfoInteger(const string& name, ENUM_SYMBOL_INFO_INTEGER prop_id);
#ifdef MT5SIM_EXTENDED_API
bool SymbolInfoInteger(const string& name, ENUM_SYMBOL_INFO_INTEGER prop_id, long& long_var);
#endif  // MT5SIM_EXTENDED_API
string SymbolInfoString(const string& name, ENUM_SYMBOL_INFO_STRING prop_id);
#ifdef MT5SIM_EXTENDED_API
bool SymbolInfoString(const string& name, ENUM_SYMBOL_INFO_STRING prop_id, string& string_var);
#endif  // MT5SIM_EXTENDED_API
bool SymbolInfoTick(const string& symbol, MqlTick& tick);
bool SymbolInfoSessionTrade(const string& name, ENUM_DAY_OF_WEEK day_of_week, uint session_index, datetime& from,
                            datetime& to);
#ifdef MT5SIM_EXTENDED_API
bool SymbolInfoSessionQuote(const string& name, ENUM_DAY_OF_WEEK day_of_week, uint session_index, datetime& from,
                            datetime& to);
bool SymbolSelect(const string& name, bool select);
int Bars(const string& symbol_name, ENUM_TIMEFRAMES timeframe);
#endif  // MT5SIM_EXTENDED_API

// ---- series
int CopyRates_pos(const string& sym, ENUM_TIMEFRAMES tf, int start_pos, int count, ArrRef<MqlRates> out);
int CopyRates_time(const string& sym, ENUM_TIMEFRAMES tf, datetime start_time, int count, ArrRef<MqlRates> out);
int CopyRates_range(const string& sym, ENUM_TIMEFRAMES tf, datetime start_time, datetime stop_time, ArrRef<MqlRates> out);
template <class A, enable_if_array_t<A> = 0>
int CopyRates(const string& symbol_name, ENUM_TIMEFRAMES timeframe, int start_pos, int count, A& rates_array) {
  static_assert(std::is_same<arr_elem_t<A>, MqlRates>::value, "CopyRates: array must be MqlRates[]");
  return CopyRates_pos(symbol_name, timeframe, start_pos, count, to_ref(rates_array));
}
template <class A, enable_if_array_t<A> = 0>
int CopyRates(const string& symbol_name, ENUM_TIMEFRAMES timeframe, datetime start_time, int count, A& rates_array) {
  static_assert(std::is_same<arr_elem_t<A>, MqlRates>::value, "CopyRates: array must be MqlRates[]");
  return CopyRates_time(symbol_name, timeframe, start_time, count, to_ref(rates_array));
}
#ifdef MT5SIM_EXTENDED_API
template <class A, enable_if_array_t<A> = 0>
int CopyRates(const string& symbol_name, ENUM_TIMEFRAMES timeframe, datetime start_time, datetime stop_time,
              A& rates_array) {
  static_assert(std::is_same<arr_elem_t<A>, MqlRates>::value, "CopyRates: array must be MqlRates[]");
  return CopyRates_range(symbol_name, timeframe, start_time, stop_time, to_ref(rates_array));
}
#endif  // MT5SIM_EXTENDED_API
int CopyTicksRange_impl(const string& sym, ArrRef<MqlTick> out, uint flags, ulong from_msc, ulong to_msc);
template <class A, enable_if_array_t<A> = 0>
int CopyTicksRange(const string& symbol_name, A& ticks_array, uint flags = COPY_TICKS_ALL, ulong from_msc = 0,
                   ulong to_msc = 0) {
  static_assert(std::is_same<arr_elem_t<A>, MqlTick>::value, "CopyTicksRange: array must be MqlTick[]");
  return CopyTicksRange_impl(symbol_name, to_ref(ticks_array), flags, from_msc, to_msc);
}
int CopyTicks_impl(const string& sym, ArrRef<MqlTick> out, uint flags, ulong from_msc, uint count);
template <class A, enable_if_array_t<A> = 0>
int CopyTicks(const string& symbol_name, A& ticks_array, uint flags = COPY_TICKS_ALL, ulong from_msc = 0,
              uint count = 0) {
  static_assert(std::is_same<arr_elem_t<A>, MqlTick>::value, "CopyTicks: array must be MqlTick[]");
  return CopyTicks_impl(symbol_name, to_ref(ticks_array), flags, from_msc, count);
}

// ---- trading
bool OrderSend(const MqlTradeRequest& request, MqlTradeResult& result);
bool OrderCalcProfit(ENUM_ORDER_TYPE action, const string& symbol, double volume, double price_open,
                     double price_close, double& profit);
bool OrderCalcMargin(ENUM_ORDER_TYPE action, const string& symbol, double volume, double price, double& margin);
int PositionsTotal();
ulong PositionGetTicket(int index);
#ifdef MT5SIM_EXTENDED_API
string PositionGetSymbol(int index);
bool PositionSelect(const string& symbol);
#endif  // MT5SIM_EXTENDED_API
bool PositionSelectByTicket(ulong ticket);
double PositionGetDouble(ENUM_POSITION_PROPERTY_DOUBLE property_id);
#ifdef MT5SIM_EXTENDED_API
bool PositionGetDouble(ENUM_POSITION_PROPERTY_DOUBLE property_id, double& double_var);
#endif  // MT5SIM_EXTENDED_API
long PositionGetInteger(ENUM_POSITION_PROPERTY_INTEGER property_id);
#ifdef MT5SIM_EXTENDED_API
bool PositionGetInteger(ENUM_POSITION_PROPERTY_INTEGER property_id, long& long_var);
#endif  // MT5SIM_EXTENDED_API
string PositionGetString(ENUM_POSITION_PROPERTY_STRING property_id);
#ifdef MT5SIM_EXTENDED_API
bool PositionGetString(ENUM_POSITION_PROPERTY_STRING property_id, string& string_var);
int OrdersTotal();
#endif  // MT5SIM_EXTENDED_API
bool HistorySelect(datetime from_date, datetime to_date);
bool HistorySelectByPosition(long position_id);
int HistoryDealsTotal();
ulong HistoryDealGetTicket(int index);
#ifdef MT5SIM_EXTENDED_API
bool HistoryDealSelect(ulong ticket);
#endif  // MT5SIM_EXTENDED_API
long HistoryDealGetInteger(ulong ticket_number, ENUM_DEAL_PROPERTY_INTEGER property_id);
double HistoryDealGetDouble(ulong ticket_number, ENUM_DEAL_PROPERTY_DOUBLE property_id);
string HistoryDealGetString(ulong ticket_number, ENUM_DEAL_PROPERTY_STRING property_id);
int HistoryOrdersTotal();
ulong HistoryOrderGetTicket(int index);
#ifdef MT5SIM_EXTENDED_API
bool HistoryOrderSelect(ulong ticket);
#endif  // MT5SIM_EXTENDED_API
long HistoryOrderGetInteger(ulong ticket_number, ENUM_ORDER_PROPERTY_INTEGER property_id);
double HistoryOrderGetDouble(ulong ticket_number, ENUM_ORDER_PROPERTY_DOUBLE property_id);
#ifdef MT5SIM_EXTENDED_API
string HistoryOrderGetString(ulong ticket_number, ENUM_ORDER_PROPERTY_STRING property_id);
#endif  // MT5SIM_EXTENDED_API

// ---- files
int FileOpen(const string& file_name, int open_flags, short delimiter = '\t', uint codepage = CP_ACP);
void FileClose(int file_handle);
bool FileIsExist(const string& file_name, int common_flag = 0);
bool FileDelete(const string& file_name, int common_flag = 0);
bool FileMove(const string& src_file_name, int common_flag, const string& dst_file_name, int mode_flags);
bool FileCopy(const string& src_file_name, int common_flag, const string& dst_file_name, int mode_flags);
bool FolderCreate(const string& folder_name, int common_flag = 0);
#ifdef MT5SIM_EXTENDED_API
bool FolderDelete(const string& folder_name, int common_flag = 0);
#endif  // MT5SIM_EXTENDED_API
bool FileSeek(int file_handle, long offset, int origin);
ulong FileSize(int file_handle);
ulong FileTell(int file_handle);
void FileFlush(int file_handle);
bool FileIsEnding(int file_handle);
#ifdef MT5SIM_EXTENDED_API
bool FileIsLineEnding(int file_handle);
#endif  // MT5SIM_EXTENDED_API
uint FileWriteString(int file_handle, const string& text_string, int length = -1);
string FileReadString(int file_handle, int length = -1);
uint FileWriteArray_impl(int h, const void* p, size_t elemSize, int count);
long FileBytesRemaining_impl(int h);  // -1: invalid handle / not readable / not binary
uint FileReadArray_impl(int h, void* dst, size_t elemSize, int count);
template <class A, enable_if_array_t<A> = 0>
uint FileWriteArray(int file_handle, const A& array, int start = 0, int count = WHOLE_ARRAY) {
  typedef arr_elem_t<A> E;
  static_assert(std::is_trivially_copyable<E>::value, "FileWriteArray: only simple (non-string) arrays supported");
  auto r = to_ref(array);
  int n = r.size();
  if (start < 0 || start > n) return 0;
  int cnt = n - start;
  if (count >= 0 && count < cnt) cnt = count;
  return FileWriteArray_impl(file_handle, r.data() + start, sizeof(E), cnt);
}
template <class A, enable_if_array_t<A> = 0>
uint FileReadArray(int file_handle, A& array, int start = 0, int count = WHOLE_ARRAY) {
  typedef arr_elem_t<A> E;
  static_assert(std::is_trivially_copyable<E>::value, "FileReadArray: only simple (non-string) arrays supported");
  auto r = to_ref(array);
  long rem = FileBytesRemaining_impl(file_handle);
  if (rem < 0 || start < 0) return 0;
  long avail = rem / (long)sizeof(E);
  long want;
  if (count < 0)
    want = r.dynamic() ? avail : (long)r.size() - start;
  else
    want = count;
  if (want > avail) want = avail;
  if (want <= 0) return 0;
  if (r.size() < start + want) {
    if (r.dynamic())
      r.dyn_->resize((int)(start + want), 0);  // grow as needed
    else
      want = r.size() - start;
  }
  if (want <= 0) return 0;
  return FileReadArray_impl(file_handle, (void*)(r.data() + start), sizeof(E), (int)want);
}

}  // namespace api
}  // namespace mt5sim
