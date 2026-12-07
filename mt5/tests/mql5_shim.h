//+------------------------------------------------------------------+
//| mql5_shim.h                                                      |
//| MQL5 language + API surface for g++ (C++17), implemented on top  |
//| of the broker simulator in sim.h.                                |
//|                                                                  |
//| Section 1 (MQL5_SHIM_TYPES_H): types, enums, constants, structs. |
//| Section 2 (MQL5_SHIM_API_H)  : the MQL5 API functions.           |
//| sim.h sits between the two; include either header first.         |
//|                                                                  |
//| Everything here carries a real MQL5 name. Helpers that are not   |
//| MQL5 live in namespace mql5shim or in class Sim.                 |
//+------------------------------------------------------------------+
#ifndef MQL5_SHIM_TYPES_H
#define MQL5_SHIM_TYPES_H

#include <algorithm>
#include <cfloat>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <map>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// Defined only by the harness (never by MetaEditor). __MQL5__ is deliberately
// NOT defined, so "#ifdef __MQL5__" keeps MetaEditor-only code away from g++.
#define SIM_HARNESS 1

static_assert(sizeof(long) == 8 && sizeof(int) == 4,
              "MQL5 needs a 64-bit long and a 32-bit int (LP64 platform)");

//--- basic types ----------------------------------------------------
typedef unsigned char  uchar;
typedef unsigned short ushort;
typedef unsigned int   uint;
typedef unsigned long  ulong;
typedef long long      datetime;
typedef int            color;

// Fatal runtime condition (MQL5 "critical error", or harness misuse).
struct SimFatal : public std::runtime_error {
  explicit SimFatal(const std::string& what) : std::runtime_error(what) {}
};

//--- string ---------------------------------------------------------
// MQL5 string: std::string plus NULL-construction/comparison. Implicit
// number -> string concatenation (legal but warned about in MQL5) is a
// compile error here, so that it cannot silently change meaning.
class string : public std::string {
public:
  string() {}
  string(const char* s) : std::string(s ? s : "") {}
  string(const std::string& s) : std::string(s) {}
  string(std::string&& s) : std::string(std::move(s)) {}

  string& operator=(const char* s) { assign(s ? s : ""); return *this; }
  string& operator+=(const string& s) { append(s); return *this; }
  string& operator+=(const std::string& s) { append(s); return *this; }
  string& operator+=(const char* s) { if (s) append(s); return *this; }
  template <class T, class = typename std::enable_if<std::is_arithmetic<T>::value>::type>
  string& operator+=(T) = delete;   // use IntegerToString()/DoubleToString()
};

inline string operator+(const string& a, const string& b) { string r(a); r.append(b); return r; }
inline string operator+(const string& a, const std::string& b) { string r(a); r.append(b); return r; }
inline string operator+(const std::string& a, const string& b) { string r(a); r.append(b); return r; }
inline string operator+(const string& a, const char* b) { string r(a); if (b) r.append(b); return r; }
inline string operator+(const char* a, const string& b) { string r(a); r.append(b); return r; }
template <class T, class = typename std::enable_if<std::is_arithmetic<T>::value>::type>
string operator+(const string&, T) = delete;   // use IntegerToString()/DoubleToString()
template <class T, class = typename std::enable_if<std::is_arithmetic<T>::value>::type>
string operator+(T, const string&) = delete;   // use IntegerToString()/DoubleToString()

inline bool operator==(const string& a, const string& b) { return a.compare(b) == 0; }
inline bool operator==(const string& a, const std::string& b) { return a.compare(b) == 0; }
inline bool operator==(const std::string& a, const string& b) { return a.compare(b) == 0; }
inline bool operator==(const string& a, const char* b) { return a.compare(b ? b : "") == 0; }
inline bool operator==(const char* a, const string& b) { return b.compare(a ? a : "") == 0; }
inline bool operator!=(const string& a, const string& b) { return a.compare(b) != 0; }
inline bool operator!=(const string& a, const std::string& b) { return a.compare(b) != 0; }
inline bool operator!=(const std::string& a, const string& b) { return a.compare(b) != 0; }
inline bool operator!=(const string& a, const char* b) { return a.compare(b ? b : "") != 0; }
inline bool operator!=(const char* a, const string& b) { return b.compare(a ? a : "") != 0; }

//--- dynamic arrays -------------------------------------------------
// "Type name[];" in the .mq5 becomes "MqlArray<Type> name;" (see mq5_to_cpp.py).
// Indexing is bounds-checked; an out-of-range access throws SimFatal
// (MQL5: critical error "array out of range").
template <class T>
class MqlArray {
public:
  MqlArray() {}
  T& operator[](long long index) { check_(index); return data_[(size_t)index]; }
  const T& operator[](long long index) const { check_(index); return data_[(size_t)index]; }
  int Size() const { return (int)data_.size(); }

  // harness internals - EA code uses ArraySize/ArrayResize/ArrayFree
  std::deque<T>& raw_() { return data_; }
  const std::deque<T>& raw_() const { return data_; }

private:
  void check_(long long index) const {
    if (index < 0 || (unsigned long long)index >= data_.size())
      throw SimFatal("array out of range (index " + std::to_string(index) + ", size " +
                     std::to_string(data_.size()) + ")");
  }
  std::deque<T> data_;   // deque: stable for T=bool, no vector<bool> proxy
};

//--- language constants ---------------------------------------------
#ifndef NULL
#define NULL 0
#endif
#define __FUNCTION__ string(__func__)
#define __FUNCSIG__  string(__PRETTY_FUNCTION__)

const double EMPTY_VALUE    = DBL_MAX;
const int    WRONG_VALUE    = -1;
const int    INVALID_HANDLE = -1;
const int    WHOLE_ARRAY    = -1;

const color clrNONE   = -1;
const color clrBlack  = 0x000000;
const color clrWhite  = 0xFFFFFF;
const color clrRed    = 0x0000FF;
const color clrGreen  = 0x008000;
const color clrLime   = 0x00FF00;
const color clrBlue   = 0xFF0000;
const color clrYellow = 0x00FFFF;
const color clrOrange = 0x00A5FF;
const color clrGray   = 0x808080;
const color clrSilver = 0xC0C0C0;

// runtime error codes used by the shim (GetLastError)
enum : int {
  ERR_SUCCESS                   = 0,
  ERR_INVALID_PARAMETER         = 4003,
  ERR_MARKET_UNKNOWN_SYMBOL     = 4301,
  ERR_GLOBALVARIABLE_NOT_FOUND  = 4501,
  ERR_TRADE_DISABLED            = 4752,
  ERR_TRADE_POSITION_NOT_FOUND  = 4753,
  ERR_TRADE_ORDER_NOT_FOUND     = 4754,
  ERR_TRADE_DEAL_NOT_FOUND      = 4755,
  ERR_TRADE_SEND_FAILED         = 4756
};

//--- program / chart enums ------------------------------------------
enum ENUM_TIMEFRAMES : int {
  PERIOD_CURRENT = 0,
  PERIOD_M1 = 1, PERIOD_M2 = 2, PERIOD_M3 = 3, PERIOD_M4 = 4, PERIOD_M5 = 5, PERIOD_M6 = 6,
  PERIOD_M10 = 10, PERIOD_M12 = 12, PERIOD_M15 = 15, PERIOD_M20 = 20, PERIOD_M30 = 30,
  PERIOD_H1 = 16385, PERIOD_H2 = 16386, PERIOD_H3 = 16387, PERIOD_H4 = 16388, PERIOD_H6 = 16390,
  PERIOD_H8 = 16392, PERIOD_H12 = 16396, PERIOD_D1 = 16408, PERIOD_W1 = 32769, PERIOD_MN1 = 49153
};

enum ENUM_DAY_OF_WEEK : int { SUNDAY = 0, MONDAY, TUESDAY, WEDNESDAY, THURSDAY, FRIDAY, SATURDAY };

enum ENUM_INIT_RETCODE : int {
  INIT_SUCCEEDED = 0,
  INIT_FAILED = 1,
  INIT_PARAMETERS_INCORRECT = 32767,
  INIT_AGENT_NOT_SUITABLE = 32766
};

enum : int {
  REASON_PROGRAM = 0, REASON_REMOVE = 1, REASON_RECOMPILE = 2, REASON_CHARTCHANGE = 3,
  REASON_CHARTCLOSE = 4, REASON_PARAMETERS = 5, REASON_ACCOUNT = 6, REASON_TEMPLATE = 7,
  REASON_INITFAILED = 8, REASON_CLOSE = 9
};

enum : int { TIME_DATE = 1, TIME_MINUTES = 2, TIME_SECONDS = 4 };

enum : int {
  TICK_FLAG_BID = 2, TICK_FLAG_ASK = 4, TICK_FLAG_LAST = 8, TICK_FLAG_VOLUME = 16,
  TICK_FLAG_BUY = 32, TICK_FLAG_SELL = 64
};

//--- trade enums (documented numeric values) ------------------------
enum ENUM_TRADE_REQUEST_ACTIONS : int {
  TRADE_ACTION_DEAL = 1, TRADE_ACTION_PENDING = 5, TRADE_ACTION_SLTP = 6,
  TRADE_ACTION_MODIFY = 7, TRADE_ACTION_REMOVE = 8, TRADE_ACTION_CLOSE_BY = 10
};

enum ENUM_ORDER_TYPE : int {
  ORDER_TYPE_BUY = 0, ORDER_TYPE_SELL = 1, ORDER_TYPE_BUY_LIMIT = 2, ORDER_TYPE_SELL_LIMIT = 3,
  ORDER_TYPE_BUY_STOP = 4, ORDER_TYPE_SELL_STOP = 5, ORDER_TYPE_BUY_STOP_LIMIT = 6,
  ORDER_TYPE_SELL_STOP_LIMIT = 7, ORDER_TYPE_CLOSE_BY = 8
};

enum ENUM_ORDER_TYPE_FILLING : int {
  ORDER_FILLING_FOK = 0, ORDER_FILLING_IOC = 1, ORDER_FILLING_RETURN = 2, ORDER_FILLING_BOC = 3
};

enum ENUM_ORDER_TYPE_TIME : int {
  ORDER_TIME_GTC = 0, ORDER_TIME_DAY = 1, ORDER_TIME_SPECIFIED = 2, ORDER_TIME_SPECIFIED_DAY = 3
};

