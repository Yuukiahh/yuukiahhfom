// mt5sim_ea.h - included (only) by the translated Expert Advisor.
// Provides ExpertBase (event handlers + predefined variables), Input<T> and the metadata
// registries emitted by mq5_to_cpp.py.
#pragma once

#include "mt5sim_api.h"

#include <cstdlib>
#include <string>

namespace mt5sim {

// array types used by the translated code (spec: mt5sim::MqlArray<T>, mt5sim::ArrRef<T>)
using api::ArrRef;
using api::FixArr;
using api::MqlArray;
using api::Row;

// ------------------------------------------------------------------------------------
// Base class of the translated EA (struct GMLExpert : mt5sim::ExpertBase { ... }).
// A restart of the EA = delete + new => all globals are re-initialised exactly like a
// fresh MQL5 program instance.
class ExpertBase {
 public:
  ExpertBase();
  virtual ~ExpertBase();
  virtual int OnInit() { return api::INIT_SUCCEEDED; }
  virtual void OnDeinit(const int reason) { (void)reason; }
  virtual void OnTick() {}
  virtual void OnTimer() {}
  virtual double OnTester() { return 0.0; }

  // MQL5 predefined variables
  const api::MqlString _Symbol;
  const double _Point;
  const int _Digits;
  const api::ENUM_TIMEFRAMES _Period;
};

// ------------------------------------------------------------------------------------
// Metadata emitted by the translator
struct EnumEntry {
  const char* enumName;
  const char* valueName;
  long value;
};
struct StructSizeEntry {
  const char* name;
  size_t size;
};
struct EaMeta {
  const char* sourceFile;
  const EnumEntry* enums;        // terminated by {nullptr,nullptr,0}
  const StructSizeEntry* structs;  // terminated by {nullptr,0}
};

// ------------------------------------------------------------------------------------
// Inputs: `input T Name = def;` becomes `const T Name = mt5sim::Input<T>("Name", def, ...)`.
// Values come from the runner (.set file / --input KEY=VALUE), else the default is used.
bool InputLookup(const char* name, const char* typeName, const char* label, const std::string& defaultText,
                 std::string& overrideText);
[[noreturn]] void InputParseError(const char* name, const char* typeName, const std::string& text,
                                  const char* why);
void InputRecordEffective(const char* name, const std::string& effectiveText);
bool EnumValueByName(const char* enumTypeName, const std::string& valueName, long& out);
bool EnumValueValid(const char* enumTypeName, long value);
std::string EnumNameByValue(const char* enumTypeName, long value);
std::string FormatDatetimeInput(long long t);
bool ParseDatetimeInput(const std::string& s, long long& out);
std::string FormatDoubleInput(double v);
bool ParseBoolInput(const std::string& s, bool& out);

template <class T>
inline std::string InputToText(const T& v, const char* typeName) {
  if constexpr (std::is_same<T, api::MqlString>::value) {
    (void)typeName;
    return v.s;
  } else if constexpr (std::is_same<T, bool>::value) {
    (void)typeName;
    return v ? "true" : "false";
  } else if constexpr (std::is_same<T, long long>::value) {  // datetime
    (void)typeName;
    return FormatDatetimeInput(v);
  } else if constexpr (std::is_enum<T>::value) {
    std::string n = EnumNameByValue(typeName, (long)v);
    return n.empty() ? std::to_string((long)v) : n;
  } else if constexpr (std::is_floating_point<T>::value) {
    (void)typeName;
    return FormatDoubleInput((double)v);
  } else if constexpr (std::is_unsigned<T>::value) {
    (void)typeName;
    return std::to_string((unsigned long long)v);
  } else {
    (void)typeName;
    return std::to_string((long long)v);
  }
}

template <class T>
inline T InputFromText(const char* name, const char* typeName, const std::string& text) {
  if constexpr (std::is_same<T, api::MqlString>::value) {
    (void)name; (void)typeName;
    return api::MqlString(text);
  } else if constexpr (std::is_same<T, bool>::value) {
    bool b = false;
    if (!ParseBoolInput(text, b)) InputParseError(name, typeName, text, "expected true/false/1/0");
    return b;
  } else if constexpr (std::is_same<T, long long>::value) {  // datetime
    long long t = 0;
    if (!ParseDatetimeInput(text, t)) InputParseError(name, typeName, text, "expected epoch seconds or yyyy.mm.dd [hh:mi[:ss]]");
    return t;
  } else if constexpr (std::is_enum<T>::value) {
    long v = 0;
    char* end = nullptr;
    long iv = std::strtol(text.c_str(), &end, 10);
    if (!text.empty() && end && *end == 0) {
      v = iv;
    } else if (!EnumValueByName(typeName, text, v)) {
      InputParseError(name, typeName, text, "unknown enum value name");
    }
    if (!EnumValueValid(typeName, v)) InputParseError(name, typeName, text, "value is not a member of the enum");
    return (T)v;
  } else if constexpr (std::is_floating_point<T>::value) {
    char* end = nullptr;
    double d = std::strtod(text.c_str(), &end);
    if (text.empty() || !end || *end != 0) InputParseError(name, typeName, text, "expected a number");
    return (T)d;
  } else if constexpr (std::is_unsigned<T>::value) {
    char* end = nullptr;
    unsigned long long u = std::strtoull(text.c_str(), &end, 0);
    if (text.empty() || !end || *end != 0 || text[0] == '-') InputParseError(name, typeName, text, "expected an unsigned integer");
    return (T)u;
  } else {
    char* end = nullptr;
    long long i = std::strtoll(text.c_str(), &end, 0);
    if (text.empty() || !end || *end != 0) InputParseError(name, typeName, text, "expected an integer");
    return (T)i;
  }
}

template <class T>
inline T Input(const char* name, const T& def, const char* label = "", const char* typeName = "") {
  std::string ov;
  T value = def;
  if (InputLookup(name, typeName, label, InputToText<T>(def, typeName), ov)) value = InputFromText<T>(name, typeName, ov);
  InputRecordEffective(name, InputToText<T>(value, typeName));
  return value;
}

}  // namespace mt5sim

// Function scope tracking inserted by the translator at the beginning of every function.
#define MT5SIM_FN(name) ::mt5sim::FnScope mt5sim_fn_scope_(name, __LINE__)

// MQL5 NULL (0 / NULL string)
#undef NULL
#define NULL (::mt5sim::api::MqlNull)

// MQL5 compile-time macros
#define __MQL5__ 1
#define __MQLBUILD__ 4000
#define __MQL5BUILD__ 4000

// Provided by the translated EA
mt5sim::ExpertBase* mt5sim_create_expert();
const mt5sim::EaMeta& mt5sim_ea_meta();
