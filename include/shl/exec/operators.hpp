#pragma once

#include <cmath>
#include <functional>
#include <regex>
#include <stdexcept>
#include <variant>
#include <shl/functional.hpp>
#include <shl/exceptions.hpp>


// binary //

template<class OpF>
constexpr VarValue do_binary_arithmetic(auto& val_l, auto& val_r, OpF op)
{
  using L = std::decay_t<decltype(val_l)>;
  using R = std::decay_t<decltype(val_r)>;

  if constexpr (std::is_same_v<OpF, std::divides<>> && AreShlInteger<L,R>)
  {
    if (val_r == 0) {
      throw RuntimeError{"Divide by 0"};
    }

    if (val_l == std::numeric_limits<ShlInt>::min() && val_r == -1) {
      throw RuntimeError{"Integer division overflow"};
    }
  }
  else if constexpr (std::is_same_v<OpF, std::plus<>> && AreShlInteger<L,R>)
  {
    L result;
    if (__builtin_add_overflow(val_l, val_r, &result)) {
      throw RuntimeError{"Integer addition overflow"};
    }
    return result;
  }
  else if constexpr (std::is_same_v<OpF, std::minus<>> && AreShlInteger<L,R>)
  {
    L result;
    if (__builtin_sub_overflow(val_l, val_r, &result)) {
      throw RuntimeError{"Integer subtraction overflow"};
    }
    return result;
  }
  else if constexpr (std::is_same_v<OpF, std::multiplies<>> && AreShlInteger<L,R>)
  {
    L result;
    if (__builtin_mul_overflow(val_l, val_r, &result)) {
      throw RuntimeError{"Integer multiplication overflow"};
    }
    return result;
  }
  else if constexpr (std::is_same_v<OpF, std::modulus<>> && AreShlInteger<L,R>)
  {
    if (val_r == 0) {
      throw RuntimeError{"Remainder by 0"};
    }

    if (val_l == std::numeric_limits<ShlInt>::min() && val_r == -1) {
      return ShlInt{0};
    }
  }

  const auto result = op(val_l, val_r);

  if constexpr (AreShlDecimal<L,R>)
  {
    if (!std::isfinite(result)) {
      throw RuntimeError{"Invalid floating-point result"};
    }
  }

  return result;
}


template<class OpF>
inline VarValue do_binary_operator (const VarValue& lhs, const VarValue& rhs, OpF op)
{
  auto handle = [&](const auto& val_l, const auto& val_r) -> VarValue
  {
    using L = std::decay_t<decltype(val_l)>;
    using R = std::decay_t<decltype(val_r)>;

    // not all combinations are valid C++, and some are valid C++ but invalid shl.
    // if invalid shl, the semantic checker should raise an issue prior to execution
    constexpr bool is_arithmetic = AreShlArithmetic<L,R> && !std::is_same_v<OpF, std::modulus<>>;
    constexpr bool is_modulus = AreShlInteger<L,R> && std::is_same_v<OpF, std::modulus<>>;
    constexpr bool is_boolean = AreSame<L,R,ShlBool>;
    constexpr bool is_strings = AreSame<L,R,ShlString> && IsStringOperation<OpF>;
    constexpr bool is_array = AreSame<L,R,ShlArrayPtr> && IsArrayOperation<OpF>;

    // final condition because modulus only permitted on integers
    if constexpr (!(is_arithmetic || is_strings || is_boolean || is_array || is_modulus)) {
      throw std::logic_error{"Called do_binary_operator() on unsupported types"};
    }
    else if constexpr (is_arithmetic || is_modulus) {
      return do_binary_arithmetic(val_l, val_r, op);
    }
    else if constexpr(is_array) {
      return make_value(op(val_l->items, val_r->items));
    }
    else {
      return op(val_l, val_r);
    }
  };

  return std::visit(handle, lhs, rhs);
}

// compound //
struct PlusAssign
{
  template<typename L, typename R>
  constexpr decltype(auto) operator()(L& lhs, const R& rhs) const
  {
    return lhs += rhs;
  }
};

struct MinusAssign
{
  template<typename L, typename R>
  constexpr decltype(auto) operator()(L& lhs, const R& rhs) const
  {
    return lhs -= rhs;
  }
};


template<class OpF>
inline void do_compound_assignment(VarValue& lhs, const VarValue& rhs, OpF op)
{
  // for strings, call `op` directly, but for int and dec, we outsource
  // to do_binary_arithmetic() for range checks
  auto handle = [&](auto& val_l, const auto& val_r)
  {
    using L = std::decay_t<decltype(val_l)>;
    using R = std::decay_t<decltype(val_r)>;

    if constexpr (std::is_same_v<OpF, PlusAssign> && AreShlString<L,R>) {
      op(val_l, val_r);
    }
    else if constexpr (std::is_same_v<OpF, PlusAssign> && AreShlArithmetic<L,R>) {
      val_l = std::get<L>(do_binary_arithmetic(val_l, val_r, std::plus<>{}));
    }
    else if constexpr (std::is_same_v<OpF, MinusAssign> && AreShlArithmetic<L,R>) {
      val_l = std::get<L>(do_binary_arithmetic(val_l, val_r, std::minus<>{}));
    }
    else {
      throw std::logic_error{"Called do_compound_assignment() on unsupported types"};
    }
  };

  std::visit(handle, lhs, rhs);
}

// arithmetic   //

inline VarValue operator+(const VarValue& lhs, const VarValue& rhs)
{
  return do_binary_operator(lhs, rhs, std::plus<>{});
}

