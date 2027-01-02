#pragma once

#include <algorithm>
#include <cstdint>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

#include <shl/ast/ast_node.hpp>

#include "shl/ast/expressions.hpp"
#include "shl/functional.hpp"
#include "tree_sitter/api.h"

enum class ErrorCode
{
  ModuleNotExist,
  FunctionDuplicate,
  FunctionNotExist,
  FunctionCallArgType,
  FunctionCallArgVoid,
  FunctionCallArgsCount,
  FunctionCallRefRequired,
  FunctionCallParamNotRef,
  FunctionCallParamRefTypeInvalid,
  FunctionReturnExpression,
  FunctionReturnExprExpected,
  FunctionReturnPaths,
  FunctionReturnVoidArray,
  UnknownParamType,
  UnknownReturnType,
  UnknownVarType,
  VariableDuplicate,
  VariableInitVoid,
  VariableInitType,
  VariableUnknown,
  VariableAssignType,
  VariableAssignOpType,
  BinaryOperandsInvalid,
  BinaryOperandsVoid,
  UnaryOperandInvalid,
  UnaryOperandVoid,
  ArrayCannotInferType,
  ArrayItemTypeMismatch,
  ArrayIndexNotInt,
  ArrayItemType,
  ForEachIterable,
  ExprDivideByZero,
  ConditionNotBool,
  StringLiteralEscapes,
  ReturnFromRoot,
  ContinueInvalid,
  Unsupported,
  SyntaxError,
  OutOfRange,
  Compiler
};

struct Issue
{
  Issue(const std::string_view m, const ErrorCode ec) : msg(m), code(ec)
  {
  }

  Issue(const std::string_view m, const std::optional<SourceRegion>& src, const ErrorCode ec)
    : msg(m)
    , src(src)
    , code(ec)
  {
  }

  Issue(const std::string_view m, const uint32_t from, const uint32_t to, const ErrorCode ec)
    : Issue(m, SourceRegion{from,to}, ec)
  {
  }

  std::string msg;
  std::optional<SourceRegion> src;
  ErrorCode code;
};

class Issues
{
  static constexpr std::string_view ColorRed    = "\033[31m";
  static constexpr std::string_view ColorYellow = "\033[33m";
  static constexpr std::string_view ColorReset  = "\033[0m";

public:
  Issues() = default;
  Issues(const fs::path src_file) : src_path(src_file)
  {}

  void add_error(const std::string_view msg, const ErrorCode ec)
  {
    m_errors.emplace_back(msg, ec);
  }

  void add_error(const std::string_view msg, const SourceRegion& sr, const ErrorCode ec)
  {
    m_errors.emplace_back(msg, sr, ec);
  }

  void add_error(const std::string_view msg, const uint32_t from, const uint32_t to, const ErrorCode ec)
  {
    m_errors.emplace_back(msg, from, to, ec);
  }

  void add_warning(const std::string_view msg, const ErrorCode ec)
  {
    m_warnings.emplace_back(msg, ec);
  }

  void add_warning(const std::string_view msg, const SourceRegion& sr, const ErrorCode ec)
  {
    m_warnings.emplace_back(msg, sr, ec);
  }

  bool have_errors() const
  {
    return !m_errors.empty();
  }

  bool have_warnings() const
  {
    return !m_warnings.empty();
  }

  bool have_issues() const
  {
    return have_errors() || have_warnings();
  }

  size_t get_count(const ErrorCode ec) const
  {
    return rg::count(m_errors, ec, &Issue::code) + rg::count(m_warnings, ec, &Issue::code);
  }

  size_t get_error_count() const
  {
    return m_errors.size();
  }

  void dump (std::ostream& os, std::string_view src) const
  {
    dump_errors(os, src);
    dump_warnings(os, src);
  }

  void dump_errors(std::ostream& os, std::string_view src) const
  {
    if (m_errors.empty()) {
      return;
    }

    os << src_path.string() << ":\n";
    os << ColorRed << "ERRORS " << ColorReset << '\n';

    for (const auto& err : m_errors)
    {
      os << "-> " << err.msg << '\n';
      if (err.src)
        os << std::setw(4) << "> " << src.substr(err.src->start, err.src->end - err.src->start) << '\n';
    }
  }

