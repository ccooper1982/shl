#pragma once

#include <algorithm>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <variant>
#include <vector>

#include <shl/common.hpp>
#include <shl/exceptions.hpp>

// forward decl
struct FunctionDef;
struct FunctionCall;

struct Process
{
  std::string executable;
  std::vector<std::string> args{};

  bool operator==(const Process& p) const = default;
};

struct Pipeline
{
  std::vector<Process> processes;

  bool operator==(const Pipeline&) const = default;
};

struct ExecResult
{
  std::string stdout;
  int exit_status{};

  bool operator==(const ExecResult&) const = default;
};


struct ShlArray; // forward decl

using ShlInt = int64_t;
using ShlDec = double;
using ShlBool = bool;
using ShlString = std::string;
using ShlArrayPtr = std::shared_ptr<ShlArray>;

using VarName = std::string_view;
using VarValue = std::variant<std::monostate,
                              ShlString, ShlInt, ShlDec, ShlBool,
                              Process, Pipeline, ExecResult,
                              ShlArrayPtr>;

struct ShlArray
{
  std::vector<VarValue> items;
};

template<typename T, typename... Ts>
concept IsOneOf = (std::same_as<T, Ts> || ...);

template<typename T1, typename T2, typename ShlType>
concept AreSame = std::is_same_v<T1, ShlType> && std::is_same_v<T2, ShlType> ;

template<typename T>
concept IsShlDecimal = std::is_same_v<T, ShlDec>;

template<typename T>
concept IsShlInteger = std::is_same_v<T, ShlInt>;

template<typename T>
concept IsShlArithmetic = IsShlInteger<T> || IsShlDecimal<T>;

template<typename T>
concept IsShlBoolean = std::is_same_v<T, ShlBool>;

template<typename T>
concept IsShlString = std::is_same_v<T, ShlString>;

template<typename T>
concept IsShlArray = std::is_same_v<T, std::shared_ptr<ShlArray>>;

template<typename T>
concept IsShlSimpleType = IsOneOf<T, ShlString, ShlInt, ShlDec, ShlBool>;

template<typename T>
concept IsShlType = IsShlSimpleType<T> || IsShlArray<T> || IsOneOf<T, Process, Pipeline, ExecResult>;

template<typename T1, typename T2>
concept AreShlInteger = AreSame<T1, T2, ShlInt>;

template<typename T1, typename T2>
concept AreShlDecimal = AreSame<T1, T2, ShlDec>;

template<typename T1, typename T2>
concept AreShlString = AreSame<T1, T2, ShlString>;

template<typename T1, typename T2>
concept AreShlArithmetic = IsShlArithmetic<T1> && IsShlArithmetic<T2> ;

template<typename Op>
concept IsStringOperation = IsOneOf<Op, std::plus<>, std::equal_to<>, std::not_equal_to<>,
                                        std::less<>,std::less_equal<>, std::greater<>,std::greater_equal<>>;

template<typename Op>
concept IsArrayOperation = IsOneOf<Op, std::equal_to<>, std::not_equal_to<>>;


enum class NativeType
{
  Unset,
  Int,
  Decimal,
  Bool,
  String,
  Void,
  Process,
  Pipeline,
  ExecResult
};

inline constexpr const auto unresolved_type = NativeType::Unset;

inline static const std::map<const std::string_view, const NativeType> NativeTypes = {
  {"int",   NativeType::Int},
  {"dec",   NativeType::Decimal},
  {"bool",  NativeType::Bool},
  {"str",   NativeType::String},
  {"void",  NativeType::Void},
  {"pipeline",    NativeType::Pipeline},
  {"process",     NativeType::Process},
  {"exec_result", NativeType::ExecResult}
};


struct UserType
{
  std::string_view name;
};

// TODO decide if shl will support user types. If not, rip out
struct VarType
{
  VarType() : m_type (NativeType::Unset)
  {}

  VarType(const NativeType t, const bool is_array = false)
    : m_type (t)
    , m_is_array(is_array)
  {}

  const auto& value() const { return m_type; }

  NativeType native_type() const
  {
    if (!is_type<NativeType>()) {
      throw std::logic_error{"VarType::native_type() called on non-NativeType"};
    }
    return std::get<NativeType>(m_type);
  }

  bool is_array() const
  {
    return m_is_array;
  }

  void is_array(const bool array)
  {
    m_is_array = array;
  }

  template<typename T>
  const std::optional<T> value_as() const
  {
    if (const auto param_type = std::get_if<T>(&m_type); param_type)
      return *param_type;
    return std::nullopt;
  }

  template<typename T>
  bool is_type() const requires(std::is_same_v<T, NativeType>)
  {
    return std::holds_alternative<T>(m_type);
  }

  bool is_type(const NativeType t) const
  {
    return is_type<NativeType>() && *(value_as<NativeType>()) == t;
  }

  bool is_array_of(const NativeType t) const
  {
    return is_type(t) && is_array();
  }

  VarType element_type() const
  {
    auto type = *this;
    type.is_array(false);
    return type;
  }

  explicit operator bool() const
  {
    return !is_type(NativeType::Unset);
  }

private:
  std::variant<NativeType, UserType> m_type;
  bool m_is_array{};
};

inline VarType array_of(const NativeType t)
{
  return VarType{t, true};
}

