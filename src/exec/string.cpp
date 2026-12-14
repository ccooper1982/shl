#include <shl/exceptions.hpp>
#include <shl/functional.hpp>
#include <shl/exec/string.hpp>
#include <variant>

namespace str
{
  // split //

  // args[0]: string to split
  // args[1]: delimeter
  VarValue split(RuntimeContext&, const std::span<const VarValue> args)
  {
    const auto& str = std::get<ShlString>(args[0]);
    const auto& delim = std::get<ShlString>(args[1]);

    if (delim.empty()) {
      throw RuntimeError{"str::split() called empty delimiter"}; // TODO return empty array?
    }

    auto result = std::make_shared<ShlArray>();
    auto& items = result->items;

    for (const auto word : std::views::split(str, delim)) {
      items.emplace_back(make_value(ShlString(std::from_range, word)));
    }

    return result;
  }


  bool split_validate(const std::span<const VarType> args)
  {
    return args[0] == NativeType::String && !args[0].is_array() &&
           args[1] == NativeType::String && !args[1].is_array();
  }

  // join //

  // args[0]: an array of string, bool, int or double
  // args[1]: string delimiter
  VarValue join(RuntimeContext&, const std::span<const VarValue> args)
  {
    const auto& array = std::get<ShlArrayPtr>(args[0]);
    const auto& delim = std::get<ShlString>(args[1]);

    if (array->items.empty()) {
      return ShlString{};
    }

    // have separate transform lambdas to avoid allocating an intermediate string: if it's an array of
    // strings, we can return a ShlString&
    auto get_str_value = [](const VarValue& value) -> const ShlString& {
      return std::get<ShlString>(value);
    };

    auto get_value = [](const VarValue& value) -> ShlString {
      return to_string(value);
    };

    if (std::holds_alternative<ShlString>(array->items.front())) {
      return array->items | vw::transform(get_str_value) | vw::join_with(delim) | rg::to<ShlString>();
    }
    else {
      return array->items | vw::transform(get_value) | vw::join_with(delim) | rg::to<ShlString>();
    }
  }

  bool join_validate(const std::span<const VarType> args)
  {
    switch (args[0].native_type())
    {
      case NativeType::String:
      case NativeType::Int:
      case NativeType::Decimal:
      case NativeType::Bool:
        return args[0].is_array() && args[1] == NativeType::String && !args[1].is_array();
      default:
        return false;
    }
  }

  // contains //

  VarValue contains(RuntimeContext&, const std::span<const VarValue> args)
  {
    const auto& str = std::get<ShlString>(args[0]);

    auto lookup = [&str](const VarValue& value) {
      return str.contains(std::get<ShlString>(value));
    };

    return rg::all_of(args.subspan(1), lookup);
  }

  bool contains_validate(const std::span<const VarType> args)
  {
    return same_type(args, NativeType::String);
  }

  // utils
  VarValue starts_with(RuntimeContext&, const std::span<const VarValue> args)
  {
    return std::get<ShlString>(args[0]).starts_with(std::get<ShlString>(args[1]));
  }

  VarValue ends_with(RuntimeContext&, const std::span<const VarValue> args)
  {
    return std::get<ShlString>(args[0]).ends_with(std::get<ShlString>(args[1]));
  }

  VarValue is_empty(RuntimeContext&, const std::span<const VarValue> args)
  {
    return std::get<ShlString>(args[0]).empty();
  }

  VarValue size(RuntimeContext&, const std::span<const VarValue> args)
  {
    return make_value(std::get<ShlString>(args[0]).size());
  }

  VarValue str_trim(RuntimeContext&, const std::span<const VarValue> args)
  {
    return ShlString{trim(std::get<ShlString>(args[0]))};
  }
}
