#pragma once

#include "shl/functional.hpp"
#include <shl/exec/define_natives.hpp>

namespace str
{
  VarValue split(RuntimeContext&, const std::span<const VarValue> args);
  VarValue join(RuntimeContext&, const std::span<const VarValue> args);
  VarValue is_empty(RuntimeContext&, const std::span<const VarValue> args);
  VarValue size(RuntimeContext&, const std::span<const VarValue> args);
  VarValue str_trim(RuntimeContext&, const std::span<const VarValue> args);
  VarValue contains(RuntimeContext&, const std::span<const VarValue> args);
  VarValue starts_with(RuntimeContext&, const std::span<const VarValue> args);
  VarValue ends_with(RuntimeContext&, const std::span<const VarValue> args);

  // validators
  ValidatorArgResult split_validate(const std::span<const VarType> args);
  ValidatorArgResult join_validate(const std::span<const VarType> args);
  ValidatorArgResult contains_validate(const std::span<const VarType> args);
}

inline const std::map<std::string_view, NativeFunctionDef> NativeStringFunctions
{
  DefineVariadic<str::split>{"str::split", array_of(NativeType::String)}
    .unnamed_params(2,2)
    .validator(str::split_validate)(),
  DefineVariadic<str::join>{"str::join", NativeType::String}
    .unnamed_params(2,2)
    .validator(str::join_validate)(),
  DefineNative<str::is_empty>{"str::is_empty", NativeType::Bool}
    .params({{"s", NativeType::String}})(),
  DefineNative<str::size>{"str::size", NativeType::Int}
    .params({{"s", NativeType::String}})(),
  DefineNative<str::str_trim>{"str::trim", NativeType::String}
    .params({{"s", NativeType::String}})(),
  DefineVariadic<str::contains>{"str::contains", NativeType::Bool}
    .unnamed_params(2)
    .validator(str::contains_validate)(),
  DefineNative<str::starts_with>{"str::starts_with", NativeType::Bool}
    .params({{"s", NativeType::String}, {"value", NativeType::String}})(),
  DefineNative<str::ends_with>{"str::ends_with", NativeType::Bool}
    .params({{"s", NativeType::String}, {"value", NativeType::String}})(),
};