enum ENUM_ORDER_STATE : int {
  ORDER_STATE_STARTED = 0, ORDER_STATE_PLACED = 1, ORDER_STATE_CANCELED = 2, ORDER_STATE_PARTIAL = 3,
  ORDER_STATE_FILLED = 4, ORDER_STATE_REJECTED = 5, ORDER_STATE_EXPIRED = 6,
  ORDER_STATE_REQUEST_ADD = 7, ORDER_STATE_REQUEST_MODIFY = 8, ORDER_STATE_REQUEST_CANCEL = 9
};

enum ENUM_ORDER_REASON : int {
  ORDER_REASON_CLIENT = 0, ORDER_REASON_MOBILE = 1, ORDER_REASON_WEB = 2, ORDER_REASON_EXPERT = 3,
  ORDER_REASON_SL = 4, ORDER_REASON_TP = 5, ORDER_REASON_SO = 6
};

enum ENUM_POSITION_TYPE : int { POSITION_TYPE_BUY = 0, POSITION_TYPE_SELL = 1 };

enum ENUM_POSITION_REASON : int {
  POSITION_REASON_CLIENT = 0, POSITION_REASON_MOBILE = 1, POSITION_REASON_WEB = 2,
  POSITION_REASON_EXPERT = 3
};

enum ENUM_DEAL_TYPE : int {
  DEAL_TYPE_BUY = 0, DEAL_TYPE_SELL = 1, DEAL_TYPE_BALANCE = 2, DEAL_TYPE_CREDIT = 3,
  DEAL_TYPE_CHARGE = 4, DEAL_TYPE_CORRECTION = 5, DEAL_TYPE_BONUS = 6, DEAL_TYPE_COMMISSION = 7,
  DEAL_TYPE_COMMISSION_DAILY = 8, DEAL_TYPE_COMMISSION_MONTHLY = 9,
  DEAL_TYPE_COMMISSION_AGENT_DAILY = 10, DEAL_TYPE_COMMISSION_AGENT_MONTHLY = 11,
  DEAL_TYPE_INTEREST = 12, DEAL_TYPE_BUY_CANCELED = 13, DEAL_TYPE_SELL_CANCELED = 14,
  DEAL_DIVIDEND = 15, DEAL_DIVIDEND_FRANKED = 16, DEAL_TAX = 17
};

enum ENUM_DEAL_ENTRY : int {
  DEAL_ENTRY_IN = 0, DEAL_ENTRY_OUT = 1, DEAL_ENTRY_INOUT = 2, DEAL_ENTRY_OUT_BY = 3
};

enum ENUM_DEAL_REASON : int {
  DEAL_REASON_CLIENT = 0, DEAL_REASON_MOBILE = 1, DEAL_REASON_WEB = 2, DEAL_REASON_EXPERT = 3,
  DEAL_REASON_SL = 4, DEAL_REASON_TP = 5, DEAL_REASON_SO = 6, DEAL_REASON_ROLLOVER = 7,
  DEAL_REASON_VMARGIN = 8, DEAL_REASON_SPLIT = 9, DEAL_REASON_CORPORATE_ACTION = 10
};

enum ENUM_TRADE_TRANSACTION_TYPE : int {
  TRADE_TRANSACTION_ORDER_ADD = 0, TRADE_TRANSACTION_ORDER_UPDATE = 1,
  TRADE_TRANSACTION_ORDER_DELETE = 2, TRADE_TRANSACTION_HISTORY_ADD = 3,
  TRADE_TRANSACTION_HISTORY_UPDATE = 4, TRADE_TRANSACTION_HISTORY_DELETE = 5,
  TRADE_TRANSACTION_DEAL_ADD = 6, TRADE_TRANSACTION_DEAL_UPDATE = 7,
  TRADE_TRANSACTION_DEAL_DELETE = 8, TRADE_TRANSACTION_POSITION = 9,
  TRADE_TRANSACTION_REQUEST = 10
};

enum : int {
  TRADE_RETCODE_REQUOTE = 10004, TRADE_RETCODE_REJECT = 10006, TRADE_RETCODE_CANCEL = 10007,
  TRADE_RETCODE_PLACED = 10008, TRADE_RETCODE_DONE = 10009, TRADE_RETCODE_DONE_PARTIAL = 10010,
  TRADE_RETCODE_ERROR = 10011, TRADE_RETCODE_TIMEOUT = 10012, TRADE_RETCODE_INVALID = 10013,
  TRADE_RETCODE_INVALID_VOLUME = 10014, TRADE_RETCODE_INVALID_PRICE = 10015,
  TRADE_RETCODE_INVALID_STOPS = 10016, TRADE_RETCODE_TRADE_DISABLED = 10017,
  TRADE_RETCODE_MARKET_CLOSED = 10018, TRADE_RETCODE_NO_MONEY = 10019,
  TRADE_RETCODE_PRICE_CHANGED = 10020, TRADE_RETCODE_PRICE_OFF = 10021,
  TRADE_RETCODE_INVALID_EXPIRATION = 10022, TRADE_RETCODE_ORDER_CHANGED = 10023,
  TRADE_RETCODE_TOO_MANY_REQUESTS = 10024, TRADE_RETCODE_NO_CHANGES = 10025,
  TRADE_RETCODE_SERVER_DISABLES_AT = 10026, TRADE_RETCODE_CLIENT_DISABLES_AT = 10027,
  TRADE_RETCODE_LOCKED = 10028, TRADE_RETCODE_FROZEN = 10029, TRADE_RETCODE_INVALID_FILL = 10030,
  TRADE_RETCODE_CONNECTION = 10031, TRADE_RETCODE_ONLY_REAL = 10032,
  TRADE_RETCODE_LIMIT_ORDERS = 10033, TRADE_RETCODE_LIMIT_VOLUME = 10034,
  TRADE_RETCODE_INVALID_ORDER = 10035, TRADE_RETCODE_POSITION_CLOSED = 10036,
  TRADE_RETCODE_INVALID_CLOSE_VOLUME = 10038, TRADE_RETCODE_CLOSE_ORDER_EXIST = 10039,
  TRADE_RETCODE_LIMIT_POSITIONS = 10040, TRADE_RETCODE_REJECT_CANCEL = 10041,
  TRADE_RETCODE_LONG_ONLY = 10042, TRADE_RETCODE_SHORT_ONLY = 10043,
  TRADE_RETCODE_CLOSE_ONLY = 10044, TRADE_RETCODE_FIFO_CLOSE = 10045,
  TRADE_RETCODE_HEDGE_PROHIBITED = 10046
};

//--- symbol flags / modes (documented numeric values) ---------------
enum : int { SYMBOL_FILLING_FOK = 1, SYMBOL_FILLING_IOC = 2, SYMBOL_FILLING_BOC = 4 };
enum : int {
  SYMBOL_EXPIRATION_GTC = 1, SYMBOL_EXPIRATION_DAY = 2, SYMBOL_EXPIRATION_SPECIFIED = 4,
  SYMBOL_EXPIRATION_SPECIFIED_DAY = 8
};
enum : int {
  SYMBOL_ORDER_MARKET = 1, SYMBOL_ORDER_LIMIT = 2, SYMBOL_ORDER_STOP = 4,
  SYMBOL_ORDER_STOP_LIMIT = 8, SYMBOL_ORDER_SL = 16, SYMBOL_ORDER_TP = 32,
  SYMBOL_ORDER_CLOSEBY = 64
};

enum ENUM_SYMBOL_TRADE_MODE : int {
  SYMBOL_TRADE_MODE_DISABLED = 0, SYMBOL_TRADE_MODE_LONGONLY = 1, SYMBOL_TRADE_MODE_SHORTONLY = 2,
  SYMBOL_TRADE_MODE_CLOSEONLY = 3, SYMBOL_TRADE_MODE_FULL = 4
};

enum ENUM_SYMBOL_TRADE_EXECUTION : int {
  SYMBOL_TRADE_EXECUTION_REQUEST = 0, SYMBOL_TRADE_EXECUTION_INSTANT = 1,
  SYMBOL_TRADE_EXECUTION_MARKET = 2, SYMBOL_TRADE_EXECUTION_EXCHANGE = 3
};

enum ENUM_ACCOUNT_TRADE_MODE : int {
  ACCOUNT_TRADE_MODE_DEMO = 0, ACCOUNT_TRADE_MODE_CONTEST = 1, ACCOUNT_TRADE_MODE_REAL = 2
};

enum ENUM_ACCOUNT_MARGIN_MODE : int {
  ACCOUNT_MARGIN_MODE_RETAIL_NETTING = 0, ACCOUNT_MARGIN_MODE_EXCHANGE = 1,
  ACCOUNT_MARGIN_MODE_RETAIL_HEDGING = 2
};

enum ENUM_ACCOUNT_STOPOUT_MODE : int { ACCOUNT_STOPOUT_MODE_PERCENT = 0, ACCOUNT_STOPOUT_MODE_MONEY = 1 };

//--- property identifiers -------------------------------------------
// One enum type per MQL5 property group, so that a wrong identifier is a
// compile error exactly like in MQL5. The numeric values of property
// identifiers are not part of the MQL5 documentation; do not rely on them.
enum ENUM_SYMBOL_INFO_DOUBLE : int {
  SYMBOL_BID = 1, SYMBOL_ASK = 4, SYMBOL_LAST = 7, SYMBOL_POINT = 16,
  SYMBOL_TRADE_TICK_VALUE = 26, SYMBOL_TRADE_TICK_SIZE = 27, SYMBOL_TRADE_CONTRACT_SIZE = 28,
  SYMBOL_VOLUME_MIN = 34, SYMBOL_VOLUME_MAX = 35, SYMBOL_VOLUME_STEP = 36,
  SYMBOL_SWAP_LONG = 38, SYMBOL_SWAP_SHORT = 39, SYMBOL_MARGIN_INITIAL = 42,
  SYMBOL_MARGIN_MAINTENANCE = 43, SYMBOL_TRADE_TICK_VALUE_PROFIT = 53,
  SYMBOL_TRADE_TICK_VALUE_LOSS = 54, SYMBOL_VOLUME_LIMIT = 55
};

enum ENUM_SYMBOL_INFO_INTEGER : int {
  SYMBOL_SELECT = 0, SYMBOL_TIME = 15, SYMBOL_DIGITS = 17, SYMBOL_SPREAD = 18,
  SYMBOL_TRADE_CALC_MODE = 29, SYMBOL_TRADE_MODE = 30, SYMBOL_TRADE_STOPS_LEVEL = 31,
  SYMBOL_TRADE_FREEZE_LEVEL = 32, SYMBOL_TRADE_EXEMODE = 33, SYMBOL_SPREAD_FLOAT = 41,
  SYMBOL_EXPIRATION_MODE = 49, SYMBOL_FILLING_MODE = 50, SYMBOL_ORDER_MODE = 71,
  SYMBOL_VISIBLE = 76, SYMBOL_TIME_MSC = 77, SYMBOL_EXIST = 78
};

