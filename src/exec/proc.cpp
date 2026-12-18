
#include <shl/common.hpp>
#include <shl/exceptions.hpp>
#include <shl/functional.hpp>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <sys/types.h>
#include <shl/exec/proc.hpp>
#include <system_error>
#include <unistd.h>
#include <variant>


extern "C" {
  extern char** environ;
}


namespace proc {

  static std::vector<char*> make_command (const Process& proc)
  {
    std::vector<char*> argv;
    argv.reserve(proc.args.size() + 2); // executable + nullptr

    argv.push_back(const_cast<char*>(proc.executable.c_str()));

    for (const auto& arg : proc.args) {
      argv.push_back(const_cast<char*>(arg.c_str()));
    }

    argv.push_back(nullptr);
    return argv;
  }

  static std::vector<pid_t> start_processes(RuntimeContext& rc, const std::vector<Process> processes, const std::vector<Pipe>& pipes)
  {
    std::vector<pid_t> pids;
    pids.reserve(processes.size());

    for (size_t i = 0 ; i < processes.size(); ++i)
    {
      posix_spawn_file_actions_t actions;
      posix_spawn_file_actions_init(&actions);

      posix_spawn_file_actions_adddup2(&actions, pipes[i].write, STDOUT_FILENO);

      if (i > 0) {
        posix_spawn_file_actions_adddup2(&actions, pipes[i-1].read, STDIN_FILENO);
      }

      for (const auto& p : pipes)
      {
        posix_spawn_file_actions_addclose(&actions, p.read);
        posix_spawn_file_actions_addclose(&actions, p.write);
      }

      const auto& proc = processes[i];
      auto cmd = make_command(proc);
      pid_t pid{};

      const int error = posix_spawnp(&pid, proc.executable.c_str(), &actions, nullptr, cmd.data(),::environ);

      posix_spawn_file_actions_destroy(&actions);

      if (error != 0)
      {
        rc.err_code = std::error_code(error, std::generic_category());
        break;
      }
      else {
        pids.push_back(pid);
      }
    }

    return pids;
  }

  static bool wait_for_process (const pid_t pid, int& exit_status, std::error_code& ec)
  {
    while (waitpid(pid, &exit_status, 0) == -1)
    {
      ec.clear();

      if (errno == EINTR) {
        continue;
      }

      ec = std::error_code(errno, std::generic_category());
      return false;
    }
    return true;
  }

  static VarValue exec_pipeline (RuntimeContext& rc, const Pipeline& pl, const bool trim)
  {
    std::vector<Pipe> pipes;
    pipes.reserve(pl.processes.size());

    for (size_t i = 0 ; i < pl.processes.size(); ++i)
    {
      int fds[2];

      if (pipe(fds) == -1) {
        throw RuntimeError{"pipe() failed"};
      }
      pipes.emplace_back(fds[0], fds[1]);
    }

    const std::vector<pid_t> pids = start_processes(rc, pl.processes, pipes);

    if (rc.err_code) {
      return make_void_value();
    }

    for (size_t i = 0; i < pipes.size(); ++i)
    {
      close(pipes[i].write);

      if (i + 1 < pipes.size()) {
        close(pipes[i].read);
      }
    }

    ExecResult result;
    result.stdout.reserve(256);

    char buffer[4096];
    while (true)
    {
      // TODO why not write directly into result.stdout ?
      if (const auto n = read(pipes.back().read, buffer, sizeof(buffer)); n > 0) {
        result.stdout.append(buffer, static_cast<size_t>(n));
      }
      else if (n == 0) {
        break;
      }
      else if (errno != EINTR) {
        break;
      }
    }

    close(pipes.back().read);

    int exit_status{}; // exit status of the final process
    bool wait_success{true};

    for (const auto pid : pids)
    {
      std::error_code ec;
      if (!wait_for_process(pid, exit_status, ec))
      {
        if (wait_success) {
          rc.err_code = ec;
        }
        wait_success = false;
      }
    }

    if (!wait_success) {
      return make_void_value();
    }
    else if (WIFEXITED(exit_status))
    {
      if (trim) {
        trim_trailing_inplace(result.stdout);
      }

      result.exit_status = WEXITSTATUS(exit_status);
      return result;
    }
    else if (WIFSIGNALED(exit_status))
    {
      result.exit_status = 128 + WTERMSIG(exit_status);
      return result;
    }
    else {
      throw std::runtime_error{"waitpid() encountered an unexpected error"};
    }
  }

