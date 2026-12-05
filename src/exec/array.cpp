#include "shl/functional.hpp"
#include <shl/exec/array.hpp>

namespace array
{
  VarValue append(RuntimeContext&, const std::span<const VarValue> args)
  {
    auto dest = std::get<ShlArrayPtr>(args[0]);
    const auto src = std::get<ShlArrayPtr>(args[1]);

    rg::copy(src->items, std::back_inserter(dest->items));

    return make_value(dest->items.size());
  }
}