enum ENUM_SYMBOL_INFO_STRING : int {
  SYMBOL_DESCRIPTION = 20, SYMBOL_PATH = 21, SYMBOL_CURRENCY_BASE = 22,
  SYMBOL_CURRENCY_PROFIT = 23, SYMBOL_CURRENCY_MARGIN = 24
};

enum ENUM_ACCOUNT_INFO_DOUBLE : int {
  ACCOUNT_BALANCE = 37, ACCOUNT_CREDIT = 38, ACCOUNT_PROFIT = 39, ACCOUNT_EQUITY = 40,
  ACCOUNT_MARGIN = 41, ACCOUNT_MARGIN_FREE = 42, ACCOUNT_MARGIN_LEVEL = 43,
  ACCOUNT_MARGIN_SO_CALL = 45, ACCOUNT_MARGIN_SO_SO = 46
};

enum ENUM_ACCOUNT_INFO_INTEGER : int {
  ACCOUNT_LOGIN = 0, ACCOUNT_TRADE_MODE = 32, ACCOUNT_TRADE_ALLOWED = 33,
  ACCOUNT_TRADE_EXPERT = 34, ACCOUNT_LEVERAGE = 35, ACCOUNT_MARGIN_SO_MODE = 44,
  ACCOUNT_LIMIT_ORDERS = 47, ACCOUNT_MARGIN_MODE = 48, ACCOUNT_CURRENCY_DIGITS = 49
};

enum ENUM_ACCOUNT_INFO_STRING : int {
  ACCOUNT_NAME = 1, ACCOUNT_COMPANY = 2, ACCOUNT_SERVER = 3, ACCOUNT_CURRENCY = 36
};

enum ENUM_TERMINAL_INFO_INTEGER : int {
  TERMINAL_BUILD = 5, TERMINAL_CONNECTED = 6, TERMINAL_DLLS_ALLOWED = 7,
  TERMINAL_TRADE_ALLOWED = 8
};

enum ENUM_MQL_INFO_INTEGER : int {
  MQL_PROGRAM_TYPE = 2, MQL_DLLS_ALLOWED = 3, MQL_TRADE_ALLOWED = 4, MQL_DEBUG = 5,
  MQL_TESTER = 6, MQL_OPTIMIZATION = 7, MQL_VISUAL_MODE = 8, MQL_PROFILER = 10
};

enum ENUM_MQL_INFO_STRING : int { MQL_PROGRAM_NAME = 0, MQL_PROGRAM_PATH = 1 };

enum ENUM_ORDER_PROPERTY_INTEGER : int {
  ORDER_TICKET = 1, ORDER_TIME_SETUP, ORDER_TYPE, ORDER_STATE, ORDER_TIME_EXPIRATION,
  ORDER_TIME_DONE, ORDER_TIME_SETUP_MSC, ORDER_TIME_DONE_MSC, ORDER_TYPE_FILLING,
  ORDER_TYPE_TIME, ORDER_MAGIC, ORDER_REASON, ORDER_POSITION_ID, ORDER_POSITION_BY_ID
};

enum ENUM_ORDER_PROPERTY_DOUBLE : int {
  ORDER_VOLUME_INITIAL = 1, ORDER_VOLUME_CURRENT, ORDER_PRICE_OPEN, ORDER_SL, ORDER_TP,
  ORDER_PRICE_CURRENT, ORDER_PRICE_STOPLIMIT
};

enum ENUM_ORDER_PROPERTY_STRING : int { ORDER_SYMBOL = 1, ORDER_COMMENT, ORDER_EXTERNAL_ID };

enum ENUM_POSITION_PROPERTY_INTEGER : int {
  POSITION_TICKET = 1, POSITION_TIME, POSITION_TIME_MSC, POSITION_TIME_UPDATE,
  POSITION_TIME_UPDATE_MSC, POSITION_TYPE, POSITION_MAGIC, POSITION_IDENTIFIER, POSITION_REASON
};

enum ENUM_POSITION_PROPERTY_DOUBLE : int {
  POSITION_VOLUME = 1, POSITION_PRICE_OPEN, POSITION_SL, POSITION_TP, POSITION_PRICE_CURRENT,
  POSITION_SWAP, POSITION_PROFIT
};

enum ENUM_POSITION_PROPERTY_STRING : int {
  POSITION_SYMBOL = 1, POSITION_COMMENT, POSITION_EXTERNAL_ID
};

enum ENUM_DEAL_PROPERTY_INTEGER : int {
  DEAL_TICKET = 1, DEAL_ORDER, DEAL_TIME, DEAL_TIME_MSC, DEAL_TYPE, DEAL_ENTRY, DEAL_MAGIC,
  DEAL_REASON, DEAL_POSITION_ID
};

enum ENUM_DEAL_PROPERTY_DOUBLE : int {
  DEAL_VOLUME = 1, DEAL_PRICE, DEAL_COMMISSION, DEAL_SWAP, DEAL_PROFIT, DEAL_FEE, DEAL_SL, DEAL_TP
};

enum ENUM_DEAL_PROPERTY_STRING : int { DEAL_SYMBOL = 1, DEAL_COMMENT, DEAL_EXTERNAL_ID };

//--- economic calendar enums ----------------------------------------
enum ENUM_CALENDAR_EVENT_TYPE : int {
  CALENDAR_TYPE_EVENT = 0, CALENDAR_TYPE_INDICATOR = 1, CALENDAR_TYPE_HOLIDAY = 2
};
enum ENUM_CALENDAR_EVENT_SECTOR : int {
  CALENDAR_SECTOR_NONE = 0, CALENDAR_SECTOR_MARKET, CALENDAR_SECTOR_GDP, CALENDAR_SECTOR_JOBS,
  CALENDAR_SECTOR_PRICES, CALENDAR_SECTOR_MONEY, CALENDAR_SECTOR_TRADE,
  CALENDAR_SECTOR_GOVERNMENT, CALENDAR_SECTOR_BUSINESS, CALENDAR_SECTOR_CONSUMER,
  CALENDAR_SECTOR_HOUSING, CALENDAR_SECTOR_TAXES, CALENDAR_SECTOR_HOLIDAYS
};
enum ENUM_CALENDAR_EVENT_FREQUENCY : int {
  CALENDAR_FREQUENCY_NONE = 0, CALENDAR_FREQUENCY_WEEK, CALENDAR_FREQUENCY_MONTH,
  CALENDAR_FREQUENCY_QUARTER, CALENDAR_FREQUENCY_YEAR, CALENDAR_FREQUENCY_DAY
};
enum ENUM_CALENDAR_EVENT_TIMEMODE : int {
  CALENDAR_TIMEMODE_DATETIME = 0, CALENDAR_TIMEMODE_DATE, CALENDAR_TIMEMODE_NOTIME,
  CALENDAR_TIMEMODE_TENTATIVE
};
enum ENUM_CALENDAR_EVENT_UNIT : int {
  CALENDAR_UNIT_NONE = 0, CALENDAR_UNIT_PERCENT, CALENDAR_UNIT_CURRENCY, CALENDAR_UNIT_HOUR,
  CALENDAR_UNIT_JOB, CALENDAR_UNIT_RIG, CALENDAR_UNIT_USD, CALENDAR_UNIT_PEOPLE,
  CALENDAR_UNIT_MORTGAGE, CALENDAR_UNIT_VOTE, CALENDAR_UNIT_BARREL, CALENDAR_UNIT_CUBICFEET,
  CALENDAR_UNIT_POSITION, CALENDAR_UNIT_BUILDING
};
enum ENUM_CALENDAR_EVENT_IMPORTANCE : int {
  CALENDAR_IMPORTANCE_NONE = 0, CALENDAR_IMPORTANCE_LOW = 1, CALENDAR_IMPORTANCE_MODERATE = 2,
  CALENDAR_IMPORTANCE_HIGH = 3
};
enum ENUM_CALENDAR_EVENT_MULTIPLIER : int {
  CALENDAR_MULTIPLIER_NONE = 0, CALENDAR_MULTIPLIER_THOUSANDS, CALENDAR_MULTIPLIER_MILLIONS,
  CALENDAR_MULTIPLIER_BILLIONS, CALENDAR_MULTIPLIER_TRILLIONS
};
enum ENUM_CALENDAR_EVENT_IMPACT : int {
  CALENDAR_IMPACT_NA = 0, CALENDAR_IMPACT_POSITIVE = 1, CALENDAR_IMPACT_NEGATIVE = 2
};

//--- structures (exact MQL5 field names; fields are zero-initialised) ---
struct MqlTick {
  datetime time = 0;
  double   bid = 0;
  double   ask = 0;
  double   last = 0;
  ulong    volume = 0;
  long     time_msc = 0;
  uint     flags = 0;
  double   volume_real = 0;
};

struct MqlTradeRequest {
  ENUM_TRADE_REQUEST_ACTIONS action = (ENUM_TRADE_REQUEST_ACTIONS)0;
  ulong                      magic = 0;
  ulong                      order = 0;
  string                     symbol;
  double                     volume = 0;
  double                     price = 0;
  double                     stoplimit = 0;
  double                     sl = 0;
  double                     tp = 0;
  ulong                      deviation = 0;
  ENUM_ORDER_TYPE            type = ORDER_TYPE_BUY;
  ENUM_ORDER_TYPE_FILLING    type_filling = ORDER_FILLING_FOK;
  ENUM_ORDER_TYPE_TIME       type_time = ORDER_TIME_GTC;
  datetime                   expiration = 0;
  string                     comment;
  ulong                      position = 0;
  ulong                      position_by = 0;
};

struct MqlTradeResult {
  uint   retcode = 0;
  ulong  deal = 0;
  ulong  order = 0;
  double volume = 0;
  double price = 0;
  double bid = 0;
  double ask = 0;
  string comment;
  uint   request_id = 0;
  int    retcode_external = 0;
};

struct MqlTradeCheckResult {
  uint   retcode = 0;
  double balance = 0;
  double equity = 0;
  double profit = 0;
  double margin = 0;
  double margin_free = 0;
  double margin_level = 0;
  string comment;
};

