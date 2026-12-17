
#include <filesystem>
#include <shl/exec/file.hpp>
#include <shl/functional.hpp>

#include <fstream>

namespace file
{
  fs::path expand_path (const std::string_view path)
  {
    if (path.starts_with("~/") || path == "~")
    {
      if (const char * home = std::getenv("HOME"))
      {
        if (path == "~") {
          return fs::path{home};
        }

        return fs::path{home} / std::string{path.substr(2)};
      }
    }

    return path;
  }


  /// Create the file, including parent directories.
  VarValue file_create(RuntimeContext& rc, const std::span<const VarValue> args)
  {
    const fs::path path {expand_path(std::get<ShlString>(args[0]))};

    if (path.has_parent_path())
    {
      if (fs::create_directories(path.parent_path(), rc.err_code); rc.err_code) {
        return false;
      }
    }

    std::ofstream file {path, std::ios::app};
    if (!file.is_open()) {
      rc.err_code = std::error_code(errno, std::generic_category());
    }
    return file.is_open();
  }

  VarValue dir_create(RuntimeContext& rc, const std::span<const VarValue> args)
  {
    const fs::path path {expand_path(std::get<ShlString>(args[0]))};

    fs::create_directories(path, rc.err_code);
    return !rc.err_code;
  }

  VarValue exists(RuntimeContext& rc, const std::span<const VarValue> args)
  {
    const fs::path path {expand_path(std::get<ShlString>(args[0]))};
    return fs::exists(path, rc.err_code) && !rc.err_code;
  }

  VarValue rmv(RuntimeContext& rc, const std::span<const VarValue> args)
  {
    fs::remove(expand_path(std::get<ShlString>(args[0])), rc.err_code);
    return !rc.err_code;
  }

  VarValue rmv_dir(RuntimeContext& rc, const std::span<const VarValue> args)
  {
    fs::remove_all(expand_path(std::get<ShlString>(args[0])), rc.err_code);
    return !rc.err_code;
  }

  VarValue is_file(RuntimeContext& rc, const std::span<const VarValue> args)
  {
    const bool result = fs::is_regular_file(expand_path(std::get<ShlString>(args[0])), rc.err_code);

    if (rc.err_code == std::errc::no_such_file_or_directory) {
      rc.err_code.clear();
    }
    return result;
  }

  VarValue is_dir(RuntimeContext& rc, const std::span<const VarValue> args)
  {
    const bool result = fs::is_directory(expand_path(std::get<ShlString>(args[0])), rc.err_code);

    if (rc.err_code == std::errc::no_such_file_or_directory) {
      rc.err_code.clear();
    }
    return result;
  }


  VarValue filename(RuntimeContext&, const std::span<const VarValue> args)
  {
    const auto path = std::get<ShlString>(args[0]);
    return fs::path{path}.filename().string();
  }

  VarValue parent(RuntimeContext&, const std::span<const VarValue> args)
  {
    const auto path = fs::path{std::get<ShlString>(args[0])};
    return path.parent_path().string();
  }

  VarValue extension(RuntimeContext&, const std::span<const VarValue> args)
  {
    const auto path = fs::path{std::get<ShlString>(args[0])};
    return path.extension().string();
  }

  VarValue stem(RuntimeContext&, const std::span<const VarValue> args)
  {
    const auto path = fs::path{std::get<ShlString>(args[0])};
    return path.stem().string();
  }


  VarValue list(RuntimeContext& rc, const std::span<const VarValue> args)
  {
    rc.err_code.clear();

    const auto& path = std::get<ShlString>(args[0]);
    const bool full_path = args.size() == 2 && std::get<ShlBool>(args[1]);

    auto result = std::make_shared<ShlArray>();
    auto dir = fs::absolute(expand_path(path), rc.err_code);

    if (rc.err_code) {
      return result;
    }

    fs::directory_iterator it{dir, rc.err_code};
    const fs::directory_iterator end;

    while (!rc.err_code && it != end)
    {
      result->items.emplace_back(full_path ? it->path().string() : it->path().filename().string());
      it.increment(rc.err_code);
    }

    if (rc.err_code) {
      result->items.clear();
    }

    return result;
  }

  ValidatorArgResult list_validate(const std::span<const VarType> args)
  {
    if (args[0] != NativeType::String) {
      return ValidatorArgError{0, "Expected str"};
    }
    if (args.size() == 2 && args[1] != NativeType::Bool){
      return ValidatorArgError{1, "Expected bool"};
    }
    return std::nullopt;
  }


//   VarValue list_ext(RuntimeContext& rc, const std::span<const VarValue> args)
//   {
//   }
//
//   bool list_ext_validate(const std::span<const VarType> args)
//   {
//     return args[0] == NativeType::String &&
//            args[1] == NativeType::String &&
//           (args.size() == 2 || args[2] == NativeType::Bool);
//   }

}
