
#include <filesystem>
#include <fstream>
#include <shl/exec/file.hpp>
#include <shl/functional.hpp>

#include <cstring>
#include <fstream>
#include <pwd.h>
#include <system_error>
#include <unistd.h>


namespace file
{
  fs::path get_home_directory()
  {
    if (const char* home = std::getenv("HOME"); home && *home) {
      return ShlString{home};
    }
    else
    {
      passwd pwd;
      passwd * result{};

      const long suggested_size = sysconf(_SC_GETPW_R_SIZE_MAX);

      std::string buffer;
      buffer.resize(std::max<size_t>(suggested_size, 2048));

      // TODO noticed during writing docs, getpwuid_r() can return ERANGE: need to retry with a larger buffer
      if (const int error = getpwuid_r(getuid(), &pwd, buffer.data(), buffer.size(), &result); error != 0) {
        throw RuntimeError{std::format("getpwuid_r() failed: {}", std::strerror(error))};
      }

      if (!result || !result->pw_dir || !*result->pw_dir) {
        throw RuntimeError{"Unable to determine home directory"};
      }

      return ShlString{result->pw_dir};
    }
  }

  fs::path expand_path(const std::string_view path)
  {
    if (path == "~") {
      return get_home_directory();
    }

    if (path.starts_with("~/"))
    {
      auto relative = path.substr(2);

      // incase `path` is: "~//SomeDir"
      while (relative.starts_with('/')) {
        relative.remove_prefix(1);
      }

      return get_home_directory() / relative;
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

    rc.err_code.clear();

    std::ofstream file{path, std::ios::app};

    if (!file)
    {
      rc.err_code = std::error_code(errno, std::generic_category());
      return false;
    }

    file.close();

    if (!file)
    {
      rc.err_code = std::error_code(errno, std::generic_category());
      return false;
    }

    return true;
  }

  VarValue dir_create(RuntimeContext& rc, const std::span<const VarValue> args)
  {
    const fs::path path {expand_path(std::get<ShlString>(args[0]))};

    fs::create_directories(path, rc.err_code);
    return !rc.err_code;
  }

  // write //

  static VarValue do_file_write(RuntimeContext& rc,const std::span<const VarValue> args,const std::ios::openmode mode)
  {
    rc.err_code.clear();

    const fs::path path{expand_path(std::get<ShlString>(args[0]))};
    const auto& content = std::get<ShlString>(args[1]);

    std::ofstream file{path, std::ios::out | mode};

    if (!file) {
      rc.err_code = std::error_code(errno, std::generic_category());
      return false;
    }

    file << content;
    file.close();

    if (!file) {
      rc.err_code = std::error_code(errno, std::generic_category());
      return false;
    }

    return true;
  }

  VarValue write(RuntimeContext& rc, const std::span<const VarValue> args)
  {
    return do_file_write(rc, args, std::ios::trunc);
  }

  VarValue append(RuntimeContext& rc, const std::span<const VarValue> args)
  {
    return do_file_write(rc, args, std::ios::app);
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
    const auto& path = std::get<ShlString>(args[0]);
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

  // list //

  struct AcceptAll
  {
    bool operator()(const fs::directory_entry&, std::error_code&) const
    {
      return true;
    }
  };

  template<typename Filter = AcceptAll>
  static VarValue do_list(RuntimeContext& rc, const ShlString& path, const bool full_path,Filter filter = {})
  {
    rc.err_code.clear();

    auto result = std::make_shared<ShlArray>();
    const auto dir = fs::absolute(expand_path(path), rc.err_code);

    if (rc.err_code) {
      return result;
    }

    fs::directory_iterator it{dir, rc.err_code};

    while (!rc.err_code && it != fs::directory_iterator{})
    {
      const bool accepted = filter(*it, rc.err_code);

      if (rc.err_code) {
        break;
      }

      if (accepted) {
        result->items.emplace_back(full_path ? it->path().string() : it->path().filename().string());
      }

      it.increment(rc.err_code);
    }

    if (rc.err_code) {
      result->items.clear();
    }

    return result;
  }

  VarValue list(RuntimeContext& rc, const std::span<const VarValue> args)
  {
    const auto& path = std::get<ShlString>(args[0]);
    const bool full_path = args.size() == 2 && std::get<ShlBool>(args[1]);

    return do_list(rc, path, full_path);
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


  VarValue list_ext(RuntimeContext& rc, const std::span<const VarValue> args)
  {
    const auto& path = std::get<ShlString>(args[0]);
    const auto& ext = std::get<ShlString>(args[1]);
    const bool full_path = args.size() == 3 && std::get<ShlBool>(args[2]);

    return do_list(rc, path, full_path, [ext = fs::path(ext)](const fs::directory_entry& e, std::error_code& ec) {
      return e.is_regular_file(ec) && e.path().extension() == ext;
    });
  }

  ValidatorArgResult list_ext_validate(const std::span<const VarType> args)
  {
    if (args[0] != NativeType::String) {
      return ValidatorArgError{0, "Expected str"};
    }
    if (args[1] != NativeType::String) {
      return ValidatorArgError{1, "Expected str"};
    }
    if (args.size() == 3 && args[2] != NativeType::Bool) {
      return ValidatorArgError{2, "Expected bool"};
    }
    return std::nullopt;
  }
}
