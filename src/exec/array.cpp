#include "shl/functional.hpp"
#include <shl/exec/array.hpp>

#include <algorithm>
#include <variant>

namespace array
{
  // append //
  /// the first arg is an array, thereafter the args can be array or scalar:
  ///   my_array := ["a", "b"];
  ///   another_array := ["c"];
  ///   append::array(my_array, another_array, "d");
  VarValue append(RuntimeContext&, const std::span<const VarValue> args)
  {
    auto& dest = std::get<ShlArrayPtr>(args[0]);

    for (size_t i = 1 ; i < args.size() ; ++i)
    {
      if (std::holds_alternative<ShlArrayPtr>(args[i]))
      {
        if (const auto src = std::get<ShlArrayPtr>(args[i]); src == dest)
        {
          //   my_array := ["a", "b"];
          //   append::array(my_array, my_array);
          // src and dest are the same array, so easy solution is to copy the src so we're
          // not iterating over the same vector as std::back_instert() is mutating
          const auto items = src->items;
          rg::copy(items, std::back_inserter(dest->items));
        }
        else {
          rg::copy(src->items, std::back_inserter(dest->items));
        }
      }
      else {
        dest->items.emplace_back(args[i]);
      }
    }

    return make_value(dest->items.size());
  }

  bool append_validate(const std::span<const VarType> args)
  {
    if (args.size() < 2 || !args.front().is_array()) {
      return false;
    }

    const auto element_type = args.front();
    return rg::all_of(args.subspan(1), [&element_type](const VarType& type)
           {
             return type == element_type;
           });
  }

  // remove //

  // Removes all occurences of a value from the array.
  // Variadic to remove multiple values. A value can be scalar or array.
  //   data := ["bob", "jim", "alice", "bob"];
  //   array::remove(ref data, "bob", ["jim", "alice"]);
  VarValue remove(RuntimeContext&, const std::span<const VarValue> args)
  {
    auto& array = std::get<ShlArrayPtr>(args[0]);

    auto rmv = [&array](const std::span<const VarValue> vals)
    {
      for(const auto& val : vals) {
        std::erase(array->items, val);
      }
    };

    for (size_t i = 1 ; i < args.size() ; ++i)
    {
      if (std::holds_alternative<ShlArrayPtr>(args[i]))
      {
        //  array::remove(ref data, data);
        // if removing self, just clear
        if (const auto& to_rmv = std::get<ShlArrayPtr>(args[i]); to_rmv == array) {
          array->items.clear();
        }
        else {
          rmv(to_rmv->items);
        }
      }
      else {
        rmv(std::span<const VarValue>{&args[i], 1});
      }
    }

    return make_value(array->items.size());
  }

  bool remove_validate(const std::span<const VarType> args)
  {
    if (args.size() < 2 || !args.front().is_array()) {
      return false;
    }

    const auto element_type = args.front();
    return rg::all_of(args.subspan(1), [&element_type](const VarType& type)
           {
             return type == element_type;
           });
  }
}
