#pragma once

#include <shl/common.hpp>
#include <shl/functional.hpp>


namespace core
{
  // output
  VarValue print(RuntimeContext&, const std::span<const VarValue> args);
  VarValue println(RuntimeContext& ctx, const std::span<const VarValue> args);

  VarValue fmt (RuntimeContext&, const std::span<const VarValue> args);

  // general
  VarValue exit(RuntimeContext&, const std::span<const VarValue> args);

  VarValue script_assert(RuntimeContext& rc, const std::span<const VarValue> args);
  bool assert_validate(const std::span<const VarType> args);

  // errors
  VarValue error_code(RuntimeContext& rc, const std::span<const VarValue>);
  VarValue error_message(RuntimeContext& rc, const std::span<const VarValue>);

  // env
  VarValue env(RuntimeContext&, const std::span<const VarValue> args);
  VarValue env_set(RuntimeContext&, const std::span<const VarValue> args);
  VarValue env_exists(RuntimeContext&, const std::span<const VarValue> args);
  VarValue home(RuntimeContext&, const std::span<const VarValue>);

  VarValue to_int(RuntimeContext&, const std::span<const VarValue> args);
  VarValue to_dec(RuntimeContext&, const std::span<const VarValue> args);
  VarValue to_bool(RuntimeContext&, const std::span<const VarValue> args);
  VarValue to_str(RuntimeContext&, const std::span<const VarValue> args);

  // argv //
  size_t get_argv_index(RuntimeContext& ctx, const std::span<const VarValue> args);
  VarValue get_argv_str(RuntimeContext& ctx, const std::span<const VarValue> args);
  VarValue get_argv_int(RuntimeContext& ctx, const std::span<const VarValue> args);
  VarValue get_argv_dec(RuntimeContext& ctx, const std::span<const VarValue> args);
  VarValue get_argv_bool(RuntimeContext& ctx, const std::span<const VarValue> args);
  VarValue get_argc(RuntimeContext& ctx, const std::span<const VarValue> args);
}


inline const std::map<std::string_view, NativeFunctionDef> NativeCoreFunctions
{
  create_var_function<core::print>("print", NativeType::Void, 1),
  create_var_function<core::println>("println", NativeType::Void),

  create_var_function<core::fmt>("fmt", NativeType::String, 1),

  create_function<core::exit>("exit", {{"status", NativeType::Int}}, NativeType::Void),

  create_var_function<core::script_assert>("assert", NativeType::Void, 1, 2, core::assert_validate),

  // error
  create_function<core::error_code>("error_code",  NativeType::Int),
  create_function<core::error_message>("error_message", NativeType::String),

  // environment
  create_function<core::home>("home", NativeType::String),
  create_function<core::env>("env::get", {{"name", NativeType::String}}, NativeType::String),
  create_function<core::env_set>("env::set", {{"name", NativeType::String},{"value", NativeType::String}}, NativeType::Void),
  create_function<core::env_exists>("env::exists", {{"name", NativeType::String}}, NativeType::Bool),

  // conversion
  create_var_function<core::to_int>("to_int", NativeType::Int, 1, 1),
  create_var_function<core::to_dec>("to_dec", NativeType::Decimal, 1, 1),
  create_var_function<core::to_bool>("to_bool", NativeType::Bool, 1, 1),
  create_var_function<core::to_str>("to_str", NativeType::String, 1, 1),

  // argv
  create_function<core::get_argc>("arg_count", NativeType::Int),
  create_function<core::get_argv_str>("arg_str", {{"index", NativeType::Int}}, NativeType::String),
  create_function<core::get_argv_int>("arg_int", {{"index", NativeType::Int}}, NativeType::Int),
  create_function<core::get_argv_dec>("arg_dec", {{"index", NativeType::Int}}, NativeType::Decimal),
  create_function<core::get_argv_bool>("arg_bool", {{"index", NativeType::Int}}, NativeType::Bool)
};