struct MqlTradeTransaction {
  ulong                       deal = 0;
  ulong                       order = 0;
  string                      symbol;
  ENUM_TRADE_TRANSACTION_TYPE type = TRADE_TRANSACTION_ORDER_ADD;
  ENUM_ORDER_TYPE             order_type = ORDER_TYPE_BUY;
  ENUM_ORDER_STATE            order_state = ORDER_STATE_STARTED;
  ENUM_DEAL_TYPE              deal_type = DEAL_TYPE_BUY;
  ENUM_ORDER_TYPE_TIME        time_type = ORDER_TIME_GTC;
  datetime                    time_expiration = 0;
  double                      price = 0;
  double                      price_trigger = 0;
  double                      price_sl = 0;
  double                      price_tp = 0;
  double                      volume = 0;
  ulong                       position = 0;
  ulong                       position_by = 0;
};

struct MqlDateTime {
  int year = 0;
  int mon = 0;
  int day = 0;
  int hour = 0;
  int min = 0;
  int sec = 0;
  int day_of_week = 0;   // 0 = Sunday
  int day_of_year = 0;   // 0 = 1 January
};

struct MqlCalendarValue {
  ulong                      id = 0;
  ulong                      event_id = 0;
  datetime                   time = 0;
  datetime                   period = 0;
  int                        revision = 0;
  long                       actual_value = LONG_MIN;        // ppm; LONG_MIN = not set
  long                       prev_value = LONG_MIN;
  long                       revised_prev_value = LONG_MIN;
  long                       forecast_value = LONG_MIN;
  ENUM_CALENDAR_EVENT_IMPACT impact_type = CALENDAR_IMPACT_NA;

  bool   HasActualValue() const   { return actual_value != LONG_MIN; }
  bool   HasPreviousValue() const { return prev_value != LONG_MIN; }
  bool   HasRevisedValue() const  { return revised_prev_value != LONG_MIN; }
  bool   HasForecastValue() const { return forecast_value != LONG_MIN; }
  double GetActualValue() const   { return HasActualValue() ? actual_value / 1e6 : std::nan(""); }
  double GetPreviousValue() const { return HasPreviousValue() ? prev_value / 1e6 : std::nan(""); }
  double GetRevisedValue() const  { return HasRevisedValue() ? revised_prev_value / 1e6 : std::nan(""); }
  double GetForecastValue() const { return HasForecastValue() ? forecast_value / 1e6 : std::nan(""); }
};

struct MqlCalendarEvent {
  ulong                          id = 0;
  ENUM_CALENDAR_EVENT_TYPE       type = CALENDAR_TYPE_EVENT;
  ENUM_CALENDAR_EVENT_SECTOR     sector = CALENDAR_SECTOR_NONE;
  ENUM_CALENDAR_EVENT_FREQUENCY  frequency = CALENDAR_FREQUENCY_NONE;
  ENUM_CALENDAR_EVENT_TIMEMODE   time_mode = CALENDAR_TIMEMODE_DATETIME;
  ulong                          country_id = 0;
  ENUM_CALENDAR_EVENT_UNIT       unit = CALENDAR_UNIT_NONE;
  ENUM_CALENDAR_EVENT_IMPORTANCE importance = CALENDAR_IMPORTANCE_NONE;
  ENUM_CALENDAR_EVENT_MULTIPLIER multiplier = CALENDAR_MULTIPLIER_NONE;
  uint                           digits = 0;
  string                         source_url;
  string                         event_code;
  string                         name;
};

//--- predefined variables -------------------------------------------
// Backed by one function-local static (no cross-TU init-order issues);
// Sim::Reset() refreshes it from the config. Exposed as const references,
// so EA code can read but not assign them - as in MQL5.
namespace mql5shim {
struct Predefined {
  string          symbol = "XAUUSD-ECN";
  double          point = 0.01;
  int             digits = 2;
  ENUM_TIMEFRAMES period = PERIOD_M1;
};
inline Predefined& predefined() {
  static Predefined p;
  return p;
}
}  // namespace mql5shim

inline const string&          _Symbol = mql5shim::predefined().symbol;
inline const double&          _Point  = mql5shim::predefined().point;
inline const int&             _Digits = mql5shim::predefined().digits;
inline const ENUM_TIMEFRAMES& _Period = mql5shim::predefined().period;

#endif  // MQL5_SHIM_TYPES_H

//====================================================================
#ifndef MQL5_SHIM_TYPES_ONLY
#include "sim.h"
#ifndef MQL5_SHIM_API_H
#define MQL5_SHIM_API_H

//--- shim-internal helpers (not MQL5) -------------------------------
namespace mql5shim {

template <class T> struct dependent_false : std::false_type {};

struct FmtArg {
  enum Kind { INT, UINT, DBL, STR, BOOL } kind = INT;
  long long          i = 0;
  unsigned long long u = 0;
  double             d = 0;
  std::string        s;
  int                size = 8;   // sizeof the original argument
};

template <class T>
FmtArg make_arg(const T& v) {
  typedef typename std::decay<T>::type D;
  FmtArg a;
  if constexpr (std::is_same<D, bool>::value) {
    a.kind = FmtArg::BOOL; a.i = v ? 1 : 0; a.u = (unsigned long long)a.i; a.size = 1;
  } else if constexpr (std::is_enum<D>::value) {
    a.kind = FmtArg::INT; a.i = (long long)v; a.u = (unsigned long long)a.i; a.size = (int)sizeof(D);
  } else if constexpr (std::is_integral<D>::value && std::is_signed<D>::value) {
    a.kind = FmtArg::INT; a.i = (long long)v; a.u = (unsigned long long)a.i; a.size = (int)sizeof(D);
  } else if constexpr (std::is_integral<D>::value) {
    a.kind = FmtArg::UINT; a.u = (unsigned long long)v; a.i = (long long)a.u; a.size = (int)sizeof(D);
  } else if constexpr (std::is_floating_point<D>::value) {
    a.kind = FmtArg::DBL; a.d = (double)v; a.size = (int)sizeof(D);
  } else if constexpr (std::is_convertible<D, const char*>::value) {
    const char* p = v;
    a.kind = FmtArg::STR; a.s = p ? p : "";
  } else if constexpr (std::is_convertible<const T&, std::string>::value) {
    a.kind = FmtArg::STR; a.s = static_cast<const std::string&>(v);
  } else {
    static_assert(dependent_false<T>::value,
                  "unsupported argument type for Print/PrintFormat/StringFormat/Comment/Alert");
  }
  return a;
}

inline std::string double_text(double d, int size = 8) {
  if (std::isnan(d)) return "nan";
  if (std::isinf(d)) return d < 0 ? "-inf" : "inf";
  char buf[64];
  if (size == 4) {
    for (int prec = 6; prec <= 9; prec++) {
      std::snprintf(buf, sizeof buf, "%.*g", prec, d);
      if (std::strtof(buf, nullptr) == (float)d) break;
    }
  } else {
    for (int prec = 15; prec <= 17; prec++) {
      std::snprintf(buf, sizeof buf, "%.*g", prec, d);
      if (std::strtod(buf, nullptr) == d) break;
    }
  }
  std::string s(buf);
  if (s.find_first_of(".e") == std::string::npos) s += ".0";   // MQL5 prints 10.0, not 10
  return s;
}

inline std::string arg_text(const FmtArg& a) {
  switch (a.kind) {
    case FmtArg::BOOL: return a.i ? "true" : "false";
    case FmtArg::INT:  return std::to_string(a.i);
    case FmtArg::UINT: return std::to_string(a.u);
    case FmtArg::DBL:  return double_text(a.d, a.size);
    case FmtArg::STR:  return a.s;
  }
  return std::string();
}

inline long long arg_ll(const FmtArg& a) {
  switch (a.kind) {
    case FmtArg::DBL: return (long long)a.d;
    case FmtArg::STR: return 0;
    case FmtArg::UINT: return (long long)a.u;
    default: return a.i;
  }
}

inline unsigned long long arg_ull(const FmtArg& a) {
  switch (a.kind) {
    case FmtArg::DBL: return (unsigned long long)(long long)a.d;
    case FmtArg::STR: return 0;
    case FmtArg::UINT: return a.u;
    default: {
      unsigned long long v = (unsigned long long)a.i;
      if (a.size < 8) v &= (1ULL << (8 * a.size)) - 1;   // %u/%x of a negative int: 32-bit view
      return v;
    }
  }
}

inline double arg_dbl(const FmtArg& a) {
  switch (a.kind) {
    case FmtArg::DBL: return a.d;
    case FmtArg::STR: return 0.0;
    case FmtArg::UINT: return (double)a.u;
    default: return (double)a.i;
  }
}

template <class V>
void emit(std::string& out, const std::string& spec, V v) {
  int n = std::snprintf(nullptr, 0, spec.c_str(), v);
  if (n <= 0) return;
  std::string buf((size_t)n + 1, '\0');
  std::snprintf(&buf[0], buf.size(), spec.c_str(), v);
  buf.resize((size_t)n);
  out += buf;
}

// printf-style formatting driven by the real argument types: length
// modifiers (l, ll, I64, ...) are accepted and ignored, %s takes MQL strings.
inline std::string format(const std::string& fmt, const std::vector<FmtArg>& args) {
  std::string out;
  size_t ai = 0;
  const char* p = fmt.c_str();
  while (*p) {
    if (*p != '%') { out += *p++; continue; }
    p++;
    if (*p == '%') { out += '%'; p++; continue; }
    if (!*p) { out += '%'; break; }
    std::string spec = "%";
    while (*p && std::strchr("-+ #0", *p)) spec += *p++;
    if (*p == '*') {
      p++;
      int w = ai < args.size() ? (int)arg_ll(args[ai++]) : 0;
      if (w < 0) { spec += '-'; w = -w; }
      spec += std::to_string(w);
    } else {
      while (*p >= '0' && *p <= '9') spec += *p++;
    }
    if (*p == '.') {
      p++;
      spec += '.';
      if (*p == '*') {
        p++;
        int pr = ai < args.size() ? (int)arg_ll(args[ai++]) : 0;
        spec += std::to_string(pr < 0 ? 0 : pr);
      } else {
        while (*p >= '0' && *p <= '9') spec += *p++;
      }
    }
    for (;;) {   // length modifiers
      if (*p == 'h' || *p == 'l' || *p == 'L' || *p == 'q' || *p == 'j' || *p == 'z' || *p == 't' ||
          *p == 'w') { p++; continue; }
      if (*p == 'I') {
        if ((p[1] == '6' && p[2] == '4') || (p[1] == '3' && p[2] == '2')) p += 3; else p++;
        continue;
      }
      break;
    }
    const char conv = *p;
    if (!conv) break;
    p++;
    static const FmtArg missing;
    const bool have = ai < args.size();
    switch (conv) {
      case 'd': case 'i': {
        const FmtArg& a = have ? args[ai++] : missing;
        emit(out, spec + "lld", arg_ll(a));
        break;
      }
      case 'u': case 'x': case 'X': case 'o': {
        const FmtArg& a = have ? args[ai++] : missing;
        emit(out, spec + "ll" + conv, arg_ull(a));
        break;
      }
      case 'c': {
        const FmtArg& a = have ? args[ai++] : missing;
        emit(out, spec + "c", (int)arg_ll(a));
        break;
      }
      case 'e': case 'E': case 'f': case 'F': case 'g': case 'G': case 'a': case 'A': {
        const FmtArg& a = have ? args[ai++] : missing;
        emit(out, spec + conv, arg_dbl(a));
        break;
      }
      case 's': {
        const std::string text = have ? arg_text(args[ai++]) : std::string("(missed string parameter)");
        emit(out, spec + "s", text.c_str());
        break;
      }
      default:
        out += '%';
        out += conv;
        break;
    }
  }
  return out;
}

template <class... A>
std::vector<FmtArg> pack(const A&... args) {
  std::vector<FmtArg> v;
  v.reserve(sizeof...(A));
  (v.push_back(make_arg(args)), ...);
  return v;
}

template <class... A>
std::string concat(const A&... args) {
  std::string s;
  ((s += arg_text(make_arg(args))), ...);
  return s;
}

inline bool is_space(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }

inline const double* pow10_table() {
  static const double t[] = {1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8};
  return t;
}

}  // namespace mql5shim

