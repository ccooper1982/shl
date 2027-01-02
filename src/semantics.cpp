#include <algorithm>
#include <iostream>
#include <shl/ast/ast_node.hpp>
#include "shl/functional.hpp"
#include <shl/ast/ast.hpp>
#include <shl/ast/expressions.hpp>
#include <shl/issues.hpp>
#include <shl/semantics.hpp>

#include <cstddef>
#include <exception>
#include <memory>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>


// Semantic checker
//  │
//  ├── type resolution
//  ├── symbol/function lookup
//  ├── type checking
//  └── diagnostics

void Semantics::process(Script& script)
{
  if (!(script.ast && script.issues)) {
    throw std::runtime_error{"Ast and/or Issues not allocated"};
  }

  Context ctx(*script.ast, *script.issues);

  process_function_signatures(ctx);

  m_symbol_table.enter_scope(&ctx.ast.block);

  process_block(ctx, ctx.ast, ctx.ast.block, false);
  process_function_bodies(ctx, ctx.ast.block);

  if (!ctx.issues.have_errors()) {
    process_function_return_paths(ctx);
  }

  m_symbol_table.exit_scope();
}

/// A basic check, without implementing a control flow graph, to ensure functions return a value.
/// This creates a warning rather than an error because the check is
/// not completely determined.
///
/// Expressions are not evaluated at compile time, i.e.:
//    fn foo1() -> int
//    {
//        while (true) {
//          return 1;
//        }
//    }
/// We don't know that this loop will always execute (similar for `if(true)`).
void Semantics::process_function_return_paths(Context& ctx)
{
  auto has_return = [this](const NodeBlock& block, const bool recurse)
  {
    return expression_count<Return>(block, recurse) > 0;
  };

  walk_nodes<FunctionDef>(ctx.ast.block.nodes(), [&ctx, has_return, this](const FunctionDef& def)
  {
    if (!m_symbol_table.has_function(def.name)) {
      return;
    }

    const auto ret_type = m_symbol_table.get_function(def.name).return_type;

    if (ret_type == NativeType::Void || has_return(def.body, false))
      return;

    // TODO revisit this: it only visits If blocks, which may suffice, but review.
    auto condition_nodes = vw::filter([](const NodePtr<AstNode>& n){ return n->is_node_type(NodeType::ConditionIf); });

    bool returns{};
    for (const auto& node : def.body.nodes() | condition_nodes)
    {
      bool all_paths_return{};

      const auto& condition = static_cast<const ConditionIf&>(*node);

      all_paths_return = has_return(condition.if_body(), true);

      for(const auto& elif : condition.else_if) {
        all_paths_return &= has_return(elif.body, true);
      }

      if (condition.have_else()) {
        all_paths_return &= has_return(*condition.else_body, true);
      }
      else {
        all_paths_return = false; // no else, so the if/elseif is not gauranteed to return
      }

      returns = all_paths_return;

      if (all_paths_return)
        return;
    }


    if (!returns) {
      issue::func_return_path(ctx.issues, def.name);
    }
  });
}

// blocks //

void Semantics::process_function_block(Context& ctx, const FunctionDef& def)
{
  m_symbol_table.enter_scope(&def.body);

  if (m_symbol_table.has_function(def.name))
  {
    const auto& resolved_func = m_symbol_table.get_function(def.name);
    const bool expect_return_expr = resolved_func.return_type != NativeType::Void &&
                                    resolved_func.return_type != unresolved_type;

    if (expect_return_expr && expression_count<Return>(def.body) == 0) {
      issue::func_return_val_expected(ctx.issues, def.name);
    }

    // if param type is invalid, the function will not be in the symbol table
    for(const auto& param : def.get_params()) {
      m_symbol_table.add_variable(param, def.source.start);
    }
  }

  process_block(ctx, def, def.body, false);

  m_symbol_table.exit_scope();
}

void Semantics::process_loop_block(Context& ctx, const AstNode& parent, const LoopWhile& loop)
{
  m_symbol_table.enter_scope(&loop.body);

  ++m_loop_depth;
  process_block(ctx, parent, loop.body, false);
  --m_loop_depth;

  m_symbol_table.exit_scope();
}

