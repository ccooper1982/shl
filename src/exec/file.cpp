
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

  VarValue path_exists(RuntimeContext& rc, const std::span<const VarValue> args)
  {
    const fs::path path {expand_path(std::get<ShlString>(args[0]))};
    return fs::exists(path, rc.err_code) && !rc.err_code;
  }

  VarValue path_rmv(RuntimeContext& rc, const std::span<const VarValue> args)
  {
    fs::remove(expand_path(std::get<ShlString>(args[0])), rc.err_code);
    return !rc.err_code;
  }

  VarValue path_rmv_dir(RuntimeContext& rc, const std::span<const VarValue> args)
  {
    fs::remove_all(expand_path(std::get<ShlString>(args[0])), rc.err_code);
    return !rc.err_code;
  }

  VarValue path_is_file(RuntimeContext& rc, const std::span<const VarValue> args)
  {
    const bool result = fs::is_regular_file(expand_path(std::get<ShlString>(args[0])), rc.err_code);

    if (rc.err_code == std::errc::no_such_file_or_directory) {
      rc.err_code.clear();
    }
    return result;
  }

  VarValue path_is_dir(RuntimeContext& rc, const std::span<const VarValue> args)
  {
    const bool result = fs::is_directory(expand_path(std::get<ShlString>(args[0])), rc.err_code);

    if (rc.err_code == std::errc::no_such_file_or_directory) {
      rc.err_code.clear();
    }
    return result;
  }
}
