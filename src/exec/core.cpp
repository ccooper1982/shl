#include <shl/ast/expressions.hpp>
#include <shl/common.hpp>
#include <shl/exceptions.hpp>
#include <shl/exec/core.hpp>
#include <shl/exec/file.hpp>
#include <shl/functional.hpp>

#include <fmt/format.h>
#include <fmt/args.h>

#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <format>
#include <optional>
#include <print>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <unistd.h>
#include <variant>


namespace core {

static bool to_var_value (const std::string_view arg, auto& val)
{
  auto [ptr, ec] = std::from_chars(arg.data(), arg.data() + arg.size(), val);
  return ec == std::errc{} && ptr == arg.data() + arg.size();
}


VarValue print(RuntimeContext& ctx, const std::span<const VarValue> args)
{
  for(const auto& val : args)
  {
    std::visit([&](const auto& val)
      {
        using T = std::remove_cvref_t<decltype(val)>;

        if constexpr (std::is_same_v<T, Process>) {
          std::print("Executable: {} , Args: {}", val.executable, val.args.size()); // TODO lazy
        }
        else if constexpr (std::is_same_v<T, Pipeline>) {
          std::print("Pipeline: Processes: {} ", val.processes.size());  // TODO lazy
        }
        else if constexpr (std::is_same_v<T, ExecResult>) {
          std::print("{}", val.stdout);
        }
        else if constexpr (IsShlArray<T>)
        {
          std::print("[");

          for (std::size_t i = 0; i < val->items.size(); ++i)
          {
            if (i != 0) {
              std::print(", ");
            }

            const bool is_str = std::get_if<ShlString>(&val->items[i]);

            if (is_str) {
              std::print("\"");
            }

            print(ctx, std::span{&val->items[i], 1});

            if (is_str) {
              std::print("\"");
            }
          }

          std::print("]");
        }
        else if constexpr (!std::is_same_v<T, std::monostate>) {
          std::print("{}", val);
        }
      },
      val);
  }

  return make_void_value();
}

VarValue println(RuntimeContext& ctx, const std::span<const VarValue> args)
{
  print(ctx, args);
  std::println();
  return make_void_value();
}


VarValue error_code(RuntimeContext& rc, const std::span<const VarValue>)
{
  return rc.err_code.value();
}

VarValue error_message(RuntimeContext& rc, const std::span<const VarValue>)
{
  return rc.err_code.message();
}

/// To exit from any point in the script, a dedicated exception is thrown.
VarValue exit(RuntimeContext&, const std::span<const VarValue> args)
{
  const auto status = std::get<ShlInt>(args[0]);

  if (status < 0 || status > 255) {
    throw RuntimeError{"Exit status must be in range [0,255]"};
  }

  throw ScriptExit{static_cast<int>(status)};
}

fmt::dynamic_format_arg_store<fmt::format_context> make_fmt_store (const std::span<const VarValue> args)
{
  fmt::dynamic_format_arg_store<fmt::format_context> store;

  // args[0] is the format string
  for (const auto& val : args.subspan(1))
  {
    std::visit([&](const auto& value)
    {
      using T = std::decay_t<decltype(value)>;

      if constexpr (IsShlString<T>) {
        store.push_back(value);
      }
      else if constexpr (IsShlArithmetic<T> || IsShlBoolean<T>) {
        store.push_back(value);
      }
      else if constexpr (IsShlArray<T>) {
        store.push_back(to_string(value));
      }
      else {
        throw RuntimeError{"Unsupported type in fmt()"};
      }
    }, val);
  }

  return store;
}

VarValue fmt (RuntimeContext&, const std::span<const VarValue> args)
{
  auto format_string = std::get<ShlString>(args[0]);

  try
  {
    return fmt::vformat(format_string, make_fmt_store(args));
  }
  catch (const fmt::format_error& fe)
  {
    throw RuntimeError{std::format("Format string is invalid: {}", format_string)};
  }
}

ValidatorArgResult fmt_validate(const std::span<const VarType> args)
{
  using enum NativeType;

  if (args[0] != String) {
    return ValidatorArgError{0, "Expected str"};
  }

  size_t index{};
  const bool valid =  rg::all_of(args.subspan(1), [&index](const VarType& var_type)
                      {
                        ++index;
                        const auto native_type = var_type.type();
                        return native_type == Int || native_type == Decimal ||
                               native_type == Bool || native_type == String;
                      });

  return valid ? std::nullopt : std::make_optional<ValidatorArgError>(index, "Invalid type");
}

VarValue prompt (RuntimeContext&, const std::span<const VarValue> args)
{
  const auto& msg = std::get<ShlString>(args[0]);

  std::cout << msg << std::flush;

  ShlString input;

  if (!std::getline(std::cin, input)) {
    throw RuntimeError{"Failed to read input"};
  }

  return input;
}

VarValue script_assert(RuntimeContext& rc, const std::span<const VarValue> args)
{
  if (const auto& cond = std::get<ShlBool>(args[0]); !cond)
  {
    const auto& msg = args.size() == 2 ? std::get<ShlString>(args[1]) : "";
    SourceRegion region;

    if (rc.call_node) {
      region = rc.call_node->source;
    }
    throw ScriptAssert{msg, region};
  }

  return make_void_value();
}

ValidatorArgResult assert_validate(const std::span<const VarType> args)
{
  if (args[0] != NativeType::Bool) {
    return ValidatorArgError{0, "Expected bool"};
  }
  if (args.size() == 2 && args[1] != NativeType::String) {
    return ValidatorArgError{1, "Expected str"};
  }
  return std::nullopt;
}


// env //
VarValue env(RuntimeContext&, const std::span<const VarValue> args)
{
  const auto * value = std::getenv(std::get<ShlString>(args[0]).data());
  return ShlString {value ? value : ""};
}

VarValue env_set(RuntimeContext& rc, const std::span<const VarValue> args)
{
  rc.err_code.clear();

  const auto name = std::get<ShlString>(args[0]).c_str();
  const auto value = std::get<ShlString>(args[1]).c_str();

  if (::setenv(name, value, 1) != 0)
  {
    rc.err_code = std::error_code{errno, std::generic_category()};
    return false;
  }

  return true;
}

VarValue env_exists(RuntimeContext&, const std::span<const VarValue> args)
{
  return std::getenv(std::get<ShlString>(args[0]).data()) != nullptr;
}

VarValue home(RuntimeContext&, const std::span<const VarValue>)
{
  return file::get_home_directory().string();
//   if (const char* home = std::getenv("HOME"); home && *home) {
//     return ShlString{home};
//   }
//   else
//   {
//     passwd pwd;
//     passwd * result{};
//
//     const long suggested_size = sysconf(_SC_GETPW_R_SIZE_MAX);
//
//     std::string buffer;
//     buffer.resize(std::max<size_t>(suggested_size, 2048));
//
//     // TODO noticed during writing docs, getpwuid_r() can return ERANGE: need to retry with a larger buffer
//     if (const int error = getpwuid_r(getuid(), &pwd, buffer.data(), buffer.size(), &result); error != 0) {
//       throw RuntimeError{std::format("getpwuid_r() failed: {}", std::strerror(error))};
//     }
//
//     if (!result || !result->pw_dir || !*result->pw_dir) {
//       throw RuntimeError{"Unable to determine home directory"};
//     }
//
//     return ShlString{result->pw_dir};
//   }
}

// conversion //
template<typename T> requires IsShlSimpleType<std::remove_cvref_t<T>>
VarValue value_cast(const VarValue& from)
{
  auto convert = [](const auto& v) -> VarValue
  {
    using From = std::remove_cvref_t<decltype(v)>;
    using To = std::remove_cvref_t<T>;

    if constexpr (std::is_same_v<To, From>) {
      return v;
    }
    else if constexpr (IsShlString<To> && IsShlArithmetic<From>) {
      return std::to_string(v);
    }
    else if constexpr (IsShlString<To> && IsShlBoolean<From>) {
      return v ? "true" : "false";
    }
    else if constexpr (IsShlInteger<To> && IsShlDecimal<From>)
    {
      constexpr auto min = static_cast<ShlDec>(std::numeric_limits<ShlInt>::min());
      constexpr auto upper = -min;

      if (!std::isfinite(v) || v < min || v >= upper) {
        throw RuntimeError{"Decimal value out of integer range"};
      }

      return static_cast<To>(v);
    }
    else if constexpr (IsShlDecimal<From> && IsShlInteger<To>) {
      return static_cast<To>(v); // int to dec
    }
    else if constexpr (IsShlBoolean<To> && IsShlInteger<From>) {
      return v != 0;
    }
    else if constexpr (IsShlBoolean<To> && IsShlString<From>)
    {
      if (!(v == "1" || v == "0" || v == "true" || v == "false"))
        throw RuntimeError{std::format("Failed to convert string '{}' to bool", v)};

      return v == "true" || v == "1";
    }
    else if constexpr (IsShlInteger<To> && IsShlString<From>)
    {
      ShlInt i;
      if (!to_var_value(trim_trailing(v), i)){
        throw RuntimeError{std::format("Failed to convert string '{}' to int", v)};
      }

      return i;
    }
    else if constexpr (IsShlDecimal<To> && IsShlString<From>)
    {
      ShlDec d;
      if (!to_var_value(trim_trailing(v), d)){
        throw RuntimeError{std::format("Failed to convert string '{}' to dec", v)};
      }
      if (!std::isfinite(d)) {
        throw RuntimeError{"Non-finite decimal value"};
      }

      return d;
    }
    else {
      throw std::runtime_error{"value_cast() called with invalid value"};
    }
  };

  return std::visit(convert, from);
}

VarValue to_int(RuntimeContext&, const std::span<const VarValue> args)
{
  return value_cast<ShlInt>(args[0]);
}

VarValue to_dec(RuntimeContext&, const std::span<const VarValue> args)
{
  return value_cast<ShlDec>(args[0]);
}

VarValue to_bool(RuntimeContext&, const std::span<const VarValue> args)
{
  return value_cast<ShlBool>(args[0]);
}

VarValue to_str(RuntimeContext&, const std::span<const VarValue> args)
{
  return value_cast<ShlString>(args[0]);
}

// argv //
size_t get_argv_index(RuntimeContext& ctx, const std::span<const VarValue> args)
{
  const auto index = std::get<ShlInt>(args[0]);

  if (index < 0 || static_cast<size_t>(index) >= ctx.argv.size()) {
    throw RuntimeError{std::format("argv index out of range: {}", index)};
  }
  return static_cast<size_t>(index);
}

VarValue get_argv_str(RuntimeContext& ctx, const std::span<const VarValue> args)
{
  const auto index = get_argv_index(ctx, args);
  return ctx.argv[index];
}

VarValue get_argv_int(RuntimeContext& ctx, const std::span<const VarValue> args)
{
  const auto index = get_argv_index(ctx, args);
  if (ShlInt val; to_var_value(ctx.argv[index], val))  {
    return val;
  }

  throw RuntimeError{std::format("argv {} cannot be parsed as an integer", index)};
}

VarValue get_argv_dec(RuntimeContext& ctx, const std::span<const VarValue> args)
{
  const auto index = get_argv_index(ctx, args);
  ShlDec val;

  if (!to_var_value(ctx.argv[index], val)) {
    throw RuntimeError{std::format("argv {} cannot be parsed as a decimal", index)};
  }

  if (!std::isfinite(val)) {
    throw RuntimeError{std::format("argv {} cannot be parsed as a decimal: non-finite decimal value", index)};
  }

  return val;
}

// This is intentionally strict: we could return `false` for "0" and "false", with
// everything else being `true`. But then:
//   `./my_script.shl flase`  <-- notice typo
// would return `true` for "flase"
VarValue get_argv_bool(RuntimeContext& ctx, const std::span<const VarValue> args)
{
  const auto index = get_argv_index(ctx, args);
  const std::string_view val = ctx.argv[index];

  if (val == "true" || val == "1") {
    return true;
  }
  else if (val == "false" || val == "0") {
    return false;
  }

  throw RuntimeError{std::format("argv {} with value {} cannot be parsed as a boolean", index, val)};
}

VarValue get_argc(RuntimeContext& ctx, const std::span<const VarValue>)
{
  return static_cast<ShlInt>(ctx.argv.size());
}

} // ns core