void Semantics::process_loop_block(Context& ctx, const AstNode& parent, const LoopForEach& loop, const VarType element_type)
{
  m_symbol_table.enter_scope(&loop.body);

  // add the loop's iterable variable to symbol map:
  //  for (name : ["a", "b"]) {}
  // we're adding `name` to this block's symbol tree
  m_symbol_table.add_variable(loop.var_name, element_type, loop.source.start);

  ++m_loop_depth;
  process_block(ctx, parent, loop.body, false);
  --m_loop_depth;

  m_symbol_table.exit_scope();
}


void Semantics::process_block(Context& ctx, const AstNode& parent, const NodeBlock& block, const bool add_scope)
{
  try
  {
    if (add_scope) {
      m_symbol_table.enter_scope(&block);
    }

    for(const auto& node : block.nodes() | vw::filter(is_node_executable))
    {
      switch (node->node_type())
      {
        case NodeType::VariableDecl:
          process_variable_declaration(ctx, block, static_cast<const VariableDecl&>(*node));
          break;
        case NodeType::VariableAssign:
          process_variable_assign(ctx, block, static_cast<const VariableAssign&>(*node));
          break;
        case NodeType::ConditionIf:
          process_condition(ctx, parent, block, static_cast<const ConditionIf&>(*node));
          break;
        case NodeType::LoopWhile:
          process_while(ctx, parent, block, static_cast<const LoopWhile&>(*node));
          break;
        case NodeType::LoopForEach:
          process_for_each(ctx, parent, block, static_cast<const LoopForEach&>(*node));
          break;
        case NodeType::Expression:
          handle_expression(ctx, parent, block, static_cast<const Expression&>(*node));
          break;
        case NodeType::Continue:
        {
          if (m_loop_depth == 0) {
            issue::continue_invalid(ctx.issues, *node);
          }
          break;
        }
        case NodeType::Break:
        {
          if (m_loop_depth == 0) {
            issue::break_invalid(ctx.issues, *node);
          }
          break;
        }
        default:
          std::unreachable();
          break;
      }
    }

    if (add_scope) {
      m_symbol_table.exit_scope();
    }
  }
  catch (const std::exception& ex)
  {
    std::cerr << ex.what();
    issue::compiler_error(ctx.issues, block);
  }
}


// Functions //

void Semantics::process_function_signatures(Context& ctx)
{
  walk_nodes<FunctionDef>(ctx.ast.block.nodes(), [&, this](const FunctionDef& def)
  {
    // overloading not permitted yet
    if (m_symbol_table.has_function(def.name))
    {
      issue::func_duplicate(ctx.issues, def, def.name);
      return;
    }

    // user defined function with same name as a native function
    if (m_symbol_table.has_native_function(def.name))
    {
      issue::func_native_exists(ctx.issues, def, def.name);
      return;
    }

    const auto return_type = m_symbol_table.get_type(def.return_type);
    if (!return_type)
    {
      issue::unknown_return_type(ctx.issues, def.name, def.return_type);
      return;
    }
    else if (return_type.is_array_of(NativeType::Void))
    {
      issue::func_return_void_array(ctx.issues, def.name);
      return;
    }

    std::vector<ResolvedSymbol> resolved_params;
    resolved_params.reserve(def.param_count());

    for (const auto& param : def.get_params())
    {
      if (const auto type = m_symbol_table.get_type(param.type_name); type) {
        resolved_params.emplace_back(param.param_name, type, param.is_ref);
      }
      else
      {
        issue::unknown_param_type(ctx.issues, param);
        return;
      }
    }

    m_symbol_table.add_function(def, std::move(resolved_params), return_type);
  });
}


void Semantics::process_function_bodies(Context& ctx, const NodeBlock& block)
{
  walk_nodes<FunctionDef>(block.nodes(), [&ctx, this](const FunctionDef& def)
  {
    process_function_block(ctx, def);
  });
}

