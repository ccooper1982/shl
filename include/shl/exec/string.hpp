#pragma once

#include <shl/exec/define_natives.hpp>

namespace str
{
  VarValue split(RuntimeContext&, const std::span<const VarValue> args);
  VarValue join(RuntimeContext&, const std::span<const VarValue> args);

  // validators
  bool split_validate(const std::span<const VarType> args);
  bool join_validate(const std::span<const VarType> args);
}

inline const std::map<std::string_view, NativeFunctionDef> NativeStringFunctions
{
  DefineVariadic<str::split>{"str::split", array_of(NativeType::String)}
    .unnamed_params(2,2)
    .validator(str::split_validate)(),
  DefineVariadic<str::join>{"str::join", NativeType::String}
    .unnamed_params(2,2)
    .validator(str::join_validate)(),
};
