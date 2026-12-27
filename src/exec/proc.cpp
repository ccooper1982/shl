
#include <cstddef>
#include <shl/common.hpp>
#include <shl/exceptions.hpp>
#include <shl/functional.hpp>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <stdexcept>
#include <string_view>
#include <sys/types.h>
#include <shl/exec/proc.hpp>
#include <system_error>
#include <unistd.h>
#include <variant>


extern "C" {
  extern char** environ;
}


namespace proc {

  static bool wait_for_process (const pid_t pid, int& exit_status, std::error_code& ec);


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

  static std::error_code set_nonblocking(const int fd)
  {
    const int flags = fcntl(fd, F_GETFL);

    if (flags == -1 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1) {
      return std::error_code(errno, std::generic_category());
    }

    return {};
  }

  static void terminate_processes(const std::vector<pid_t>& pids)
  {
    for (const auto pid : pids) {
      kill(pid, SIGKILL);
    }

    for (const auto pid : pids)
    {
      int status{};
      std::error_code ec;
      wait_for_process(pid, status, ec);
    }
  }

  static std::vector<pid_t> start_processes(RuntimeContext& rc, const std::vector<Process>& processes, const std::vector<Pipe>& pipes)
  {
    std::vector<pid_t> pids;
    pids.reserve(processes.size());

    for (size_t i = 0 ; i < processes.size(); ++i)
    {
      posix_spawn_file_actions_t actions;
      posix_spawn_file_actions_init(&actions);

      posix_spawn_file_actions_adddup2(&actions, pipes[i].read, STDIN_FILENO);
      posix_spawn_file_actions_adddup2(&actions, pipes[i+1].write, STDOUT_FILENO);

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

  static void close_fd(pollfd& poll_fd)
  {
    if (poll_fd.fd != -1)
    {
      close(poll_fd.fd);
      poll_fd.fd = -1;
    }
  }

  static void close_pipes(const std::vector<Pipe>& pipes)
  {
    for (const auto& p : pipes)
    {
      if (p.read != -1) {
        close(p.read);
      }

      if (p.write != -1) {
        close(p.write);
      }
    }
  }

  static bool can_retry_io(const int error)
  {
    return error == EINTR || error == EAGAIN || error == EWOULDBLOCK;
  }

  /// A surprising amount of code for essentially:
  /// - Set up polling file descriptors.
  /// - Poll:
  ///   - If data is available on the read FD, append it to output.
  ///   - Write to the write FD when there is capacity.
  ///
  /// Most of the code handles errors and edge cases:
  /// - poll() failures.
  /// - Invalid descriptors (POLLNVAL).
  /// - Descriptor errors (POLLERR).
  /// - Partial reads/writes and transient I/O errors.
  /// - POLLHUP indicates that all write ends of the output pipe
  ///   have been closed, but buffered data may still be available.
  ///
  /// The child may stop consuming input before all data has been
  /// written. This is not necessarily an execution error, e.g.:
  ///
  ///     seq 1 100000 | head -n 1
  ///
  /// head outputs the first line and exits, as designed.
  /// Stop writing input, but continue collecting output.
  static std::error_code read_write(int read_fd, int write_fd, const std::string_view input, std::string& output)
  {
    pollfd poll_fds[2] = {
      {write_fd, POLLOUT, 0},
      {read_fd, POLLIN, 0}
    };

    auto& in = poll_fds[0];
    auto& out = poll_fds[1];

    auto ec = set_nonblocking(in.fd);

    if (!ec) {
      ec = set_nonblocking(out.fd);
    }

    if (ec)
    {
      close_fd(in);
      close_fd(out);
      return ec;
    }

    if (input.empty()) {
      close_fd(in);
    }

    char buffer[4096];
    size_t input_pos{};

    while (in.fd != -1 || out.fd != -1)
    {
      const auto ret = poll(poll_fds, 2, -1);

      if (ret == -1)
      {
        if (errno == EINTR)
          continue;

        ec = std::error_code(errno, std::generic_category());
        break;
      }

      if ((in.revents | out.revents) & POLLNVAL)
      {
        ec = std::make_error_code(std::errc::bad_file_descriptor);
        break;
      }

      if (out.revents & POLLERR)
      {
        // can't read, bail
        ec = std::make_error_code(std::errc::io_error);
        break;
      }

      if (in.revents & POLLERR) {
        close_fd(in);
      }
      else if (in.revents & POLLOUT)
      {
        const auto n = write(in.fd,input.data() + input_pos,input.size() - input_pos);

        if (n > 0)
        {
          input_pos += static_cast<size_t>(n);

          if (input_pos == input.size()) {
            close_fd(in);
          }
        }
        else if (n == -1)
        {
          if (errno == EPIPE) {
            close_fd(in);
          }
          else if (!can_retry_io(errno))
          {
            ec = std::error_code(errno, std::generic_category());
            break;
          }
        }
      }

      if (out.revents & (POLLIN | POLLHUP))
      {
        const auto n = read(out.fd, buffer, sizeof(buffer));

        if (n > 0) {
          output.append(buffer, static_cast<size_t>(n));
        }
        else if (n == 0) {
          close_fd(out);
        }
        else if (!can_retry_io(errno))
        {
          ec = std::error_code(errno, std::generic_category());
          break;
        }
      }
    }

    close_fd(in);
    close_fd(out);

    return ec;
  }

  // TODO tidy this, it works and handles errors, but is far too verbose. Use RAII.
  static VarValue exec_pipeline (RuntimeContext& rc, const Pipeline& pl, std::string_view input, const bool trim)
  {
    const auto pipe_count = pl.processes.size() + 1;

    std::vector<Pipe> pipes;
    pipes.reserve(pipe_count);

    for (size_t i = 0; i < pipe_count; ++i)
    {
      if (int fds[2]; pipe(fds) == -1)
      {
        close_pipes(pipes);
        throw RuntimeError{"pipe() failed"};
      }
      else {
        pipes.emplace_back(fds[0], fds[1]);
      }
    }

    const auto pids = start_processes(rc, pl.processes, pipes);

    if (rc.err_code)
    {
      close_pipes(pipes);
      terminate_processes(pids);
      return make_void_value();
    }

    for (size_t i = 0; i < pipes.size(); ++i)
    {
      if (i != 0) {
        close(pipes[i].write);
      }

      if (i + 1 < pipes.size()) {
        close(pipes[i].read);
      }
    }

    ExecResult result;
    result.stdout.reserve(256);

    rc.err_code = read_write(pipes.back().read, pipes.front().write, input, result.stdout);

    if (rc.err_code)
    {
      terminate_processes(pids);
      return make_void_value();
    }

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

    if (trim) {
      trim_trailing_inplace(result.stdout);
    }

    if (WIFEXITED(exit_status)) {
      result.exit_status = WEXITSTATUS(exit_status);
    }
    else if (WIFSIGNALED(exit_status)) {
      result.exit_status = 128 + WTERMSIG(exit_status);
    }
    else {
      throw std::runtime_error{"waitpid() encountered an unexpected error"};
    }

    return result;
  }

  VarValue create_proc (RuntimeContext&, const std::span<const VarValue> args)
  {
    Process proc {.executable = std::get<ShlString>(args[0])};

    if (proc.executable.empty()) {
      throw RuntimeError{"Executable name cannot be empty"};
    }

    for (const auto& arg : args.subspan(1)) {
      proc.args.emplace_back(to_string(arg));
    }

    return proc;
  }

  ValidatorArgResult create_proc_validate(const std::span<const VarType> args)
  {
    using enum NativeType;

    if (args[0] != String) {
      return ValidatorArgError{0, "Expected str"};
    }

    size_t index{1};
    const auto valid = rg::all_of(args.subspan(1), [&index](const VarType t)
      {
        ++index;
        return (t == Int || t == Decimal|| t == String || t == Bool) && !t.is_array();
      });

    return valid ? std::nullopt : std::make_optional<ValidatorArgError>(index-1, std::format("Invalid type: {}", to_string(args[index-1])));
  }

  VarValue proc_exists(RuntimeContext&, const std::span<const VarValue> args)
  {
    auto is_executable = [](const fs::path& path)
    {
      std::error_code ec;
      return fs::is_regular_file(path, ec) && ::access(path.c_str(), X_OK) == 0;
    };

    const auto& name = std::get<ShlString>(args[0]);

    if (name.empty()) {
      return false;
    }

    // Explicit absolute or relative path
    if (name.contains('/')) {
      return is_executable(fs::path{name});
    }

    const auto * env_path = std::getenv("PATH");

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
    std::string_view input;
    bool trim{};
    size_t pipe_proc_index{};

    if (std::holds_alternative<ShlString>(args[0]))
    {
      // exec(str, pipe|proc) or exec(str, pipe|proc, bool)
      input = std::get<ShlString>(args[0]);
      pipe_proc_index = 1;
    }

    if (std::holds_alternative<ShlBool>(args.back())) {
      // trim flag is always last param
      trim = std::get<ShlBool>(args.back());
    }

    if (const auto * proc = std::get_if<Process>(&args[pipe_proc_index]); proc)
    {
      Pipeline pipeline = {{*proc}};
      return exec_pipeline(rc, pipeline, input, trim);
    }
    else
    {
      const auto& pipeline = std::get<Pipeline>(args[pipe_proc_index]);
      return exec_pipeline(rc, pipeline, input, trim);
    }
  }

  // exec(pipe|proc)	           : no input, default output `trim`
  // exec(pipe|proc, bool)       : no input, set `trim`
  // exec(str, pipe|proc)        : input, default `trim`
  // exec(str, pipe|proc, bool)  : input, set `trim`
  ValidatorArgResult exec_validate(const std::span<const VarType> args)
  {
    using enum NativeType;

    if (args[0] == String)
    {
      if (args.size() < 2) {
        return ValidatorArgError{0, "Expected process or pipeline after input"};
      }

      if (!(args[1] == Pipeline || args[1] == Process)) {
        return ValidatorArgError{1, "Expected pipeline or process"};
      }

      if (args.size() == 3 && args[2] != Bool) {
        return ValidatorArgError{2, "Expected bool"};
      }
    }
    else if (args[0] == Pipeline || args[0] == Process)
    {
      if (args.size() > 2) {
        return ValidatorArgError{2, "Unexpected argument"};
      }

      if (args.size() == 2 && args[1] != Bool) {
        return ValidatorArgError{1, "Expected bool"};
      }
    }
    else {
      return ValidatorArgError{0, "Expected str, process or pipeline"};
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
