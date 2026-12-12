#pragma once

#include <shl/functional.hpp>

namespace file
{
  VarValue file_create(RuntimeContext& rc, const std::span<const VarValue> args);
  VarValue dir_create(RuntimeContext& rc, const std::span<const VarValue> args);

  VarValue path_rmv(RuntimeContext& rc, const std::span<const VarValue> args);
  VarValue path_rmv_dir(RuntimeContext& rc, const std::span<const VarValue> args);
  VarValue path_exists(RuntimeContext& rc, const std::span<const VarValue> args);
  VarValue path_is_file(RuntimeContext& rc, const std::span<const VarValue> args);
  VarValue path_is_dir(RuntimeContext& rc, const std::span<const VarValue> args);
  VarValue filename(RuntimeContext&, const std::span<const VarValue> args);

  VarValue list(RuntimeContext& rc, const std::span<const VarValue> args);
  bool list_validate(const std::span<const VarType> args);
}


inline const std::map<std::string_view, NativeFunctionDef> NativeFileFunctions
{
  // create
  create_function<file::file_create>("file::create", {{"path", NativeType::String}}, NativeType::Bool),
  create_function<file::dir_create>("dir::create", {{"path", NativeType::String}}, NativeType::Bool),

  // path
  create_function<file::path_rmv>("path::rmv", {{"path", NativeType::String}}, NativeType::Bool),
  create_function<file::path_rmv_dir>("path::rmv_dir", {{"path", NativeType::String}}, NativeType::Bool),
  create_function<file::path_exists>("path::exists", {{"path", NativeType::String}}, NativeType::Bool),
  create_function<file::path_is_file>("path::is_file", {{"path", NativeType::String}}, NativeType::Bool),
  create_function<file::path_is_dir>("path::is_dir", {{"path", NativeType::String}}, NativeType::Bool),
  create_var_function<file::list>("path::list", {NativeType::String, true}, 1, 2, file::list_validate),
  create_function<file::filename>("path::filename", {{"path", NativeType::String}}, NativeType::String),
};
