#pragma once

#include <spawn.h>
#include <sys/wait.h>

#include <shl/exceptions.hpp>
#include <shl/exec/define_natives.hpp>


namespace proc {

  struct Pipe
  {
    int read{-1};
    int write{-1};
  };

  VarValue create_proc (RuntimeContext& rc, const std::span<const VarValue> args);
  VarValue proc_exists (RuntimeContext& rc, const std::span<const VarValue> args);

  VarValue exec (RuntimeContext& rc, const std::span<const VarValue> args);
  VarValue exec_success (RuntimeContext&, const std::span<const VarValue> args);
  VarValue exec_stdout (RuntimeContext&, const std::span<const VarValue> args);
  VarValue exec_stdout_trim (RuntimeContext&, const std::span<const VarValue> args);
  VarValue exit_status (RuntimeContext&, const std::span<const VarValue> args);

  ValidatorArgResult create_proc_validate(const std::span<const VarType> args);
  ValidatorArgResult exec_validate(const std::span<const VarType> args);

} // ns proc


inline const std::map<std::string_view, NativeFunctionDef> NativeProcFunctions
{
  DefineVariadic<proc::create_proc>{"proc", NativeType::Process}
    .unnamed_params(1)
    .validator(proc::create_proc_validate)(),
  DefineNative<proc::proc_exists>{"proc::exists", NativeType::Bool}
    .params({{"name", NativeType::String}})(),
  DefineVariadic<proc::exec>{"exec", NativeType::ExecResult}
    .unnamed_params(1, 3)
    .validator(proc::exec_validate)(),
  DefineNative<proc::exec_success>{"exec::success", NativeType::Bool}
    .params({{"result", NativeType::ExecResult}})(),
  DefineNative<proc::exec_stdout>{"exec::stdout", NativeType::String}
    .params({{"result", NativeType::ExecResult}})(),
  DefineNative<proc::exec_stdout_trim>{"exec::stdout_trim", NativeType::String}
    .params({{"result", NativeType::ExecResult}})(),
  DefineNative<proc::exit_status>{"exec::exit_code", NativeType::Int}
    .params({{"result", NativeType::ExecResult}})(),
};