  void dump_warnings(std::ostream& os, std::string_view src) const
  {
    if (m_warnings.empty()) {
      return;
    }

    os << src_path.string() << ":\n";
    os << ColorYellow << "WARNINGS " << ColorReset << '\n';

    for (const auto& err : m_warnings)
    {
      os << "-> " << err.msg << '\n';
      if (err.src)
        os << std::setw(4) << "> " << src.substr(err.src->start, err.src->end - err.src->start) << '\n';
    }
  }

private:
  fs::path src_path;
  std::vector<Issue> m_errors;
  std::vector<Issue> m_warnings;
};



// TODO improve diagnostic messages
namespace issue
{
  inline void syntax_error (Issues& issues, const TSNode& node)
  {
    const auto start = ts_node_start_point(node);
    const auto start_byte = ts_node_start_byte(node);
    const auto end_byte = ts_node_end_byte(node);

    issues.add_error(std::format("Syntax error at {}:{}", start.row+1, start.column+1), start_byte, end_byte, ErrorCode::SyntaxError);
  }

  inline void out_of_range(Issues& issues, const TSNode& node)
  {
    const auto start = ts_node_start_point(node);
    const auto start_byte = ts_node_start_byte(node);
    const auto end_byte = ts_node_end_byte(node);

    issues.add_error(std::format("Out of range at {}:{}", start.row+1, start.column+1), start_byte, end_byte, ErrorCode::OutOfRange);
  }

  inline void invalid_number(Issues& issues, const TSNode& node)
  {
    const auto start = ts_node_start_point(node);
    const auto start_byte = ts_node_start_byte(node);
    const auto end_byte = ts_node_end_byte(node);

    issues.add_error(std::format("Invalid number at {}:{}", start.row+1, start.column+1), start_byte, end_byte, ErrorCode::OutOfRange);
  }

  inline void compiler_error (Issues& issues, const AstNode& node, const std::string_view msg = "")
  {
    // TODO get the call site
    issues.add_error(std::format("The compiler fell over: {}", msg), node.source, ErrorCode::Compiler);
  }

  inline void unknown_param_type (Issues& issues, const AstNode& node)
  {
    issues.add_error("Unknown parameter type", node.source, ErrorCode::UnknownParamType);
  }

  inline void unknown_variable_type (Issues& issues, const AstNode& node)
  {
    issues.add_error("Unknown variable type", node.source, ErrorCode::UnknownVarType);
  }

  inline void unknown_return_type(Issues& issues, const std::string_view func, const std::string_view type)
  {
    issues.add_error(std::format("Unknown return type '{}' for {}", type, func), ErrorCode::UnknownReturnType);
  }

  inline void module_not_exist (Issues& issues, const AstNode& node, const std::string_view func)
  {
    issues.add_error(std::format("Module does not exist: {}", func), node.source, ErrorCode::ModuleNotExist);
  }

  inline void func_duplicate (Issues& issues, const AstNode& node, const std::string_view func)
  {
    issues.add_error(std::format("Function already defined: {}", func), node.source, ErrorCode::FunctionDuplicate);
  }

  inline void func_native_exists (Issues& issues, const AstNode& node, const std::string_view func)
  {
    issues.add_error(std::format("Function defined in core: {}", func), node.source, ErrorCode::FunctionDuplicate);
  }

  inline void func_not_exist (Issues& issues, const AstNode& node, const std::string_view func)
  {
    issues.add_error(std::format("Function does not exist: {}", func), node.source, ErrorCode::FunctionNotExist);
  }

  inline void func_arg_type (Issues& issues, const AstNode& node, const std::string_view arg_name, const VarType exp, const VarType actual)
  {
    issues.add_error(
      std::format("Function call has invalid type for argument '{}'. Expected: {}, got {}",
        arg_name,
        to_string(exp),
        to_string(actual)),
      node.source, ErrorCode::FunctionCallArgType);
  }

