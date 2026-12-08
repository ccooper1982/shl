#pragma once

#include <shl/exec/array.hpp>
#include <shl/exec/core.hpp>
#include <shl/exec/file.hpp>
#include <shl/exec/string.hpp>
#include <shl/exec/proc.hpp>


inline const auto NativeFunctions = []
{
  std::map<std::string_view, NativeFunctionDef> functions;

  for (const auto * natives : {&NativeCoreFunctions,&NativeProcFunctions,&NativeFileFunctions,&NativeArrayFunctions, &NativeStringFunctions}) {
    functions.insert(natives->begin(), natives->end());
  }

  return functions;
}();