void Semantics::process_variable_declaration(Context& ctx, const NodeBlock& block, const VariableDecl& decl)
{
  if (m_symbol_table.scope_has_variable(decl.var_name, block))
  {
    issue::var_duplicate(ctx.issues, decl);
    return;
  }

  VarType var_type, init_type;

  var_type.is_array(decl.is_array());

  if (decl.has_explicit_type())
  {
    if (const auto type = m_symbol_table.get_type(decl.var_type); !type)
    {
      issue::unknown_variable_type(ctx.issues, decl);
      return;
    }
    else if (type == NativeType::Void) {
      issue::var_init_void(ctx.issues, decl);
    }
    else {
      var_type = type;
    }
  }

  if (decl.has_initialiser())
  {
    init_type = handle_expression(ctx, decl, block, *decl.initialiser);

    if (init_type == NativeType::Void)
    {
      issue::var_init_void(ctx.issues, decl);
      return;
    }
    else if (init_type == unresolved_type) {
      return;
    }
  }

  // initialiser type and explicit type must agree: `a :int = "borked"`
  if (decl.has_initialiser() && decl.has_explicit_type() && var_type != init_type) {
    issue::var_init_type_differ(ctx.issues, decl);
  }
  else {
    m_symbol_table.add_variable(decl.var_name, decl.has_initialiser() ? init_type : var_type, decl.source.start);
  }
}

void Semantics::process_variable_assign(Context& ctx, const NodeBlock& block, const VariableAssign& assign)
{
  if (!m_symbol_table.has_visible_variable(assign.name, block, assign.source.start))
  {
    issue::var_unknown(ctx.issues, assign, assign.name);
    return;
  }

  // a = b;
  // a is target
  // b is source
  const auto target_type = m_symbol_table.get_variable(assign.name, block).type;

  // annoying special case: assigning an existing array to empty:
  //   d := [1,2,3];
  //   d = []; # <---
  // handle_expression() will return unresolved_type for `[]` since the type can't be inferred,
  // but the executor knows the type at runtime, so we allow this and early exit
  if (target_type.is_array() && assign.value->is_expr_type(ExpressionType::Array)
                             && static_cast<const ArrayLiteral&>(*assign.value).items.empty()) {
    return;
  }

  const auto source_type = handle_expression(ctx, assign, block, *assign.value);

  // if variable is subscript: `my_array[0]`
  if (assign.is_subscript())
  {
    // is target an array
    if (!target_type.is_array())
    {
      issue::var_unexpected_type(ctx.issues, assign, assign.name, to_string(target_type), to_string(VarType{target_type.type(), true}));
      return;
    }

    // is index expression an int: `my_array["42"] = 5;`
    const auto index_expr_type = handle_expression(ctx, assign, block, *assign.index);

    if (index_expr_type != NativeType::Int)
    {
      issue::array_index_type(ctx.issues, assign);
      return;
    }

    // is item type same as source type: my_int_array[0] = "asda"
    if (source_type.type() != target_type.type())
    {
      issue::var_assign_type_differ(ctx.issues, assign, to_string(target_type), to_string(source_type));
      return;
    }
  }
  else
  {
    // not subscript, so assigning the array
    //   d = ["b"]; # array types must match(i.e. int[] == str[] not permitted)
    if (source_type != target_type)
    {
      issue::var_assign_type_differ(ctx.issues, assign, to_string(target_type), to_string(source_type));
      return;
    }
  }

  // compound assignment applies to both scalar and arrays:
  //  my_var += 1;
  //  my_array[0] += 1;
  // but source cannot be an array, i.e.:
  //  my_var += [1];
  //  my_array[0] += [1];
  if (assign.op != AssignOperator::Assign)
  {
    // += : int, dec, str
    // -= : int, dec
    if (source_type.is_array()) {
      issue::var_assign_op_invalid(ctx.issues, assign, to_string(assign.op), to_string(source_type));
    }
    else
    {
      const bool valid = (assign.op == AssignOperator::Add && (target_type.is_type(NativeType::Int) || target_type.is_type(NativeType::Decimal) || target_type.is_type(NativeType::String))) ||
                         (assign.op == AssignOperator::Sub && (target_type.is_type(NativeType::Int) || target_type.is_type(NativeType::Decimal)));

      if (!valid) {
        issue::var_assign_op_invalid(ctx.issues, assign, to_string(assign.op), to_string(target_type));
      }
    }
  }
}

// Expressions //

