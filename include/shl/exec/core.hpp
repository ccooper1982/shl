#pragma once

#include "shl/functional.hpp"
#include <shl/common.hpp>
#include <shl/exec/define_natives.hpp>


namespace core
{
  // output
  VarValue print(RuntimeContext&, const std::span<const VarValue> args);
  VarValue println(RuntimeContext& ctx, const std::span<const VarValue> args);

  VarValue fmt (RuntimeContext&, const std::span<const VarValue> args);
  ValidatorArgResult fmt_validate(const std::span<const VarType> args);

  // input
  VarValue prompt (RuntimeContext&, const std::span<const VarValue> args);

  // general
  VarValue exit(RuntimeContext&, const std::span<const VarValue> args);

  VarValue script_assert(RuntimeContext& rc, const std::span<const VarValue> args);
  ValidatorArgResult assert_validate(const std::span<const VarType> args);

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
  // output
  DefineVariadic<core::print>{"print"}
    .unnamed_params(1)(),
  DefineVariadic<core::println>{"println"}(),
  DefineVariadic<core::fmt>{"fmt", NativeType::String}
    .unnamed_params(1)
    .validator(core::fmt_validate)(),
  DefineNative<core::exit>{"exit", NativeType::Void}
    .params({{"status", NativeType::Int}})(),
  DefineVariadic<core::script_assert>{"assert"}
    .unnamed_params(1, 2)
    .validator(core::assert_validate)(),

  // input
  DefineNative<core::prompt>{"prompt", NativeType::String}
    .params({{"msg", NativeType::String}})(),

  // error
  DefineNative<core::error_code>{"error_code", NativeType::Int}(),
  DefineNative<core::error_message>{"error_message", NativeType::String}(),

  // environment
  DefineNative<core::home>{"home", NativeType::String}(),
  DefineNative<core::env>{"env::get", NativeType::String}
    .params({{"name", NativeType::String}})(),
  DefineNative<core::env_set>{"env::set", NativeType::Bool}
    .params({{"name", NativeType::String}, {"value", NativeType::String}})(),
  DefineNative<core::env_exists>{"env::exists", NativeType::Bool}
    .params({{"name", NativeType::String}})(),

  // conversion
  DefineVariadic<core::to_int>{"to_int", NativeType::Int}
    .unnamed_params(1,1)(),
  DefineVariadic<core::to_dec>{"to_dec", NativeType::Decimal}
    .unnamed_params(1,1)(),
  DefineVariadic<core::to_bool>{"to_bool", NativeType::Bool}
    .unnamed_params(1,1)(),
  DefineVariadic<core::to_str>{"to_str", NativeType::String}
    .unnamed_params(1,1)(),

  // argv
  DefineNative<core::get_argc>{"arg_count", NativeType::Int}(),
  DefineNative<core::get_argv_str>{"arg_str", NativeType::String}
    .params({{"index", NativeType::Int}})(),
  DefineNative<core::get_argv_int>{"arg_int", NativeType::Int}
    .params({{"index", NativeType::Int}})(),
  DefineNative<core::get_argv_dec>{"arg_dec", NativeType::Decimal}
    .params({{"index", NativeType::Int}})(),
  DefineNative<core::get_argv_bool>{"arg_bool", NativeType::Bool}
    .params({{"index", NativeType::Int}})(),
};