//====================================================================
// Common functions
//====================================================================
template <class... A> void Print(const A&... args) { TheSim().LogPrint(mql5shim::concat(args...)); }

template <class... A>
string StringFormat(const string& format, const A&... args) {
  return string(mql5shim::format(format, mql5shim::pack(args...)));
}

template <class... A>
void PrintFormat(const string& format, const A&... args) {
  TheSim().LogPrint(mql5shim::format(format, mql5shim::pack(args...)));
}

template <class... A> void Comment(const A&... args) { TheSim().SetComment(mql5shim::concat(args...)); }
template <class... A> void Alert(const A&... args) { TheSim().LogAlert(mql5shim::concat(args...)); }

inline int  GetLastError() { return TheSim().lastError; }
inline void ResetLastError() { TheSim().lastError = 0; }
inline void ExpertRemove() { TheSim().RequestRemove(); }
inline bool IsStopped() { return TheSim().StopRequested(); }
inline void Sleep(int milliseconds) { TheSim().NoteSleep(milliseconds); }

inline uint  GetTickCount() { return (uint)TheSim().UptimeMs(); }
inline ulong GetTickCount64() { return (ulong)TheSim().UptimeMs(); }
inline ulong GetMicrosecondCount() { return (ulong)TheSim().UptimeMs() * 1000UL; }

template <class T> void ZeroMemory(T& variable) { variable = T(); }
template <class T, size_t N> void ZeroMemory(T (&array)[N]) { for (size_t i = 0; i < N; i++) array[i] = T(); }
template <class T> void ZeroMemory(MqlArray<T>& array) { for (auto& e : array.raw_()) e = T(); }

//--- predefined-variable accessors ----------------------------------
inline string          Symbol() { return _Symbol; }
inline ENUM_TIMEFRAMES Period() { return _Period; }
inline double          Point() { return _Point; }
inline int             Digits() { return _Digits; }

//====================================================================
// Arrays
//====================================================================
template <class T> int ArraySize(const MqlArray<T>& array) { return (int)array.raw_().size(); }
template <class T, size_t N> int ArraySize(const T (&)[N]) { return (int)N; }

template <class T>
int ArrayResize(MqlArray<T>& array, int new_size, int reserve_size = 0) {
  if (new_size < 0) return -1;
  array.raw_().resize((size_t)new_size);   // new elements are value-initialised
  return new_size;
}

template <class T> void ArrayFree(MqlArray<T>& array) { array.raw_().clear(); }
template <class T, size_t N> void ArrayFree(T (&)[N]) {}

template <class T, class V>
int ArrayInitialize(MqlArray<T>& array, V value) {
  for (auto& e : array.raw_()) e = (T)value;
  return (int)array.raw_().size();
}
template <class T, size_t N, class V>
int ArrayInitialize(T (&array)[N], V value) {
  for (size_t i = 0; i < N; i++) array[i] = (T)value;
  return (int)N;
}

//====================================================================
// Math
//====================================================================
inline double MathRound(double value) { return std::round(value); }
inline double MathFloor(double value) { return std::floor(value); }
inline double MathCeil(double value) { return std::ceil(value); }
inline double MathPow(double base, double exponent) { return std::pow(base, exponent); }
inline double MathSqrt(double value) { return std::sqrt(value); }
inline double MathLog(double value) { return std::log(value); }
inline double MathLog10(double value) { return std::log10(value); }
inline double MathExp(double value) { return std::exp(value); }
inline double MathMod(double value, double value2) { return std::fmod(value, value2); }
inline bool   MathIsValidNumber(double number) { return std::isfinite(number); }

template <class T, class = typename std::enable_if<std::is_arithmetic<T>::value>::type>
T MathAbs(T value) {
  if constexpr (std::is_unsigned<T>::value) return value;
  else return value < 0 ? (T)(-value) : value;
}

// The result has the "larger" of the two argument types, as in MQL5.
template <class A, class B,
          class = typename std::enable_if<std::is_arithmetic<A>::value && std::is_arithmetic<B>::value>::type>
typename std::common_type<A, B>::type MathMax(A value1, B value2) {
  typedef typename std::common_type<A, B>::type R;
  const R a = (R)value1, b = (R)value2;
  return a > b ? a : b;
}
template <class A, class B,
          class = typename std::enable_if<std::is_arithmetic<A>::value && std::is_arithmetic<B>::value>::type>
typename std::common_type<A, B>::type MathMin(A value1, B value2) {
  typedef typename std::common_type<A, B>::type R;
  const R a = (R)value1, b = (R)value2;
  return a < b ? a : b;
}

inline double NormalizeDouble(double value, int digits) {
  if (digits < 0) digits = 0;
  if (digits > 8) digits = 8;
  const double p = mql5shim::pow10_table()[digits];
  return std::round(value * p) / p;
}

//====================================================================
// Conversion + string functions
//====================================================================
inline string DoubleToString(double value, int digits = 8) {
  char buf[512];
  if (digits < 0) {
    std::snprintf(buf, sizeof buf, "%.*e", digits < -16 ? 16 : -digits, value);
  } else {
    std::snprintf(buf, sizeof buf, "%.*f", digits > 16 ? 16 : digits, value);
  }
  return string(buf);
}

inline string IntegerToString(long number, int str_len = 0, ushort fill_symbol = ' ') {
  std::string s = std::to_string(number);
  if (str_len > (int)s.size()) s.insert(0, (size_t)str_len - s.size(), (char)fill_symbol);
  return string(s);
}

inline long   StringToInteger(const string& value) { return std::strtol(value.c_str(), nullptr, 10); }
inline double StringToDouble(const string& value) { return std::strtod(value.c_str(), nullptr); }

inline int StringLen(const string& string_value) { return (int)string_value.size(); }

inline string StringSubstr(const string& string_value, int start_pos, int length = -1) {
  if (start_pos < 0) start_pos = 0;
  if ((size_t)start_pos >= string_value.size() || length == 0) return string();
  if (length < 0) return string(string_value.substr((size_t)start_pos));
  return string(string_value.substr((size_t)start_pos, (size_t)length));
}

inline int StringFind(const string& string_value, const string& match_substring, int start_pos = 0) {
  if (start_pos < 0) start_pos = 0;
  const size_t pos = string_value.find(match_substring, (size_t)start_pos);
  return pos == std::string::npos ? -1 : (int)pos;
}

inline int StringReplace(string& str, const string& find, const string& replacement) {
  if (find.empty()) return -1;
  int count = 0;
  size_t pos = 0;
  while ((pos = str.find(find, pos)) != std::string::npos) {
    str.replace(pos, find.size(), replacement);
    pos += replacement.size();
    count++;
  }
  return count;
}

inline int StringTrimLeft(string& string_var) {
  size_t n = 0;
  while (n < string_var.size() && mql5shim::is_space(string_var[n])) n++;
  string_var.erase(0, n);
  return (int)n;
}

inline int StringTrimRight(string& string_var) {
  size_t n = 0;
  while (n < string_var.size() && mql5shim::is_space(string_var[string_var.size() - 1 - n])) n++;
  string_var.erase(string_var.size() - n);
  return (int)n;
}

inline bool StringToUpper(string& string_var) {
  for (auto& c : string_var) c = (char)std::toupper((unsigned char)c);
  return true;
}

inline bool StringToLower(string& string_var) {
  for (auto& c : string_var) c = (char)std::tolower((unsigned char)c);
  return true;
}

inline int StringSplit(const string& string_value, const ushort separator, MqlArray<string>& result) {
  result.raw_().clear();
  if (string_value.empty()) return 0;
  size_t start = 0;
  for (;;) {
    const size_t pos = string_value.find((char)separator, start);
    if (pos == std::string::npos) {
      result.raw_().push_back(string(string_value.substr(start)));
      break;
    }
    result.raw_().push_back(string(string_value.substr(start, pos - start)));
    start = pos + 1;
  }
  return (int)result.raw_().size();
}

inline ushort StringGetCharacter(const string& string_value, int pos) {
  if (pos < 0 || (size_t)pos >= string_value.size()) return 0;
  return (ushort)(unsigned char)string_value[(size_t)pos];
}

//====================================================================
// Date and time
//====================================================================
inline bool TimeToStruct(const datetime dt, MqlDateTime& dt_struct) {
  int y, mo, d, h, mi, s, dow, doy;
  sim_split_time_(dt, y, mo, d, h, mi, s, dow, doy);
  dt_struct.year = y; dt_struct.mon = mo; dt_struct.day = d;
  dt_struct.hour = h; dt_struct.min = mi; dt_struct.sec = s;
  dt_struct.day_of_week = dow; dt_struct.day_of_year = doy;
  return true;
}