VarType Semantics::process_expression(Context& ctx, const AstNode& parent, const NodeBlock& block, const FunctionCall& call)
{
  const bool is_native_function = m_symbol_table.has_native_function(call.name);

  if (!m_symbol_table.has_function(call.name) && !is_native_function)
  {
    issue::func_not_exist(ctx.issues, call, call.name);
    return unresolved_type;
  }

  const auto& resolved_func = m_symbol_table.get_function(call.name);
  const bool is_variadic = resolved_func.param_mode == ParamMode::VariadicAny;
  const auto supplied_arg_count = call.args.size();
  const auto expected_arg_count = is_variadic ? m_symbol_table.get_native_function_min_args(call.name) : resolved_func.params.size();

  VarType return_type = resolved_func.return_type;

  // only native functions can be variadic
  if (is_variadic)
  {
    const auto& native_def = m_symbol_table.get_native_function(call.name);

    // arg count must be at least the minimum (which can be 0), and not greater than the max if defined
    if ((supplied_arg_count < expected_arg_count) || (native_def.max_args && supplied_arg_count > *native_def.max_args))
    {
      issue::func_arg_native_count(ctx.issues, call, supplied_arg_count, native_def.min_args, native_def.max_args);
      return unresolved_type;
    }
  }

  // non-variadic (fixed) functions require all parameters
  if (!is_variadic && supplied_arg_count != expected_arg_count)
  {
    issue::func_arg_count(ctx.issues, call, expected_arg_count, supplied_arg_count);
    return unresolved_type;
  }

  std::vector<VarType> arg_types;
  arg_types.reserve(call.args.size());

  for (size_t i = 0 ; i < call.args.size() ; ++i)
  {
    if (const auto arg_type = process_function_call_argument(ctx, parent, block, call, i); !arg_type) {
      return unresolved_type;
    }
    else {
      arg_types.emplace_back(arg_type);
    }
  }

  if (is_variadic)
  {
    const auto& native_def = m_symbol_table.get_native_function(call.name);
    const auto& validator = native_def.validator;
    const auto& return_type_resolver = native_def.return_resolver;

    if (validator)
    {
      if (const auto validate_error = validator(arg_types); validate_error)
      {
        const auto& [index, msg] = *validate_error;
        issue::func_arg_native_type(ctx.issues, call, index+1, msg);
        return unresolved_type;
      }
    }

    // some variadic function's cannot resolve their return type until runtime, i.e. array::intersect()
    if (return_type_resolver) {
      return_type = return_type_resolver(arg_types);
    }
  }

  return return_type;
}


VarType Semantics::process_function_call_argument(Context& ctx, const AstNode& parent, const NodeBlock& block, const FunctionCall& call, const size_t param_index)
{
  const auto& resolved_func = m_symbol_table.get_function(call.name);
  const bool is_variadic = resolved_func.param_mode == ParamMode::VariadicAny;
  const auto arg_type = is_variadic ? unresolved_type : resolved_func.params[param_index].type;
  auto param_name = std::to_string(param_index); // because some variadic functions are all unnamed params, like println() and fmt()

  if (!is_variadic && arg_type == unresolved_type) {
    return unresolved_type;
  }

  const auto arg_is_ref = call.args[param_index].is_ref;
  const auto& arg_expr = *call.args[param_index].expr;

  if (param_index < resolved_func.params.size())
  {
    param_name = resolved_func.params[param_index].name;

    if (!arg_is_ref && resolved_func.params[param_index].is_ref)
    {
      // arg is not a ref but function parameter is a ref
      issue::func_arg_ref_required(ctx.issues, call, param_name, param_index+1);
      return unresolved_type;
    }
    else if (arg_is_ref && !resolved_func.params[param_index].is_ref)
    {
      // arg is ref but function parameter is not ref
      issue::func_arg_not_ref(ctx.issues, call, param_name, param_index+1);
      return unresolved_type;
    }
    else if (arg_is_ref && !arg_expr.is_expr_type(ExpressionType::VariableUse))
    {
      // ref must a variable: `foo(ref a)` ok, but not `foo(ref 42)`
      issue::func_arg_ref_type(ctx.issues, call, param_name);
      return unresolved_type;
    }
  }

  // check the argument's type
  auto expr_type = handle_expression(ctx, parent, block, arg_expr);

  if (expr_type == NativeType::Void)
  {
    issue::func_arg_void(ctx.issues, arg_expr, param_name);
    expr_type = unresolved_type;
  }
  else if (!is_variadic && expr_type && expr_type != arg_type) {
    // arg expression is set but different from the expected type.
    // the arg is unset if the expression failed semantics, i.e.:
    //   foo(b);
    // but `b` is not declared
    issue::func_arg_type(ctx.issues, call, param_name, arg_type, expr_type);
    expr_type = unresolved_type;
  }

  return expr_type;
}


