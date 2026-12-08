#include <shl/exceptions.hpp>
#include <shl/functional.hpp>
#include <shl/exec/string.hpp>

namespace str
{
  // arg0: string to split
  // arg1: delimeter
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
    return args[0] == NativeType::String && args[1] == NativeType::String;
  }
}