inline datetime StructToTime(const MqlDateTime& dt_struct) {
  return sim_epoch_(dt_struct.year, dt_struct.mon, dt_struct.day, dt_struct.hour, dt_struct.min,
                    dt_struct.sec);
}

inline datetime TimeCurrent() { return TheSim().Now(); }
inline datetime TimeCurrent(MqlDateTime& dt_struct) { datetime t = TimeCurrent(); TimeToStruct(t, dt_struct); return t; }
inline datetime TimeTradeServer() { return TheSim().Now(); }
inline datetime TimeTradeServer(MqlDateTime& dt_struct) { datetime t = TimeTradeServer(); TimeToStruct(t, dt_struct); return t; }
inline datetime TimeGMT() { return TheSim().Now() - TheSim().cfg.gmt_offset_sec; }
inline datetime TimeGMT(MqlDateTime& dt_struct) { datetime t = TimeGMT(); TimeToStruct(t, dt_struct); return t; }
inline datetime TimeLocal() { return TimeGMT() + TheSim().cfg.local_offset_sec; }
inline datetime TimeLocal(MqlDateTime& dt_struct) { datetime t = TimeLocal(); TimeToStruct(t, dt_struct); return t; }

inline string TimeToString(datetime value, int mode = TIME_DATE | TIME_MINUTES) {
  if ((mode & (TIME_DATE | TIME_MINUTES | TIME_SECONDS)) == 0) mode = TIME_DATE | TIME_MINUTES;
  MqlDateTime d;
  TimeToStruct(value, d);
  char buf[64];
  std::string out;
  if (mode & TIME_DATE) {
    std::snprintf(buf, sizeof buf, "%04d.%02d.%02d", d.year, d.mon, d.day);
    out += buf;
  }
  if (mode & (TIME_MINUTES | TIME_SECONDS)) {
    if (!out.empty()) out += ' ';
    if (mode & TIME_SECONDS) std::snprintf(buf, sizeof buf, "%02d:%02d:%02d", d.hour, d.min, d.sec);
    else std::snprintf(buf, sizeof buf, "%02d:%02d", d.hour, d.min);
    out += buf;
  }
  return string(out);
}

// "yyyy.mm.dd [hh:mi[:ss]]", "dd.mm.yyyy ...", or "hh:mi[:ss]" (today, server time)
inline datetime StringToTime(const string& time_string) {
  const char* p = time_string.c_str();
  int a = 0, b = 0, c = 0, n = 0;
  int y = 0, mo = 0, d = 0, h = 0, mi = 0, s = 0;
  bool have_date = false;
  if (std::sscanf(p, " %d.%d.%d%n", &a, &b, &c, &n) == 3 || std::sscanf(p, " %d-%d-%d%n", &a, &b, &c, &n) == 3 ||
      std::sscanf(p, " %d/%d/%d%n", &a, &b, &c, &n) == 3) {
    have_date = true;
    if (a > 31) { y = a; mo = b; d = c; } else { d = a; mo = b; y = c; }
    p += n;
  }
  if (!have_date) {
    MqlDateTime now;
    TimeToStruct(TheSim().Now(), now);
    y = now.year; mo = now.mon; d = now.day;
  }
  const int got = std::sscanf(p, " %d:%d:%d", &h, &mi, &s);
  if (got < 2) { h = 0; mi = 0; s = 0; }
  if (got == 2) s = 0;
  if (!have_date && got < 2) return 0;
  return sim_epoch_(y, mo, d, h, mi, s);
}

//====================================================================
// Timer, global variables, chart no-ops
//====================================================================
inline bool EventSetTimer(int seconds) { return TheSim().SetTimerMs((long long)seconds * 1000); }
inline bool EventSetMillisecondTimer(int milliseconds) { return TheSim().SetTimerMs(milliseconds); }
inline void EventKillTimer() { TheSim().SetTimerMs(0); }

inline datetime GlobalVariableSet(const string& name, double value) {
  TheSim().globalVariables[name] = value;
  return TheSim().Now();
}
inline bool GlobalVariableCheck(const string& name) { return TheSim().globalVariables.count(name) != 0; }
inline bool GlobalVariableGet(const string& name, double& double_var) {
  Sim& s = TheSim();
  auto it = s.globalVariables.find(name);
  if (it == s.globalVariables.end()) { s.lastError = ERR_GLOBALVARIABLE_NOT_FOUND; return false; }
  double_var = it->second;
  return true;
}
inline double GlobalVariableGet(const string& name) {
  double v = 0;
  GlobalVariableGet(name, v);
  return v;
}
inline bool GlobalVariableDel(const string& name) {
  Sim& s = TheSim();
  if (s.globalVariables.erase(name) == 0) { s.lastError = ERR_GLOBALVARIABLE_NOT_FOUND; return false; }
  return true;
}

inline long ChartID() { return 1; }
inline void ChartRedraw(long chart_id = 0) {}
inline int  ObjectsDeleteAll(long chart_id, const string& prefix, int sub_window = -1, int object_type = -1) { return 0; }
inline int  ObjectsDeleteAll(long chart_id, int sub_window = -1, int type = -1) { return 0; }

//====================================================================
// Environment: terminal, program, account
//====================================================================
inline int TerminalInfoInteger(ENUM_TERMINAL_INFO_INTEGER property_id) {
  const SimConfig& c = TheSim().cfg;
  switch (property_id) {
    case TERMINAL_BUILD: return c.terminal_build;
    case TERMINAL_CONNECTED: return c.terminal_connected ? 1 : 0;
    case TERMINAL_TRADE_ALLOWED: return c.terminal_trade_allowed ? 1 : 0;
    case TERMINAL_DLLS_ALLOWED: return 0;
  }
  return 0;
}

inline int MQLInfoInteger(ENUM_MQL_INFO_INTEGER property_id) {
  const SimConfig& c = TheSim().cfg;
  switch (property_id) {
    case MQL_TRADE_ALLOWED: return c.mql_trade_allowed ? 1 : 0;
    case MQL_TESTER: return c.tester ? 1 : 0;
    case MQL_PROGRAM_TYPE: return 2;   // PROGRAM_EXPERT
    case MQL_OPTIMIZATION: case MQL_VISUAL_MODE: case MQL_DEBUG: case MQL_PROFILER:
    case MQL_DLLS_ALLOWED: return 0;
  }
  return 0;
}

inline string MQLInfoString(ENUM_MQL_INFO_STRING property_id) {
  return property_id == MQL_PROGRAM_NAME ? TheSim().cfg.program_name : string();
}

inline double AccountInfoDouble(ENUM_ACCOUNT_INFO_DOUBLE property_id) {
  Sim& s = TheSim();
  switch (property_id) {
    case ACCOUNT_BALANCE: return s.balance;
    case ACCOUNT_CREDIT: return 0.0;
    case ACCOUNT_PROFIT: return s.FloatingProfit();
    case ACCOUNT_EQUITY: return s.Equity();
    case ACCOUNT_MARGIN: return s.Margin();
    case ACCOUNT_MARGIN_FREE: return s.FreeMargin();
    case ACCOUNT_MARGIN_LEVEL: { const double m = s.Margin(); return m > 0 ? s.Equity() / m * 100.0 : 0.0; }
    case ACCOUNT_MARGIN_SO_CALL: case ACCOUNT_MARGIN_SO_SO: return 0.0;
  }
  return 0.0;
}

inline long AccountInfoInteger(ENUM_ACCOUNT_INFO_INTEGER property_id) {
  const SimConfig& c = TheSim().cfg;
  switch (property_id) {
    case ACCOUNT_LOGIN: return c.login;
    case ACCOUNT_TRADE_MODE: return c.account_trade_mode;
    case ACCOUNT_LEVERAGE: return c.leverage;
    case ACCOUNT_LIMIT_ORDERS: return c.limit_orders;
    case ACCOUNT_MARGIN_MODE: return c.hedging ? ACCOUNT_MARGIN_MODE_RETAIL_HEDGING : ACCOUNT_MARGIN_MODE_RETAIL_NETTING;
    case ACCOUNT_TRADE_ALLOWED: return c.account_trade_allowed ? 1 : 0;
    case ACCOUNT_TRADE_EXPERT: return c.account_trade_expert ? 1 : 0;
    case ACCOUNT_MARGIN_SO_MODE: return ACCOUNT_STOPOUT_MODE_PERCENT;
    case ACCOUNT_CURRENCY_DIGITS: return 2;
  }
  return 0;
}

inline string AccountInfoString(ENUM_ACCOUNT_INFO_STRING property_id) {
  const SimConfig& c = TheSim().cfg;
  switch (property_id) {
    case ACCOUNT_NAME: return c.account_name;
    case ACCOUNT_COMPANY: return c.company;
    case ACCOUNT_SERVER: return c.server;
    case ACCOUNT_CURRENCY: return c.currency;
  }
  return string();
}

//====================================================================
// Market info
//====================================================================
inline bool SymbolInfoDouble(const string& name, ENUM_SYMBOL_INFO_DOUBLE prop_id, double& double_var) {
  Sim& s = TheSim();
  double_var = 0.0;
  if (!s.SymbolKnown(name)) { s.lastError = ERR_MARKET_UNKNOWN_SYMBOL; return false; }
  const SimConfig& c = s.cfg;
  switch (prop_id) {
    case SYMBOL_BID: double_var = s.Bid(); return true;
    case SYMBOL_ASK: double_var = s.Ask(); return true;
    case SYMBOL_LAST: double_var = 0.0; return true;
    case SYMBOL_POINT: double_var = c.point; return true;
    case SYMBOL_TRADE_TICK_SIZE: double_var = c.tick_size; return true;
    case SYMBOL_TRADE_TICK_VALUE: case SYMBOL_TRADE_TICK_VALUE_PROFIT: case SYMBOL_TRADE_TICK_VALUE_LOSS:
      double_var = c.tick_value; return true;
    case SYMBOL_TRADE_CONTRACT_SIZE: double_var = c.contract_size; return true;
    case SYMBOL_VOLUME_MIN: double_var = c.volume_min; return true;
    case SYMBOL_VOLUME_MAX: double_var = c.volume_max; return true;
    case SYMBOL_VOLUME_STEP: double_var = c.volume_step; return true;
    case SYMBOL_VOLUME_LIMIT: double_var = c.volume_limit; return true;
    case SYMBOL_SWAP_LONG: case SYMBOL_SWAP_SHORT: case SYMBOL_MARGIN_INITIAL:
    case SYMBOL_MARGIN_MAINTENANCE: double_var = 0.0; return true;
  }
  s.lastError = ERR_INVALID_PARAMETER;
  return false;
}
inline double SymbolInfoDouble(const string& name, ENUM_SYMBOL_INFO_DOUBLE prop_id) {
  double v = 0.0;
  SymbolInfoDouble(name, prop_id, v);
  return v;
}