VarType Semantics::process_expression(Context& ctx, const AstNode& parent, const NodeBlock& block, const VariableUse& expr)
{
  if (!m_symbol_table.has_visible_variable(expr.name, block, expr.source.start))
  {
    issue::var_unknown(ctx.issues, parent, expr.name);
    return unresolved_type;
  }
  else {
    return m_symbol_table.get_variable(expr.name, block).type;
  }
}


/// Returns the return value type of a binary expressions.
/// Determines the return type of lhs and rhs then calls process_operator()
/// which determines if those are valid for the operator.
///
/// Nested binary expressions, example:
///   a := foo1() + foo2() + foo3()
///
///  lhs = (foo1() + foo2())
///  rhs = foo3()
///
/// - Calls `process_expression(Context&, const AstNode&, BinaryExpression)` to get the result type of `foo1()+foo2()`
/// - Calls `process_expression(Context&, const AstNode&, FunctionCall)` to get the result type of `foo3()`
/// - Calls `process_operator()` with the types
VarType Semantics::process_expression(Context& ctx, const AstNode& parent, const NodeBlock& block, const BinaryExpression& expr)
{
  const VarType lhs_type = handle_expression(ctx, parent, block, *expr.lhs);
  const VarType rhs_type = handle_expression(ctx, parent, block, *expr.rhs);

  return lhs_type && rhs_type ? process_operator(ctx, lhs_type, rhs_type, expr) : unresolved_type ;
}


VarType Semantics::process_expression(Context& ctx, const AstNode& parent, const NodeBlock& block, const UnaryExpression& expr)
{
  VarType operand_type = handle_expression(ctx, parent, block, *expr.operand);
  return process_operator(ctx, operand_type, expr);
}


VarType Semantics::process_expression(Context& ctx, const AstNode& parent, const NodeBlock& block, const Return& ret_expr)
{
  if (&parent == &ctx.ast)
  {
    issue::return_from_root(ctx.issues, ret_expr);
    return unresolved_type;
  }

  const auto& func_def = static_cast<const FunctionDef&>(parent);

  if (!m_symbol_table.has_function(func_def.name)) {
    return unresolved_type;
  }

  const auto& resolved_func = m_symbol_table.get_function(func_def.name);

  VarType ret_type = unresolved_type;

  if (ret_expr.has_expression())
  {
    const auto expr_ret_type = handle_expression(ctx, parent, block, *ret_expr.return_expr);

    if (expr_ret_type != resolved_func.return_type || expr_ret_type.is_array() != resolved_func.return_type.is_array())
    {
      issue::return_type_from_func(ctx.issues, ret_expr);
      ret_type = unresolved_type;
    }
    else {
      ret_type = expr_ret_type;
    }
  }
  else if (resolved_func.return_type != NativeType::Void)
  {
    // function return is not void, but we aren't returning a value
    issue::func_return_val_expected(ctx.issues, ret_expr);
    ret_type = unresolved_type;
  }

  if (ret_expr.has_condition())
  {
    const auto cond_result_type = handle_expression(ctx, parent, block, *ret_expr.condition_expr);

    if (cond_result_type != NativeType::Bool)
    {
      issue::condition_not_bool(ctx.issues, ret_expr);
      ret_type = unresolved_type;
    }
  }

  return ret_type;
}