inline VarValue operator-(const VarValue& lhs, const VarValue& rhs)
{
  return do_binary_operator(lhs, rhs, std::minus<>{});
}

inline VarValue operator/(const VarValue& lhs, const VarValue& rhs)
{
  return do_binary_operator(lhs, rhs, std::divides<>{});
}

inline VarValue operator*(const VarValue& lhs, const VarValue& rhs)
{
  return do_binary_operator(lhs, rhs, std::multiplies<>{});
}

inline VarValue operator%(const VarValue& lhs, const VarValue& rhs)
{
  return do_binary_operator(lhs, rhs, std::modulus<>{});
}

// compound assignment //

inline VarValue& operator+=(VarValue& lhs, const VarValue& rhs)
{
  do_compound_assignment(lhs, rhs, PlusAssign{});
  return lhs;
}


inline VarValue& operator-=(VarValue& lhs, const VarValue& rhs)
{
  do_compound_assignment(lhs, rhs, MinusAssign{});
  return lhs;
}


// comparison //

inline bool operator<(const VarValue& lhs, const VarValue& rhs)
{
  const auto result = do_binary_operator(lhs, rhs, std::less<>{});
  return std::get<ShlBool>(result);
}

inline bool operator<=(const VarValue& lhs, const VarValue& rhs)
{
  const auto result = do_binary_operator(lhs, rhs, std::less_equal<>{});
  return std::get<ShlBool>(result);
}

inline bool operator>(const VarValue& lhs, const VarValue& rhs)
{
  const auto result = do_binary_operator(lhs, rhs, std::greater<>{});
  return std::get<ShlBool>(result);
}

inline bool operator>=(const VarValue& lhs, const VarValue& rhs)
{
  const auto result = do_binary_operator(lhs, rhs, std::greater_equal<>{});
  return std::get<ShlBool>(result);
}

inline bool operator==(const VarValue& lhs, const VarValue& rhs)
{
  const auto result = do_binary_operator(lhs, rhs, std::equal_to<>{});
  return std::get<ShlBool>(result);
}

inline bool operator!=(const VarValue& lhs, const VarValue& rhs)
{
  const auto result = do_binary_operator(lhs, rhs, std::not_equal_to<>{});
  return std::get<ShlBool>(result);
}

inline bool regex_search(const VarValue& lhs, const VarValue& rhs)
{
  try
  {
    const std::regex pattern {std::get<ShlString>(rhs), std::regex::ECMAScript};
    const auto& input = std::get<ShlString>(lhs);

    return std::regex_search(input, pattern);
  }
  catch (const std::regex_error& e)
  {
    throw RuntimeError{std::format("Regular expression error: {}", e.what())};
  }
}


// logical //

inline bool operator&&(const VarValue& lhs, const VarValue& rhs)
{
  const auto result = do_binary_operator(lhs, rhs, std::logical_and<>{});
  return std::get<ShlBool>(result);
}

inline bool operator||(const VarValue& lhs, const VarValue& rhs)
{
  const auto result =  do_binary_operator(lhs, rhs, std::logical_or<>{});
  return std::get<ShlBool>(result);
}

// pipes //

inline VarValue operator|(const VarValue& lhs, const VarValue& rhs)
{
  auto handle = overloads
  {
    [&](const Process& left, const Process& right) -> VarValue
    {
      Pipeline pipe;
      pipe.processes = {left, right};
      return pipe;
    },
    [&](const Pipeline& left, const Process& right) -> VarValue
    {
      Pipeline result = left;
      result.processes.emplace_back(right);
      return result;
    },
    [&](const Process& left, const Pipeline& right) -> VarValue
    {
      Pipeline result {right};
      result.processes.insert(result.processes.begin(), left);
      return result;
    },
    [&](const Pipeline& left, const Pipeline& right) -> VarValue
    {
      Pipeline result {left};
      result.processes.insert_range(result.processes.end(), right.processes);
      return result;
    },
    [&](const auto&, const auto&) -> VarValue
    {
      throw std::logic_error{"Called operator|() on unsupported type"};
    }
  };

  return std::visit(handle, lhs, rhs);
}

// unary //

template<class OpF>
inline VarValue do_unary_operator (const VarValue& lhs, OpF op)
{
  auto handle = [&](const auto& val) -> VarValue
  {
    using L = std::decay_t<decltype(val)>;

    // Negate: Dec and Int
    // Not: Bool
    // BitwiseNot: Int
    constexpr bool valid =  (std::is_same_v<OpF, std::negate<>> && IsShlArithmetic<L>) ||
                            (std::is_same_v<OpF, std::logical_not<>> && IsShlBoolean<L>) ||
                            (std::is_same_v<OpF, std::bit_not<>> && IsShlInteger<L>);

    if constexpr (valid) {
      return op(val);
    }
    else {
      throw std::logic_error{"Called do_unary_operator() on unsupported type"};
    }
  };

  return std::visit(handle, lhs);
}

template<typename T> requires std::same_as<std::remove_cvref_t<T>, VarValue>
inline VarValue operator!(T&& lhs)
{
  return do_unary_operator(lhs, std::logical_not<>{});
}

template<typename T> requires std::same_as<std::remove_cvref_t<T>, VarValue>
inline VarValue operator-(T&& lhs)
{
  return do_unary_operator(lhs, std::negate<>{});
}

template<typename T> requires std::same_as<std::remove_cvref_t<T>, VarValue>
inline VarValue operator~(T&& lhs)
{
  return do_unary_operator(lhs, std::bit_not<>{});
}