inline bool SymbolInfoInteger(const string& name, ENUM_SYMBOL_INFO_INTEGER prop_id, long& long_var) {
  Sim& s = TheSim();
  long_var = 0;
  if (!s.SymbolKnown(name)) {
    s.lastError = ERR_MARKET_UNKNOWN_SYMBOL;
    return prop_id == SYMBOL_EXIST;   // "does not exist" is a valid answer
  }
  const SimConfig& c = s.cfg;
  switch (prop_id) {
    case SYMBOL_SELECT: case SYMBOL_VISIBLE: case SYMBOL_EXIST: case SYMBOL_SPREAD_FLOAT: long_var = 1; return true;
    case SYMBOL_TIME: long_var = (long)s.LastTick().time; return true;
    case SYMBOL_TIME_MSC: long_var = s.LastTick().time_msc; return true;
    case SYMBOL_DIGITS: long_var = c.digits; return true;
    case SYMBOL_SPREAD: long_var = c.point > 0 ? std::lround((s.Ask() - s.Bid()) / c.point) : 0; return true;
    case SYMBOL_TRADE_CALC_MODE: long_var = 0; return true;
    case SYMBOL_TRADE_MODE: long_var = c.trade_mode; return true;
    case SYMBOL_TRADE_STOPS_LEVEL: long_var = c.stops_level_points; return true;
    case SYMBOL_TRADE_FREEZE_LEVEL: long_var = c.freeze_level_points; return true;
    case SYMBOL_TRADE_EXEMODE: long_var = c.trade_exemode; return true;
    case SYMBOL_EXPIRATION_MODE: long_var = c.expiration_mode; return true;
    case SYMBOL_FILLING_MODE: long_var = c.filling_mode; return true;
    case SYMBOL_ORDER_MODE: long_var = c.order_mode; return true;
  }
  s.lastError = ERR_INVALID_PARAMETER;
  return false;
}
inline long SymbolInfoInteger(const string& name, ENUM_SYMBOL_INFO_INTEGER prop_id) {
  long v = 0;
  SymbolInfoInteger(name, prop_id, v);
  return v;
}

inline bool SymbolInfoString(const string& name, ENUM_SYMBOL_INFO_STRING prop_id, string& string_var) {
  Sim& s = TheSim();
  string_var = "";
  if (!s.SymbolKnown(name)) { s.lastError = ERR_MARKET_UNKNOWN_SYMBOL; return false; }
  const SimConfig& c = s.cfg;
  switch (prop_id) {
    case SYMBOL_DESCRIPTION: string_var = c.description; return true;
    case SYMBOL_PATH: string_var = "Sim\\" + c.symbol; return true;
    case SYMBOL_CURRENCY_BASE: string_var = c.currency_base; return true;
    case SYMBOL_CURRENCY_PROFIT: string_var = c.currency_profit; return true;
    case SYMBOL_CURRENCY_MARGIN: string_var = c.currency_margin; return true;
  }
  s.lastError = ERR_INVALID_PARAMETER;
  return false;
}
inline string SymbolInfoString(const string& name, ENUM_SYMBOL_INFO_STRING prop_id) {
  string v;
  SymbolInfoString(name, prop_id, v);
  return v;
}

inline bool SymbolInfoTick(const string& symbol, MqlTick& tick) {
  Sim& s = TheSim();
  if (!s.SymbolKnown(symbol)) { s.lastError = ERR_MARKET_UNKNOWN_SYMBOL; return false; }
  if (!s.HaveTick()) return false;
  tick = s.LastTick();
  return true;
}

inline bool SymbolInfoSessionTrade(const string& name, ENUM_DAY_OF_WEEK day_of_week, uint session_index,
                                   datetime& from, datetime& to) {
  Sim& s = TheSim();
  if (!s.SymbolKnown(name)) { s.lastError = ERR_MARKET_UNKNOWN_SYMBOL; return false; }
  if ((int)day_of_week < 0 || (int)day_of_week > 6) return false;
  const std::vector<SimSession>& v = s.cfg.sessions[(int)day_of_week];
  if (session_index >= v.size()) return false;
  from = v[session_index].from;
  to = v[session_index].to;
  return true;
}

inline bool SymbolSelect(const string& name, bool select) {
  Sim& s = TheSim();
  if (!s.SymbolKnown(name)) { s.lastError = ERR_MARKET_UNKNOWN_SYMBOL; return false; }
  return true;
}

//====================================================================
// Trade functions
//====================================================================
inline bool OrderSend(const MqlTradeRequest& request, MqlTradeResult& result) { return TheSim().Send(request, result); }
inline bool OrderCheck(const MqlTradeRequest& request, MqlTradeCheckResult& result) { return TheSim().Check(request, result); }

inline bool OrderCalcMargin(ENUM_ORDER_TYPE action, const string& symbol, double volume, double price, double& margin) {
  Sim& s = TheSim();
  margin = 0.0;
  if (!s.SymbolKnown(symbol)) { s.lastError = ERR_MARKET_UNKNOWN_SYMBOL; return false; }
  if (action != ORDER_TYPE_BUY && action != ORDER_TYPE_SELL) { s.lastError = ERR_INVALID_PARAMETER; return false; }
  if (!(volume > 0) || !(price > 0)) { s.lastError = ERR_INVALID_PARAMETER; return false; }
  margin = s.MarginFor(volume, price);
  return true;
}

inline bool OrderCalcProfit(ENUM_ORDER_TYPE action, const string& symbol, double volume, double price_open,
                            double price_close, double& profit) {
  Sim& s = TheSim();
  profit = 0.0;
  if (!s.SymbolKnown(symbol)) { s.lastError = ERR_MARKET_UNKNOWN_SYMBOL; return false; }
  if (action != ORDER_TYPE_BUY && action != ORDER_TYPE_SELL) { s.lastError = ERR_INVALID_PARAMETER; return false; }
  profit = s.ProfitFor(action == ORDER_TYPE_BUY, price_open, price_close, volume);
  return true;
}

//--- pending orders -------------------------------------------------
inline int   OrdersTotal() { return TheSim().OrdersVisible(); }
inline ulong OrderGetTicket(int index) {
  Sim& s = TheSim();
  const SimOrder* o = s.OrderVisibleAt(index);
  return s.SelectOrder(o) ? o->ticket : 0;
}
inline bool OrderSelect(ulong ticket) {
  Sim& s = TheSim();
  return s.SelectOrder(s.OrderVisibleByTicket(ticket));
}

namespace mql5shim {
inline bool order_integer(const SimOrder& o, ENUM_ORDER_PROPERTY_INTEGER id, long& v) {
  switch (id) {
    case ORDER_TICKET: v = (long)o.ticket; return true;
    case ORDER_TIME_SETUP: v = (long)o.time_setup; return true;
    case ORDER_TYPE: v = o.type; return true;
    case ORDER_STATE: v = o.state; return true;
    case ORDER_TIME_EXPIRATION: v = (long)o.expiration; return true;
    case ORDER_TIME_DONE: v = (long)o.time_done; return true;
    case ORDER_TIME_SETUP_MSC: v = (long)o.time_setup_msc; return true;
    case ORDER_TIME_DONE_MSC: v = (long)o.time_done_msc; return true;
    case ORDER_TYPE_FILLING: v = o.type_filling; return true;
    case ORDER_TYPE_TIME: v = o.type_time; return true;
    case ORDER_MAGIC: v = (long)o.magic; return true;
    case ORDER_REASON: v = o.reason; return true;
    case ORDER_POSITION_ID: v = (long)o.position_id; return true;
    case ORDER_POSITION_BY_ID: v = (long)o.position_by_id; return true;
  }
  return false;
}
inline bool order_double(const SimOrder& o, ENUM_ORDER_PROPERTY_DOUBLE id, double& v) {
  switch (id) {
    case ORDER_VOLUME_INITIAL: v = o.volume_initial; return true;
    case ORDER_VOLUME_CURRENT: v = o.volume_current; return true;
    case ORDER_PRICE_OPEN: v = o.price_open; return true;
    case ORDER_SL: v = o.sl; return true;
    case ORDER_TP: v = o.tp; return true;
    case ORDER_PRICE_CURRENT: v = o.price_current; return true;
    case ORDER_PRICE_STOPLIMIT: v = o.price_stoplimit; return true;
  }
  return false;
}
inline bool order_string(const SimOrder& o, ENUM_ORDER_PROPERTY_STRING id, string& v) {
  switch (id) {
    case ORDER_SYMBOL: v = o.symbol; return true;
    case ORDER_COMMENT: v = o.comment; return true;
    case ORDER_EXTERNAL_ID: v = ""; return true;
  }
  return false;
}
inline const SimOrder* selected_order() {
  Sim& s = TheSim();
  if (!s.selOrderOk) { s.lastError = ERR_TRADE_ORDER_NOT_FOUND; return nullptr; }
  return &s.selOrder;
}
inline const SimPosition* selected_position() {
  Sim& s = TheSim();
  if (!s.selPositionOk) { s.lastError = ERR_TRADE_POSITION_NOT_FOUND; return nullptr; }
  return &s.selPosition;
}
}  // namespace mql5shim

inline bool OrderGetInteger(ENUM_ORDER_PROPERTY_INTEGER property_id, long& long_var) {
  long_var = 0;
  const SimOrder* o = mql5shim::selected_order();
  return o && mql5shim::order_integer(*o, property_id, long_var);
}
inline long OrderGetInteger(ENUM_ORDER_PROPERTY_INTEGER property_id) { long v = 0; OrderGetInteger(property_id, v); return v; }
inline bool OrderGetDouble(ENUM_ORDER_PROPERTY_DOUBLE property_id, double& double_var) {
  double_var = 0.0;
  const SimOrder* o = mql5shim::selected_order();
  return o && mql5shim::order_double(*o, property_id, double_var);
}
inline double OrderGetDouble(ENUM_ORDER_PROPERTY_DOUBLE property_id) { double v = 0; OrderGetDouble(property_id, v); return v; }
inline bool OrderGetString(ENUM_ORDER_PROPERTY_STRING property_id, string& string_var) {
  string_var = "";
  const SimOrder* o = mql5shim::selected_order();
  return o && mql5shim::order_string(*o, property_id, string_var);
}
inline string OrderGetString(ENUM_ORDER_PROPERTY_STRING property_id) { string v; OrderGetString(property_id, v); return v; }

