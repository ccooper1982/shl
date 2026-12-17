#pragma once

#include <shl/exec/define_natives.hpp>

namespace array
{
  VarValue append(RuntimeContext&, const std::span<const VarValue> args);
  VarValue remove(RuntimeContext&, const std::span<const VarValue> args);
  VarValue remove_at(RuntimeContext&, const std::span<const VarValue> args);
  VarValue size(RuntimeContext&, const std::span<const VarValue> args);
  VarValue is_empty(RuntimeContext&, const std::span<const VarValue> args);
  VarValue contains(RuntimeContext&, const std::span<const VarValue> args);
  VarValue sort(RuntimeContext&, const std::span<const VarValue> args);
  VarValue intersect(RuntimeContext&, const std::span<const VarValue> args);

  // validators
  ValidatorArgResult append_validate(const std::span<const VarType> args);
  ValidatorArgResult remove_validate(const std::span<const VarType> args);
  ValidatorArgResult remove_at_validate(const std::span<const VarType> args);
  ValidatorArgResult sort_validate(const std::span<const VarType> args);
  ValidatorArgResult size_validate(const std::span<const VarType> args);
  ValidatorArgResult is_empty_validate(const std::span<const VarType> args);
  ValidatorArgResult contains_validate(const std::span<const VarType> args);
  ValidatorArgResult intersect_validate(const std::span<const VarType> args);

  // return resolvers
  VarType intersect_return_resolver(const std::span<const VarType> args);
}


inline const std::map<std::string_view, NativeFunctionDef> NativeArrayFunctions
{
  // mutating
  DefineVariadic<array::append>{"array::append", NativeType::Int}
    .params({make_variadic_param("dest", true)}, 2)
    .validator(array::append_validate)(),
  DefineVariadic<array::remove>{"array::remove", NativeType::Int}
    .params({make_variadic_param("array", true)}, 2)
    .validator(array::remove_validate)(),
  DefineVariadic<array::remove_at>{"array::remove_at", NativeType::Int}
    .params({make_variadic_param("array", true)}, 2, 3)
    .validator(array::remove_at_validate)(),
  DefineVariadic<array::sort>{"array::sort"}
    .params({make_variadic_param("array", true)}, 1, 2)
    .validator(array::sort_validate)(),

  // non-mutating
  DefineVariadic<array::size>{"array::size", NativeType::Int}
    .params({make_variadic_param("array")}, 1, 1)
    .validator(array::size_validate)(),
  DefineVariadic<array::is_empty>{"array::is_empty", NativeType::Bool}
    .params({make_variadic_param("array")}, 1, 1)
    .validator(array::is_empty_validate)(),
  DefineVariadic<array::contains>{"array::contains", NativeType::Bool}
    .params({make_variadic_param("array")}, 2)
    .validator(array::contains_validate)(),
  DefineVariadic<array::intersect>{"array::intersect"}
    .params({make_variadic_param("array")}, 2, 2)
    .validator(array::intersect_validate)
    .return_resolver(array::intersect_return_resolver)(),
};