  inline void func_arg_native_type (Issues& issues, const AstNode& node, const size_t arg_index, const std::string_view msg = "")
  {
    issues.add_error(
      std::format("Invalid argument {}. {}", arg_index, msg),
      node.source,
      ErrorCode::FunctionCallArgType);
  }

  inline void func_arg_void (Issues& issues, const AstNode& node, const std::string_view arg_name)
  {
    issues.add_error(std::format("Parameter '{}' in function call is void", arg_name), node.source, ErrorCode::FunctionCallArgVoid);
  }

  inline void func_arg_count (Issues& issues, const AstNode& node, const size_t expected_args, const size_t n_args)
  {
    issues.add_error(std::format("Function called with {} arguments. Expected {}", n_args, expected_args),
      node.source,
      ErrorCode::FunctionCallArgsCount);
  }

  inline void func_arg_native_count (Issues& issues, const AstNode& node, const size_t n_args, const size_t min_args, const std::optional<size_t> max_args)
  {
    const auto min_args_msg = min_args ? std::format("Requires at least {}.", min_args) : "";
    const auto max_args_msg = max_args ? std::format("Maximum is {}", *max_args) : "";

    issues.add_error(std::format("Function called with {} arguments. {} {}", n_args, min_args_msg, max_args_msg),
      node.source,
      ErrorCode::FunctionCallArgsCount);
  }

  inline void func_arg_ref_required (Issues& issues, const AstNode& node, const std::string_view param_name, const size_t param_index)
  {
    issues.add_error(std::format("Function argument {} requires explicit 'ref': {}", param_index, param_name),
      node.source,
      ErrorCode::FunctionCallRefRequired);
  }

  inline void func_arg_not_ref (Issues& issues, const AstNode& node, const std::string_view param_name, const size_t param_index)
  {
    issues.add_error(std::format("Function argument {} is not a reference: {}", param_index, param_name),
      node.source,
      ErrorCode::FunctionCallParamNotRef);
  }

  inline void func_arg_ref_type (Issues& issues, const AstNode& node, const std::string_view param_name)
  {
    issues.add_error(std::format("ref parameter {} must be a variable", param_name),
      node.source,
      ErrorCode::FunctionCallParamRefTypeInvalid);
  }

  inline void func_return_path (Issues& issues, const std::string_view func_name)
  {
    issues.add_warning(std::format("Function '{}' may not return a value on all paths", func_name), ErrorCode::FunctionReturnPaths);
  }

  inline void func_return_void_array (Issues& issues, const std::string_view func_name)
  {
    issues.add_error(std::format("Function '{}()' returns void[]", func_name), ErrorCode::FunctionReturnVoidArray);
  }

  inline void return_type_from_func (Issues& issues, const AstNode& node)
  {
    issues.add_error("Return type of expression incompatible with function", node.source, ErrorCode::FunctionReturnExpression);
  }

  inline void func_return_val_expected(Issues& issues, const AstNode& node)
  {
    issues.add_error("Function does not return value", node.source, ErrorCode::FunctionReturnExprExpected);
  }

  inline void func_return_val_expected(Issues& issues, const std::string_view func_name)
  {
    issues.add_error(std::format("Function does not return value: {}()", func_name), ErrorCode::FunctionReturnExprExpected);
  }

  inline void var_duplicate (Issues& issues, const AstNode& node)
  {
    issues.add_error("Variable already defined", node.source, ErrorCode::VariableDuplicate);
  }

  inline void var_init_void (Issues& issues, const AstNode& node)
  {
    issues.add_error("Cannot intialise variable from void", node.source, ErrorCode::VariableInitVoid);
  }

  inline void var_init_type_differ (Issues& issues, const AstNode& node)
  {
    issues.add_error("Variable initialised type incompatible from explicit type", node.source, ErrorCode::VariableInitType);
  }

  inline void var_assign_type_differ (Issues& issues, const AstNode& node, const std::string_view exp, const std::string_view actual)
  {
    issues.add_error(std::format("Variable assign type incompatible. Expected {} got {}", exp, actual), node.source, ErrorCode::VariableAssignType);
  }

  inline void var_assign_op_invalid (Issues& issues, const AstNode& node, const std::string_view op, const std::string_view type)
  {
    issues.add_error(std::format("Variable assign operator {} incompatible with {}", op, type),
      node.source,
      ErrorCode::VariableAssignOpType);
  }

