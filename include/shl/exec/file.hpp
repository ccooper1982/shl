#pragma once

#include <shl/exec/define_natives.hpp>

namespace file
{
  fs::path get_home_directory();

  VarValue file_create(RuntimeContext& rc, const std::span<const VarValue> args);
  VarValue write(RuntimeContext& rc, const std::span<const VarValue> args);
  VarValue append(RuntimeContext& rc, const std::span<const VarValue> args);
  VarValue dir_create(RuntimeContext& rc, const std::span<const VarValue> args);

  VarValue rmv(RuntimeContext& rc, const std::span<const VarValue> args);
  VarValue rmv_dir(RuntimeContext& rc, const std::span<const VarValue> args);
  VarValue exists(RuntimeContext& rc, const std::span<const VarValue> args);
  VarValue is_file(RuntimeContext& rc, const std::span<const VarValue> args);
  VarValue is_dir(RuntimeContext& rc, const std::span<const VarValue> args);
  VarValue filename(RuntimeContext&, const std::span<const VarValue> args);
  VarValue parent(RuntimeContext&, const std::span<const VarValue> args);
  VarValue extension(RuntimeContext&, const std::span<const VarValue> args);
  VarValue stem(RuntimeContext&, const std::span<const VarValue> args);

  VarValue list(RuntimeContext& rc, const std::span<const VarValue> args);
  VarValue list_ext(RuntimeContext& rc, const std::span<const VarValue> args);

  ValidatorArgResult list_validate(const std::span<const VarType> args);
  ValidatorArgResult list_ext_validate(const std::span<const VarType> args);
}


inline const std::map<std::string_view, NativeFunctionDef> NativeFileFunctions
{
  // create
  DefineNative<file::file_create>{"file::create", NativeType::Bool}
    .params({{"path", NativeType::String}})(),
  DefineNative<file::dir_create>{"dir::create", NativeType::Bool}
    .params({{"path", NativeType::String}})(),

  // write
  DefineNative<file::write>{"file::write", NativeType::Bool}
    .params({{"path", NativeType::String}, {"contents", NativeType::String}})(),
  DefineNative<file::append>{"file::append", NativeType::Bool}
    .params({{"path", NativeType::String}, {"contents", NativeType::String}})(),

  // path
  DefineNative<file::rmv>{"path::rmv", NativeType::Bool}
    .params({{"path", NativeType::String}})(),
  DefineNative<file::rmv_dir>{"path::rmv_dir", NativeType::Bool}
    .params({{"path", NativeType::String}})(),
  DefineNative<file::exists>{"path::exists", NativeType::Bool}
    .params({{"path", NativeType::String}})(),
  DefineNative<file::is_file>{"path::is_file", NativeType::Bool}
    .params({{"path", NativeType::String}})(),
  DefineNative<file::is_dir>{"path::is_dir", NativeType::Bool}
    .params({{"path", NativeType::String}})(),
  DefineNative<file::filename>{"path::filename", NativeType::String}
    .params({{"path", NativeType::String}})(),
  DefineNative<file::parent>{"path::parent", NativeType::String}
    .params({{"path", NativeType::String}})(),
  DefineNative<file::extension>{"path::extension", NativeType::String}
    .params({{"path", NativeType::String}})(),
  DefineNative<file::stem>{"path::stem", NativeType::String}
    .params({{"path", NativeType::String}})(),
  DefineVariadic<file::list>{"path::list", array_of(NativeType::String)}
    .unnamed_params(1, 2)
    .validator(file::list_validate)(),
  DefineVariadic<file::list_ext>{"path::list_ext", array_of(NativeType::String)}
    .unnamed_params(2, 3)
    .validator(file::list_ext_validate)()
};
