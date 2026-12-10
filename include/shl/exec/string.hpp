#pragma once

#include <shl/functional.hpp>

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
  create_var_function<str::split>("str::split", {NativeType::String, true}, 2, 2, str::split_validate),
  create_var_function<str::join>("str::join", {NativeType::String, true}, 2, 2, str::join_validate),
};
