
#include "shl/functional.hpp"
#include <shl/exec/array.hpp>
#include <shl/exec/operators.hpp>

#include <algorithm>
#include <variant>

namespace array
{
  // append //

  /// the first arg is an array, thereafter the args can be array or scalar:
  ///   my_array := ["a", "b"];
  ///   array::append(ref my_array, ["c", "d"], "e");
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
          // not iterating over the same vector as std::back_insterter() is mutating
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

  ValidatorArgResult append_validate(const std::span<const VarType> args)
  {
    if (!args.front().is_array()) {
      return ValidatorArgError{0, "Exepcted an array"};
    }
    if (const auto error_index = same_type(args, args.front().element_type()); error_index) {
      return ValidatorArgError{*error_index, "Expected the same type as the array's element type"};
    }
    return std::nullopt;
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
        // if removing the same array:  `array::remove(ref data, data);`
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

  ValidatorArgResult remove_validate(const std::span<const VarType> args)
  {
    if (!args.front().is_array()) {
      return ValidatorArgError{0, "Expected an array"};
    }

    if (const auto error_index = same_type(args, args.front().element_type()); error_index) {
      return ValidatorArgError{*error_index, "Expected the same type as the array's element type"};
    }

    return std::nullopt;
  }

  // remove at //

  // arg0: array from which to remove items
  // arg1: start index. Caan be negative, meaning relative to end()
  // arg2 [optional]: how many, default 1
  VarValue remove_at(RuntimeContext&, const std::span<const VarValue> args)
  {
    const auto& array = std::get<ShlArrayPtr>(args[0]);
    auto& items = array->items;
    auto index = std::get<ShlInt>(args[1]);

    const auto size = std::ssize(items);
    if (index < 0) {
      index += size;
    }

    if (index < 0 || index >= size) {
      throw RuntimeError("Array index out of bounds");
    }

    const auto count = args.size() == 2 ? ShlInt{1} : std::get<ShlInt>(args[2]);

    if (count < 0) {
      throw RuntimeError("Removal count cannot be negative");
    }

    const auto clamped_count = std::min<ShlInt>(count, size - index);
    const auto start = std::next(items.cbegin(), index);

    items.erase(start, std::next(start, clamped_count));

    return make_value(items.size());
  }

  ValidatorArgResult remove_at_validate(const std::span<const VarType> args)
  {
    if (!args.front().is_array()) {
      return ValidatorArgError{0, "Expected an array"};
    }
    if (args[1] != NativeType::Int) {
      return ValidatorArgError{1, "Index must be an int"};
    }
    if (args.size() == 3 && args[2] != NativeType::Int) {
      return ValidatorArgError{2, "Count must be an int"};
    }
    return std::nullopt;
  }

  // sort //
  VarValue sort(RuntimeContext&, const std::span<const VarValue> args)
  {
    const auto& array = std::get<ShlArrayPtr>(args[0]);
    const auto sort_desc = args.size() == 2 && !std::get<ShlBool>(args[1]);

    auto asc = [](const VarValue& l, const VarValue& r) { return l < r; } ;
    auto desc = [](const VarValue& l, const VarValue& r) { return l > r; } ;

    rg::sort(array->items, sort_desc ? desc : asc);

    return make_void_value();
  }

  ValidatorArgResult sort_validate(const std::span<const VarType> args)
  {
    if (!args.front().is_array()) {
      return ValidatorArgError{0, "Expected an array"};
    }
    if (args.size() == 2 && args[1] != NativeType::Bool) {
      return ValidatorArgError{1, "Expected bool"};
    }

    using enum NativeType;

    if (const auto& type = args[0].element_type(); !(type == Int || type == Decimal || type == Bool || type == String)) {
      return ValidatorArgError{0, std::format("Cannot sort {}[]", to_string(type))};
    }

    return std::nullopt;
  }

  // size //
  VarValue size(RuntimeContext&, const std::span<const VarValue> args)
  {
    return make_value(std::ssize(std::get<ShlArrayPtr>(args[0])->items));
  }

  ValidatorArgResult size_validate(const std::span<const VarType> args)
  {
    if (!args.front().is_array()) {
      return ValidatorArgError{0, "Expected an array"};
    }
    return std::nullopt;
  }

  // empty //
  VarValue is_empty(RuntimeContext&, const std::span<const VarValue> args)
  {
    return make_value(std::get<ShlArrayPtr>(args[0])->items.empty());
  }

  ValidatorArgResult is_empty_validate(const std::span<const VarType> args)
  {
    if (!args.front().is_array()) {
      return ValidatorArgError{0, "Expected an array"};
    }
    return std::nullopt;
  }

  // contains //
  VarValue contains(RuntimeContext&, const std::span<const VarValue> args)
  {
    const auto& array = std::get<ShlArrayPtr>(args[0]);

    auto contains_value = [&array](const VarValue& value)
    {
      return rg::contains(array->items, value);
    };

    auto lookup = [&](const VarValue& value)
    {
      if (const auto * other = std::get_if<ShlArrayPtr>(&value)) {
        return rg::all_of((*other)->items, contains_value);
      }

      return contains_value(value);
    };

    return rg::all_of(args.subspan(1), lookup);
  }

  ValidatorArgResult contains_validate(const std::span<const VarType> args)
  {
    if (!args.front().is_array()) {
      return ValidatorArgError{0, "Expected an array"};
    }

    if (const auto error_index = same_type(args, args.front().element_type()); error_index) {
      return ValidatorArgError{*error_index, "Expected the same type as the array's element type"};
    }

    return std::nullopt;
  }

  // intersect //
  VarValue intersect(RuntimeContext&, const std::span<const VarValue> args)
  {
    static const size_t MaxReserveSize = 100;

    const auto& left = std::get<ShlArrayPtr>(args[0]);
    const auto& right = std::get<ShlArrayPtr>(args[1]);
    const auto smallest_input = std::min(left->items.size(), right->items.size());

    auto result = std::make_shared<ShlArray>();
    result->items.reserve(std::min(smallest_input/2, MaxReserveSize));

    for (const auto& val : left->items)
    {
      if (rg::contains(right->items, val) && !rg::contains(result->items, val)) {
        result->items.emplace_back(val);
      }
    }

    return result;
  }

  ValidatorArgResult intersect_validate(const std::span<const VarType> args)
  {
    if (!args[0].is_array()) {
      return ValidatorArgError{0, "Expected an array"};
    }
    if (!args[1].is_array()) {
      return ValidatorArgError{1, "Expected an array"};
    }
    if (args[0].element_type() != args[1].element_type()){
      return ValidatorArgError{1, "Arrays must be the same type"};
    }
    return std::nullopt;
  }

  VarType intersect_return_resolver(const std::span<const VarType> args)
  {
    return args[0];
  }
}