inline bool operator==([[maybe_unused]] const UserType& a, [[maybe_unused]] const UserType& b)
{
  throw std::runtime_error{"Comparing unsupported UserType"};
}

inline bool operator==(const VarType& a, const VarType& b)
{
  return a.value() == b.value();
}


inline std::optional<size_t> same_type(const std::span<const VarType>& types, const VarType& expected_type)
{
  size_t index{};
  const bool equal = rg::all_of(types, [&](const VarType& var_type)
                      {
                        const bool equal = var_type == expected_type;
                        if (equal) {
                          ++index;
                        }
                        return equal;
                      });
  return equal ? std::nullopt : std::make_optional(index);
}

inline std::string_view to_string(const NativeType t)
{
  switch (t)
  {
    using enum NativeType;

    case Int:
      return "int";
    case Decimal:
      return "dec";
    case Bool:
      return "bool";
    case String:
      return "str";
    case Void:
      return "void";
    case Process:
      return "Process";
    case Pipeline:
      return "Pipeline";
    case ExecResult:
      return "ExecResult";
    case Unset:
      return "Unset";
  }

  throw std::logic_error{"Invalid NativeType"};
}


inline std::string to_string(const VarType& t)
{
  if (t.is_type<NativeType>()) {
    return std::format("{}{}", to_string(std::get<NativeType>(t.value())), (t.is_array() ? "[]" : "")) ;
  }
  else {
     throw std::runtime_error{"UserType not implemented"};
  }
}

inline std::string to_string(const VarValue& v)
{
  return std::visit([](const auto val) -> std::string
  {
    using T = std::remove_cvref_t<decltype(val)>;

    if constexpr (IsShlBoolean<T>) {
      return val ? "true" : "false";
    }
    else if constexpr (IsShlArithmetic<T>) {
      return std::to_string(val);
    }
    else if constexpr (IsShlString<T>) {
      return val;
    }
    else if constexpr (IsShlArray<T>)
    {
      std::string s{'['};

      for (std::size_t i = 0; i < val->items.size(); ++i)
      {
        if (i != 0) {
          s += ", ";
        }

        const bool is_str = std::get_if<ShlString>(&val->items[i]);

        if (is_str) {
          s += "\"";
        }

        s += to_string(val->items[i]);

        if (is_str) {
          s += "\"";
        }
      }

      s += ']';

      return s;
    }
    else {
      throw std::runtime_error{"to_string(const VarValue&) called with invalid type"};
    }
  },
  v);
}

template<typename T>
VarValue make_value (T v)
{
  if constexpr (std::is_same_v<T, ShlBool>) {
    return ShlBool(v);
  }
  else if constexpr (std::is_integral_v<T>) {
    return ShlInt(v);
  }
  else if constexpr (std::floating_point<T>) {
    return ShlDec(v);
  }
  else if constexpr (std::is_same_v<T, ShlString>) {
    return ShlString(std::move(v));
  }
  else if constexpr (std::is_convertible_v<T, ShlString>) {
    return ShlString(v);
  }
  else {
    static_assert(false, "Unsupported VarValue type");
  }
}

inline VarValue make_void_value()
{
  return std::monostate{};
}

inline VarValue copy_array(const VarValue src)
{
  auto array = std::make_shared<ShlArray>();
  array->items = std::get<ShlArrayPtr>(src)->items;
  return array;
}

struct ResolvedSymbol
{
  std::string_view name;
  VarType type;
  bool is_ref{};
  uint32_t position{};
};


enum class ParamMode
{
  Fixed,
  VariadicAny
};


struct ResolvedFunction
{
  std::vector<ResolvedSymbol> params;
  VarType return_type;
  ParamMode param_mode{ParamMode::Fixed};
  const FunctionDef * ast{};
};

using ResolvedVariableMap = std::map<std::string_view, const ResolvedSymbol>;


struct RuntimeContext
{
  std::vector<std::string> argv;
  std::error_code err_code{};
  const FunctionCall * call_node{};
};


struct ValidatorArgError
{
  size_t index{};
  std::string message{};
};

using ValidatorArgResult = std::optional<ValidatorArgError>;
using NativeFunction = VarValue (*)(RuntimeContext&, const std::span<const VarValue>);
using NativeArgValidator = ValidatorArgResult (*)(const std::span<const VarType>);
using NativeReturnResolver = VarType (*)(const std::span<const VarType>);

struct NativeFunctionDef
{
  ResolvedFunction signature;
  NativeFunction implementation;
  size_t min_args{};
  std::optional<size_t> max_args{};
  NativeArgValidator validator{};
  NativeReturnResolver return_resolver{};
};

inline ShlString unescape_string(const std::string_view input)
{
  ShlString result;
  result.reserve(input.size());

  for (std::size_t i = 0; i < input.size(); ++i)
  {
    if (input[i] != '\\' || i + 1 == input.size())
    {
      result += input[i];
      continue;
    }

    switch (input[++i])
    {
      case 'n':  result += '\n'; break;
      case 't':  result += '\t'; break;
      case 'r':  result += '\r'; break;
      case '\\': result += '\\'; break;
      case '"':  result += '"';  break;
      default:
        throw RuntimeError{"Unknown string escape sequence"};
    }
  }

  return result;
}
