#pragma once


#include <optional>
#include <shl/functional.hpp>

namespace array
{
  VarValue append(RuntimeContext&, const std::span<const VarValue> args);
  VarValue remove(RuntimeContext&, const std::span<const VarValue> args);
  VarValue remove_at(RuntimeContext&, const std::span<const VarValue> args);
  VarValue size(RuntimeContext&, const std::span<const VarValue> args);
  VarValue is_empty(RuntimeContext&, const std::span<const VarValue> args);
  VarValue contains(RuntimeContext&, const std::span<const VarValue> args);
  VarValue sort(RuntimeContext&, const std::span<const VarValue> args);

  // validators
  bool append_validate(const std::span<const VarType> args);
  bool remove_validate(const std::span<const VarType> args);
  bool remove_at_validate(const std::span<const VarType> args);
  bool sort_validate(const std::span<const VarType> args);
  bool size_validate(const std::span<const VarType> args);
  bool is_empty_validate(const std::span<const VarType> args);
  bool contains_validate(const std::span<const VarType> args);
}


inline const std::map<std::string_view, NativeFunctionDef> NativeArrayFunctions
{
  create_var_function<array::append>("array::append",  {make_variadic_param("dest", true)}, NativeType::Int, 2, std::nullopt, array::append_validate),
  create_var_function<array::remove>("array::remove",  {make_variadic_param("array", true)}, NativeType::Int, 2, std::nullopt, array::remove_validate),
  create_var_function<array::remove_at>("array::remove_at",  {make_variadic_param("array", true)}, NativeType::Int, 2, 3, array::remove_at_validate),
  create_var_function<array::sort>("array::sort",  {make_variadic_param("array", true)}, NativeType::Void, 1, 2, array::sort_validate),

  // non-mutating
  create_var_function<array::size>("array::size",  {make_variadic_param("array", false)}, NativeType::Int, 1, 1, array::size_validate),
  create_var_function<array::is_empty>("array::is_empty",  {make_variadic_param("array", false)}, NativeType::Bool, 1, 1, array::is_empty_validate),
  create_var_function<array::contains>("array::contains",  {make_variadic_param("array", false)}, NativeType::Bool, 2, std::nullopt, array::contains_validate),
};