  inline void var_unexpected_type (Issues& issues, const AstNode& node, const VarName name, const std::string_view type, const std::string_view expected)
  {
    issues.add_error(std::format("Variable {} is {}, but expected {}", name, type, expected),
      node.source,
      ErrorCode::VariableAssignType);
  }

  // TODO decide: don't think we need the 'var' param since displayed from node.source
  inline void var_unknown (Issues& issues, const AstNode& node, const std::string_view var)
  {
    issues.add_error(std::format("Variable not declared: {}", var), node.source, ErrorCode::VariableUnknown);
  }

  inline void unsupported (Issues& issues, const AstNode& node, const std::string_view feature)
  {
    issues.add_error(std::format("Unsupported feature: {}", feature), node.source, ErrorCode::Unsupported);
  }

  inline void binary_operands_invalid (Issues& issues, const AstNode& node)
  {
    issues.add_error("Binary expression operands have incompatible types", node.source, ErrorCode::BinaryOperandsInvalid);
  }

  inline void binary_operands_void (Issues& issues, const AstNode& node)
  {
    issues.add_error("Void operand(s) in binary expression", node.source, ErrorCode::BinaryOperandsVoid);
  }

  inline void unary_operand_invalid (Issues& issues, const AstNode& node)
  {
    issues.add_error("Unary expression operand has incompatible type", node.source, ErrorCode::UnaryOperandInvalid);
  }

  inline void unary_operand_void (Issues& issues, const AstNode& node)
  {
    issues.add_error("Void operand in unary expression", node.source, ErrorCode::UnaryOperandVoid);
  }

  inline void condition_not_bool (Issues& issues, const AstNode& node)
  {
    issues.add_error("Condition expression is not boolean", node.source, ErrorCode::ConditionNotBool);
  }

  inline void return_from_root (Issues& issues, const AstNode& node)
  {
    issues.add_error("Cannot return from script root. Use exit().", node.source, ErrorCode::ReturnFromRoot);
  }

  inline void expr_divide_by_zero (Issues& issues, const AstNode& node)
  {
    issues.add_error("Divide by 0", node.source, ErrorCode::ExprDivideByZero);
  }

  inline void array_item_mismatch (Issues& issues, const AstNode& node)
  {
    issues.add_error("Array items are not the same type", node.source, ErrorCode::ArrayItemTypeMismatch);
  }

  inline void array_items_empty (Issues& issues, const AstNode& node)
  {
    issues.add_error("Array cannot be initialised empty. Cannot infer item type", node.source, ErrorCode::ArrayCannotInferType);
  }

  inline void array_item_type (Issues& issues, const AstNode& node)
  {
    issues.add_error("Array item type invalid", node.source, ErrorCode::ArrayItemType);
  }

  inline void array_index_type (Issues& issues, const AstNode& node)
  {
    issues.add_error("Array index must be an int", node.source, ErrorCode::ArrayIndexNotInt);
  }

  inline void str_literal_escapes (Issues& issues, const AstNode& node)
  {
    issues.add_error("String literal has invalid escape character(s)", node.source, ErrorCode::StringLiteralEscapes);
  }

  inline void foreach_iterable_type(Issues& issues, const AstNode& node)
  {
    issues.add_error("Foreach iterable expression must be an array", node.source, ErrorCode::ForEachIterable);
  }

  inline void ternary_exprs_differ(Issues& issues, const AstNode& node, const std::string_view true_type, const std::string_view false_type)
  {
    issues.add_error(std::format("Ternary expressions do not resolve to the same type: {} and {}", true_type, false_type),
      node.source,
      ErrorCode::ForEachIterable);
  }

  inline void continue_invalid(Issues& issues, const AstNode& node)
  {
    issues.add_error("continue only permitted in a loop", node.source, ErrorCode::ContinueInvalid);
  }

  inline void break_invalid(Issues& issues, const AstNode& node)
  {
    issues.add_error("break only permitted in a loop", node.source, ErrorCode::ContinueInvalid);
  }
}