VarType Semantics::process_expression(Context& ctx, const AstNode& parent, const NodeBlock& block, const ArrayLiteral& expr)
{
  if (expr.items.empty())
  {
    issue::array_items_empty(ctx.issues, expr);
    return unresolved_type;
  }
  else
  {
    auto handle_item = [&](const Expression& item_expr) -> std::pair<bool, VarType>
    {
      static const std::pair<bool, VarType> Failed = {false, unresolved_type};

      const auto item_type = handle_expression(ctx, parent, block, item_expr);

      // item expression failed: a := [foo()]; # perhaps foo() does not exist
      if (!item_type) {
        return Failed;
      }
      else if (item_type.is_array()) [[unlikely]]
      {
        // nested arrays not permitted
        issue::array_item_type(ctx.issues, item_expr);
        return Failed;
      }

      return {true, item_type};
    };

    const std::span items {expr.items};

    // an array type is determined by the type of the first element.
    //   a := ["hello", 42]; # item type mismatch

    auto [valid, array_type] = handle_item(*items.front());

    if (!valid) {
      return unresolved_type;
    }

    for (const auto& item : items.subspan(1))
    {
      const auto [valid, item_type] = handle_item(*item);

      if (!valid) {
        return unresolved_type;
      }

      if (array_type != item_type)
      {
        issue::array_item_mismatch(ctx.issues, expr);
        return unresolved_type;
      }
    }

    array_type.is_array(true);
    return array_type;
  }
}


VarType Semantics::process_expression(Context& ctx, const AstNode& parent, const NodeBlock& block, const IndexedVariable& expr)
{
  if (!m_symbol_table.has_visible_variable(expr.name, block, expr.source.start))
  {
    issue::var_unknown(ctx.issues, parent, expr.name);
    return unresolved_type;
  }

  const auto& variable = m_symbol_table.get_variable(expr.name, block);

  if (!variable.type.is_array())
  {
    issue::var_unexpected_type(ctx.issues, expr, expr.name, to_string(variable.type), "array");
    return unresolved_type;
  }

  const auto index_type = handle_expression(ctx, parent, block, *expr.index_expr);
  if (index_type == NativeType::Int && !index_type.is_array()){
    return variable.type.element_type();
  }
  else {
    issue::array_index_type(ctx.issues, expr);
    return unresolved_type;
  }
}


VarType Semantics::process_expression(Context& ctx, const AstNode& parent, const NodeBlock& block, const Ternary& expr)
{
  const auto cond_type = handle_expression(ctx, parent, block, *expr.condition);
  const auto true_type = handle_expression(ctx, parent, block, *expr.true_expr);
  const auto false_type = handle_expression(ctx, parent, block, *expr.false_expr);

  VarType type{unresolved_type};

  if (cond_type != NativeType::Bool) {
    issue::condition_not_bool(ctx.issues, expr);
  }
  else if (true_type != false_type) {
    issue::ternary_exprs_differ(ctx.issues, expr, to_string(true_type), to_string(false_type));
  }
  else {
    type = true_type;
  }

  return type;
}


VarType Semantics::process_operator(Context& ctx, const VarType& operand_type, const UnaryExpression& expr)
{
  using enum NativeType;

  bool valid{};

  if (operand_type == Void) {
    issue::unary_operand_void(ctx.issues, expr);
  }
  else if (operand_type.is_array()) {
    issue::unary_operand_invalid(ctx.issues, expr);
  }
  else
  {
    switch (expr.op)
    {
      using enum UnaryOperator;

      case Negate:
        valid = operand_type == Int || operand_type == Decimal;
        break;
      case Not:
        valid = operand_type == Bool;
        break;
      case BitwiseNot:
        valid = operand_type == Int;
        break;
      case PreIncrement:
      case PreDecrement:
        valid = expr.operand->is_expr_type(ExpressionType::VariableUse) &&
                (operand_type == Int || operand_type == Decimal);
        break;
    }

    if (!valid) {
      issue::unary_operand_invalid(ctx.issues, expr);
    }
  }

  return valid ? operand_type : unresolved_type;
}