//--- positions ------------------------------------------------------
inline int   PositionsTotal() { return TheSim().PositionsVisible(); }
inline ulong PositionGetTicket(int index) {
  Sim& s = TheSim();
  const SimPosition* p = s.PositionVisibleAt(index);
  return s.SelectPosition(p) ? p->ticket : 0;
}
inline string PositionGetSymbol(int index) {
  Sim& s = TheSim();
  const SimPosition* p = s.PositionVisibleAt(index);
  return s.SelectPosition(p) ? p->symbol : string();
}
inline bool PositionSelectByTicket(ulong ticket) {
  Sim& s = TheSim();
  return s.SelectPosition(s.PositionVisibleByTicket(ticket));
}
inline bool PositionSelect(const string& symbol) {
  Sim& s = TheSim();
  if (!s.SymbolKnown(symbol)) { s.selPositionOk = false; s.lastError = ERR_TRADE_POSITION_NOT_FOUND; return false; }
  return s.SelectPosition(s.PositionVisibleAt(0));
}

inline bool PositionGetInteger(ENUM_POSITION_PROPERTY_INTEGER property_id, long& long_var) {
  long_var = 0;
  const SimPosition* p = mql5shim::selected_position();
  if (!p) return false;
  switch (property_id) {
    case POSITION_TICKET: long_var = (long)p->ticket; return true;
    case POSITION_TIME: long_var = (long)p->time; return true;
    case POSITION_TIME_MSC: long_var = (long)p->time_msc; return true;
    case POSITION_TIME_UPDATE: long_var = (long)p->time_update; return true;
    case POSITION_TIME_UPDATE_MSC: long_var = (long)p->time_update_msc; return true;
    case POSITION_TYPE: long_var = p->type; return true;
    case POSITION_MAGIC: long_var = (long)p->magic; return true;
    case POSITION_IDENTIFIER: long_var = (long)p->identifier; return true;
    case POSITION_REASON: long_var = p->reason; return true;
  }
  return false;
}
inline long PositionGetInteger(ENUM_POSITION_PROPERTY_INTEGER property_id) { long v = 0; PositionGetInteger(property_id, v); return v; }

inline bool PositionGetDouble(ENUM_POSITION_PROPERTY_DOUBLE property_id, double& double_var) {
  double_var = 0.0;
  const SimPosition* p = mql5shim::selected_position();
  if (!p) return false;
  switch (property_id) {
    case POSITION_VOLUME: double_var = p->volume; return true;
    case POSITION_PRICE_OPEN: double_var = p->price_open; return true;
    case POSITION_SL: double_var = p->sl; return true;
    case POSITION_TP: double_var = p->tp; return true;
    case POSITION_PRICE_CURRENT: double_var = p->price_current; return true;
    case POSITION_SWAP: double_var = p->swap; return true;
    case POSITION_PROFIT: double_var = p->profit; return true;
  }
  return false;
}
inline double PositionGetDouble(ENUM_POSITION_PROPERTY_DOUBLE property_id) { double v = 0; PositionGetDouble(property_id, v); return v; }

inline bool PositionGetString(ENUM_POSITION_PROPERTY_STRING property_id, string& string_var) {
  string_var = "";
  const SimPosition* p = mql5shim::selected_position();
  if (!p) return false;
  switch (property_id) {
    case POSITION_SYMBOL: string_var = p->symbol; return true;
    case POSITION_COMMENT: string_var = p->comment; return true;
    case POSITION_EXTERNAL_ID: string_var = ""; return true;
  }
  return false;
}
inline string PositionGetString(ENUM_POSITION_PROPERTY_STRING property_id) { string v; PositionGetString(property_id, v); return v; }

//--- history --------------------------------------------------------
inline bool HistorySelect(datetime from_date, datetime to_date) { return TheSim().HistorySelectRange(from_date, to_date); }
inline bool HistorySelectByPosition(long position_id) { return TheSim().HistorySelectPosition((ulong)position_id); }

inline int   HistoryDealsTotal() { return (int)TheSim().selDeals.size(); }
inline ulong HistoryDealGetTicket(int index) {
  const std::vector<ulong>& v = TheSim().selDeals;
  return (index >= 0 && (size_t)index < v.size()) ? v[(size_t)index] : 0;
}
inline bool HistoryDealSelect(ulong ticket) { return TheSim().HistorySelectDeal(ticket); }

inline bool HistoryDealGetInteger(ulong ticket_number, ENUM_DEAL_PROPERTY_INTEGER property_id, long& long_var) {
  long_var = 0;
  const SimDeal* d = TheSim().DealForGetter(ticket_number);
  if (!d) return false;
  switch (property_id) {
    case DEAL_TICKET: long_var = (long)d->ticket; return true;
    case DEAL_ORDER: long_var = (long)d->order; return true;
    case DEAL_TIME: long_var = (long)d->time; return true;
    case DEAL_TIME_MSC: long_var = (long)d->time_msc; return true;
    case DEAL_TYPE: long_var = d->type; return true;
    case DEAL_ENTRY: long_var = d->entry; return true;
    case DEAL_MAGIC: long_var = (long)d->magic; return true;
    case DEAL_REASON: long_var = d->reason; return true;
    case DEAL_POSITION_ID: long_var = (long)d->position_id; return true;
  }
  return false;
}
inline long HistoryDealGetInteger(ulong ticket_number, ENUM_DEAL_PROPERTY_INTEGER property_id) {
  long v = 0;
  HistoryDealGetInteger(ticket_number, property_id, v);
  return v;
}

inline bool HistoryDealGetDouble(ulong ticket_number, ENUM_DEAL_PROPERTY_DOUBLE property_id, double& double_var) {
  double_var = 0.0;
  const SimDeal* d = TheSim().DealForGetter(ticket_number);
  if (!d) return false;
  switch (property_id) {
    case DEAL_VOLUME: double_var = d->volume; return true;
    case DEAL_PRICE: double_var = d->price; return true;
    case DEAL_COMMISSION: double_var = d->commission; return true;
    case DEAL_SWAP: double_var = d->swap; return true;
    case DEAL_PROFIT: double_var = d->profit; return true;
    case DEAL_FEE: double_var = d->fee; return true;
    case DEAL_SL: double_var = d->sl; return true;
    case DEAL_TP: double_var = d->tp; return true;
  }
  return false;
}
inline double HistoryDealGetDouble(ulong ticket_number, ENUM_DEAL_PROPERTY_DOUBLE property_id) {
  double v = 0;
  HistoryDealGetDouble(ticket_number, property_id, v);
  return v;
}

inline bool HistoryDealGetString(ulong ticket_number, ENUM_DEAL_PROPERTY_STRING property_id, string& string_var) {
  string_var = "";
  const SimDeal* d = TheSim().DealForGetter(ticket_number);
  if (!d) return false;
  switch (property_id) {
    case DEAL_SYMBOL: string_var = d->symbol; return true;
    case DEAL_COMMENT: string_var = d->comment; return true;
    case DEAL_EXTERNAL_ID: string_var = ""; return true;
  }
  return false;
}
inline string HistoryDealGetString(ulong ticket_number, ENUM_DEAL_PROPERTY_STRING property_id) {
  string v;
  HistoryDealGetString(ticket_number, property_id, v);
  return v;
}

inline int   HistoryOrdersTotal() { return (int)TheSim().selHistoryOrders.size(); }
inline ulong HistoryOrderGetTicket(int index) {
  const std::vector<ulong>& v = TheSim().selHistoryOrders;
  return (index >= 0 && (size_t)index < v.size()) ? v[(size_t)index] : 0;
}
inline bool HistoryOrderSelect(ulong ticket) { return TheSim().HistorySelectOrder(ticket); }

inline bool HistoryOrderGetInteger(ulong ticket_number, ENUM_ORDER_PROPERTY_INTEGER property_id, long& long_var) {
  long_var = 0;
  const SimOrder* o = TheSim().HistoryOrderForGetter(ticket_number);
  return o && mql5shim::order_integer(*o, property_id, long_var);
}
inline long HistoryOrderGetInteger(ulong ticket_number, ENUM_ORDER_PROPERTY_INTEGER property_id) {
  long v = 0;
  HistoryOrderGetInteger(ticket_number, property_id, v);
  return v;
}
inline bool HistoryOrderGetDouble(ulong ticket_number, ENUM_ORDER_PROPERTY_DOUBLE property_id, double& double_var) {
  double_var = 0.0;
  const SimOrder* o = TheSim().HistoryOrderForGetter(ticket_number);
  return o && mql5shim::order_double(*o, property_id, double_var);
}
inline double HistoryOrderGetDouble(ulong ticket_number, ENUM_ORDER_PROPERTY_DOUBLE property_id) {
  double v = 0;
  HistoryOrderGetDouble(ticket_number, property_id, v);
  return v;
}
inline bool HistoryOrderGetString(ulong ticket_number, ENUM_ORDER_PROPERTY_STRING property_id, string& string_var) {
  string_var = "";
  const SimOrder* o = TheSim().HistoryOrderForGetter(ticket_number);
  return o && mql5shim::order_string(*o, property_id, string_var);
}
inline string HistoryOrderGetString(ulong ticket_number, ENUM_ORDER_PROPERTY_STRING property_id) {
  string v;
  HistoryOrderGetString(ticket_number, property_id, v);
  return v;
}

//====================================================================
// Economic calendar (events are injected with Sim::AddCalendarEvent)
//====================================================================
inline int CalendarValueHistory(MqlArray<MqlCalendarValue>& values, datetime datetime_from, datetime datetime_to = 0,
                                const string country_code = NULL, const string currency = NULL) {
  values.raw_().clear();
  for (const SimCalendarItem& it : TheSim().calendar) {
    if (it.value.time < datetime_from) continue;
    if (datetime_to != 0 && it.value.time > datetime_to) continue;
    if (!country_code.empty() && it.country_code != country_code) continue;
    if (!currency.empty() && it.currency != currency) continue;
    values.raw_().push_back(it.value);
  }
  return (int)values.raw_().size();
}

inline bool CalendarEventById(ulong event_id, MqlCalendarEvent& event) {
  for (const SimCalendarItem& it : TheSim().calendar) {
    if (it.event.id == event_id) { event = it.event; return true; }
  }
  return false;
}

#endif  // MQL5_SHIM_API_H
#endif  // !MQL5_SHIM_TYPES_ONLY
