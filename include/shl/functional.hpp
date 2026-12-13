#pragma once

#include <algorithm>
#include <map>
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


inline bool same_type(const std::span<const VarType>& types, const std::optional<const VarType>& expected_type = {})
{
  if (types.empty()) {
    return false;
  }

  const auto type = expected_type.value_or(types.front());
  return rg::all_of(types, [type](const VarType& var_type)
         {
           return var_type == type;
         });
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
      return val ? "1" : "0";
    }
    else if constexpr (IsShlArithmetic<T>) {
      return std::to_string(val);
    }
    else if constexpr (IsShlString<T>) {
      return val;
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


using NativeFunction = VarValue (*)(RuntimeContext&, const std::span<const VarValue>);
using NativeArgValidator = bool (*)(const std::span<const VarType>);
using NativeReturnResolver = bool (*)(const std::span<const VarType>);

struct NativeFunctionDef
{
  ResolvedFunction signature;
  NativeFunction implementation;
  size_t min_args{};
  std::optional<size_t> max_args{};
  NativeArgValidator validator{};
  NativeReturnResolver return_resolver{};
};

inline ResolvedSymbol make_variadic_param (const std::string_view name, const bool is_ref = false)
{
  // the type is not set because it's not generally known until runtime, but we may want a reference
  // there are functions, such as array::remove_at() where all three param types are known but the validator
  // checks that
  ResolvedSymbol sym{.name = name, .type = NativeType::Unset};
  sym.is_ref = is_ref;
  return sym;
}

template<auto F>
auto create_function(std::string_view name, std::initializer_list<ResolvedSymbol> args, VarType return_type)
{
  using FunctionEntry = std::pair<std::string_view, NativeFunctionDef>;

  ResolvedFunction func {std::vector<ResolvedSymbol>{args}, return_type, ParamMode::Fixed};
  return FunctionEntry {name, {std::move(func), F}};
}

/// Create a Fixed params function with no args
template<auto F>
auto create_function(std::string_view name, VarType return_type)
{
  return create_function<F>(name, {}, return_type);
}


// Create variadic function with defined params
template<auto F>
auto create_var_function(std::string_view name, std::initializer_list<ResolvedSymbol> params, VarType return_type, size_t min_args, std::optional<size_t> max_params, NativeArgValidator&& validator)
{
  using FunctionEntry = std::pair<std::string_view, NativeFunctionDef>;

  ResolvedFunction func {std::vector<ResolvedSymbol>{params}, return_type, ParamMode::VariadicAny};
  return FunctionEntry {name, {std::move(func), F, min_args, max_params, validator}};
}


// Create variadic function with unlimited params
template<auto F>
auto create_var_function(std::string_view name, VarType return_type, size_t min_params = 0, NativeArgValidator&& validator = nullptr)
{
  return create_var_function<F>(name, {}, return_type, min_params, std::nullopt, std::move(validator));
}

// Create variadic function with min and max params
template<auto F>
auto create_var_function(std::string_view name, VarType return_type, size_t min_params, size_t max_params, NativeArgValidator&& validator = nullptr)
{
  return create_var_function<F>(name, {}, return_type, min_params, max_params, std::move(validator));
}


template<auto F>
struct DefineNative
{
  using FunctionEntry = std::pair<std::string_view, NativeFunctionDef>;

  DefineNative(const ParamMode mode, std::string_view name, const VarType ret_type)
  {
    entry.first = name;
    entry.second.implementation = F;
    entry.second.signature.return_type = ret_type;
    entry.second.signature.param_mode = mode;
  }

  DefineNative(std::string_view name, const VarType ret_type = NativeType::Void)
   : DefineNative(ParamMode::Fixed, name, ret_type)
  {
  }

  DefineNative& params(std::initializer_list<ResolvedSymbol> params)
  {
    entry.second.signature.params = params;
    return *this;
  }

  FunctionEntry operator()() const { return entry; }

protected:
  FunctionEntry entry;
};


template<auto F>
struct DefineVariadic : public DefineNative<F>
{
protected:
  using DefineNative<F>::entry;

public:
  DefineVariadic(std::string_view name, const VarType ret_type = NativeType::Void)
    : DefineNative<F>(ParamMode::VariadicAny, name, ret_type)
  {
  }

  DefineVariadic& params(std::initializer_list<ResolvedSymbol> params, const size_t min = 0, const std::optional<size_t> max = {})
  {
    entry.second.signature.params = params;
    entry.second.min_args = min;
    entry.second.max_args = max;
    return *this;
  }

  DefineVariadic& unnamed_params(const size_t min, const std::optional<size_t> max = {})
  {
    return params({}, min, max);
  }

  DefineVariadic& validator(NativeArgValidator&& v)
  {
    entry.second.validator = std::move(v);
    return *this;
  }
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