/// Determines the validity of the BinaryExpression::op on the operands, and returns
/// the return type (or unresolved_type if invalid).
VarType Semantics::process_operator(Context& ctx, const VarType& left_type, const VarType& right_type, const BinaryExpression& expr)
{
  if (left_type == unresolved_type || right_type == unresolved_type) {
    throw std::runtime_error{"process_operator() encountered unresolved VarType"};
  }

  using enum BinaryOperator;
  using enum NativeType;

  VarType result_type{};
  bool valid{};

  if (left_type == Void || right_type == Void) {
    issue::binary_operands_void(ctx.issues, expr);
  }
  else if (expr.op != Pipe && left_type != right_type) {
    // pipe is the only operator that allows different types, allowing for:
    // pipeline := proc("ls") | other_pipeline;
    issue::binary_operands_invalid(ctx.issues, expr);
  }
  else if (left_type.is_array() && !(expr.op == BinaryOperator::Equal || expr.op == BinaryOperator::NotEqual)) {
    issue::binary_operands_invalid(ctx.issues, expr);
  }
  else
  {
    switch (expr.op)
    {
      case Add:
      case Subtract:
      case Multiply:
      case Divide:
        valid = left_type == Int || left_type == Decimal || left_type == String;
        result_type = left_type;
        break;

      case Remainder:
        valid = left_type == Int;
        result_type = Int;
        break;

      case Equal:
      case NotEqual:
        valid = true;
        result_type = Bool;
        break;

      case RegSearch:
        valid = left_type == String;
        result_type = Bool;
        break;

      case Less:
      case Greater:
      case LessEqual:
      case GreaterEqual:
        valid = !(left_type == Bool || left_type == String);
        result_type = Bool;
        break;

      case LogicalAnd:
      case LogicalOr:
        valid = left_type == Bool;
        result_type = Bool;
        break;

      case Pipe:
        valid = (left_type == Process || left_type == Pipeline) &&
                (right_type == Process || right_type == Pipeline);
        result_type = Pipeline;
        break;
    }

    if (!valid) {
      issue::binary_operands_invalid(ctx.issues, expr);
    }
  }

  if (valid && expr.op == BinaryOperator::Divide && is_numeric_literal_expression(*expr.rhs))
  {
    bool div_by_zero{};

    // TODO 'v', really?
    if (expr.rhs->is_expr_type(ExpressionType::Int)) {
      div_by_zero = static_cast<const IntegerLiteral&>(*expr.rhs).v == 0;
    }
    else {
      div_by_zero = static_cast<const DecimalLiteral&>(*expr.rhs).v == 0.0;
    }

    if (div_by_zero)
    {
      issue::expr_divide_by_zero(ctx.issues, expr);
      valid = false;
    }
  }

  return valid ? result_type : unresolved_type;
}


// Conditions //

void Semantics::process_condition(Context& ctx, const AstNode& parent, const NodeBlock& block, const ConditionIf& cond)
{
  auto handle_condition_body = [&](const ConditionIf::Condition& cb)
  {
    const auto cond_if_result = handle_expression(ctx, parent, block, static_cast<const Expression&>(*cb.condition));

    // if the handle_expression() fails (i.e. the condition contains an undeclared variable),
    // we bail to suppress further errors
    if (!cond_if_result) {
      return false;
    }
    else if (cond_if_result != NativeType::Bool)
    {
      issue::condition_not_bool(ctx.issues, *cb.condition);
      return false;
    }
    else {
      process_block(ctx, parent, cb.body);
    }
    return true;
  };

  // if (condition) { block }
  if (handle_condition_body(cond.if_))
  {
    // each: else if (condition) { block }
    for (const auto& else_if : cond.else_if) {
      handle_condition_body(else_if);
    }

    // else { block }
    if (cond.else_body) {
      process_block(ctx, parent, *cond.else_body);
    }
  }
}


// Loops //
void Semantics::process_while(Context& ctx, const AstNode& parent, const NodeBlock& block, const LoopWhile& loop)
{
  const auto condition_expr_type = handle_expression(ctx, parent, block, *loop.expr);

  if (condition_expr_type != NativeType::Bool) {
    issue::condition_not_bool(ctx.issues, *loop.expr);
  }
  else {
    process_loop_block(ctx, parent, loop);
  }
}

void Semantics::process_for_each(Context& ctx, const AstNode& parent, const NodeBlock& block, const LoopForEach& loop)
{
  const auto iterable_type = handle_expression(ctx, parent, block, *loop.iterable);

  if (!iterable_type) {
    return;
  }

  if (!iterable_type.is_array())
  {
    issue::foreach_iterable_type(ctx.issues, *loop.iterable);
    return;
  }

  process_loop_block(ctx, parent, loop, iterable_type.element_type());
}
