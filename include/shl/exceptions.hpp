#pragma once

#include "shl/common.hpp"
#include <stdexcept>

class RuntimeError : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

class ScriptExit : public std::runtime_error
{
public:
  ScriptExit(const int status)
    : runtime_error("")
    , m_status(status)
  {

  }

  int exit_status() const { return m_status; }

private:
  int m_status{};
};


class ScriptAssert : public std::runtime_error
{
public:
  ScriptAssert(const std::string_view msg, const SourceRegion sr = {})
    : runtime_error(msg.data())
    , m_region(sr)
  {

  }

  bool has_region() const { return m_region.end != 0 && m_region.start != 0; }
  const SourceRegion& region() const {  return m_region; }

private:
  SourceRegion m_region{};
};
