#pragma once


#include <shl/common.hpp>
#include <shl/functional.hpp>

namespace array
{
  VarValue append(RuntimeContext&, const std::span<const VarValue> args);
  VarValue remove(RuntimeContext&, const std::span<const VarValue> args);

  // validators
  bool append_validate(const std::span<const VarType> args);
  bool remove_validate(const std::span<const VarType> args);
}


inline const std::map<std::string_view, NativeFunctionDef> NativeArrayFunctions
{
  create_var_function<array::append>("array::append",  {make_variadic_param("dest", true)}, NativeType::Int, 2, array::append_validate),
  create_var_function<array::remove>("array::remove",  {make_variadic_param("array", true)}, NativeType::Int, 2, array::remove_validate),
};