  VarValue create_proc (RuntimeContext& rc, const std::span<const VarValue> args)
  {
    Process proc {.executable = std::get<ShlString>(args[0])};

    if (proc.executable.empty())
    {
      rc.err_code = std::make_error_code(std::errc::invalid_argument);
      return make_void_value();
    }

    for (const auto& arg : args.subspan(1)) {
      proc.args.emplace_back(to_string(arg));
    }

    return proc;
  }

  ValidatorArgResult create_proc_validate(const std::span<const VarType> args)
  {
    if (args[0] != NativeType::String) {
      return ValidatorArgResult{0};
    }
    return std::nullopt;
  }

  static bool is_executable(const fs::path& path)
  {
    std::error_code ec;
    return fs::is_regular_file(path, ec) && ::access(path.c_str(), X_OK) == 0;
  }

  VarValue proc_exists(RuntimeContext&, const std::span<const VarValue> args)
  {
    const auto& name = std::get<ShlString>(args[0]);

    if (name.empty()) {
      return false;
    }

    // Explicit absolute or relative path
    if (name.contains('/')) {
      return is_executable(fs::path{name});
    }

    const auto* env_path = std::getenv("PATH");

    if (!env_path) {
      return false;
    }

    for (const auto& entry : std::string_view{env_path} | vw::split(':'))
    {
      const fs::path dir{std::string(std::from_range, entry)};

      if (is_executable(dir / name)) {
        return true;
      }
    }

    return false;
  }

  // exec //

  VarValue exec (RuntimeContext& rc, const std::span<const VarValue> args)
  {
    rc.err_code.clear();
    const bool trim = args.size() == 2 && std::get<ShlBool>(args[1]);

    if (const auto * proc = std::get_if<Process>(&args[0]); proc)
    {
      Pipeline pipeline = {{*proc}};
      return exec_pipeline(rc, pipeline, trim);
    }
    else
    {
      const auto pipeline = std::get<Pipeline>(args[0]);
      return exec_pipeline(rc, pipeline, trim);
    }
  }

  ValidatorArgResult exec_validate(const std::span<const VarType> args)
  {
    if (!(args[0] == NativeType::Process || args[0] == NativeType::Pipeline)) {
      return ValidatorArgError{0, "Expected process or pipeline"};
    }
    if (args.size() == 2 && args[1] != NativeType::Bool) {
      return ValidatorArgError{1, "Expected bool"};
    }
    return std::nullopt;
  }

  static const ExecResult& require_exec_result(const VarValue& value)
  {
    if (const auto* result = std::get_if<ExecResult>(&value)) {
      return *result;
    }

    throw RuntimeError{"Invalid execution result"};
  }

  VarValue exec_success (RuntimeContext&, const std::span<const VarValue> args)
  {
    return require_exec_result(args[0]).exit_status == 0;
  }

  VarValue exit_status (RuntimeContext&, const std::span<const VarValue> args)
  {
    return static_cast<ShlInt>(require_exec_result(args[0]).exit_status);
  }

  VarValue exec_stdout (RuntimeContext&, const std::span<const VarValue> args)
  {
    return require_exec_result(args[0]).stdout; // TODO this copies
  }

  VarValue exec_stdout_trim (RuntimeContext&, const std::span<const VarValue> args)
  {
    auto trimmed = trim_trailing(require_exec_result(args[0]).stdout);
    return ShlString{trimmed}; // TODO this copies
  }

} // ns proc
