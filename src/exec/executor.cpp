#include "shl/ast/ast_node.hpp"
#include "shl/exceptions.hpp"
#include "shl/functional.hpp"
#include <algorithm>
#include <ranges>
#include <stdexcept>
#include <utility>
#include <variant>
#include <vector>

#include <shl/ast/ast.hpp>
#include <shl/exec/executor.hpp>
#include <shl/ast/expressions.hpp>
#include <shl/exec/operators.hpp>


static VarValue value_from_literal_expr(const Expression& expr)
{
  switch (expr.expr_type())
  {
    using enum ExpressionType;

    case Int:
      return static_cast<const IntegerLiteral&>(expr).value();
    case Bool:
      return static_cast<const BooleanLiteral&>(expr).value();
    case Dec:
      return static_cast<const DecimalLiteral&>(expr).value();
    case String:
      return static_cast<const StringLiteral&>(expr).value();
    default:
      throw std::runtime_error{"Expression type is not literal"};
  }
}


[[nodiscard]] static bool is_true(const VarValue& value)
{
    const auto * b = std::get_if<ShlBool>(&value);
    return b != nullptr && *b;
}

[[nodiscard]] static bool is_true(const ExecutionResult& result)
{
  return is_true(result.value);
}

static VarValue& get_array_item(const ShlArrayPtr& array, const ShlInt index, const std::string_view array_name)
{
  const auto array_size = std::ssize(array->items);

  if (index < -array_size || index >= array_size) {
    throw RuntimeError{std::format("Array access out of range: {} index {} size {}", array_name, index, array->items.size())};
  }

  const auto actual_index = static_cast<std::size_t>(index < 0 ? array_size + index : index);
  return array->items[actual_index];
}


Executor::Executor(const SymbolTable& sym_table, RuntimeContext& rt_context)
  : m_sym_table(sym_table)
  , m_rt_context(rt_context)
{
}


ExecutionResult Executor::execute(const NodeBlock& block, std::map<VarName, Variable>&& func_args)
{
  ExecutionResult result;

  push_stack(block, std::move(func_args));

  for(const auto& node : block.nodes() | vw::filter(is_node_executable))
  {
    switch (node->node_type())
    {
      case NodeType::Expression:
        result = execute(block, static_cast<const Expression&>(*node));
        break;
      case NodeType::ConditionIf:
        result = execute(block, static_cast<const ConditionIf&>(*node));
        break;
      case NodeType::LoopWhile:
        result = execute(block, static_cast<const LoopWhile&>(*node));
        break;
      case NodeType::LoopForEach:
        result = execute(block, static_cast<const LoopForEach&>(*node));
        break;
      case NodeType::VariableDecl:
        execute(block, static_cast<const VariableDecl&>(*node));
        break;
      case NodeType::VariableAssign:
        execute(block, static_cast<const VariableAssign&>(*node));
        break;
      case NodeType::Continue:
        result.continued = true;
        break;
      case NodeType::Break:
        result.broken = true;
        break;
      default:
        throw std::runtime_error{"Unexpected node type in block"};
    }

    if (result.returned || result.continued || result.broken) {
      break;
    }
  }

  pop_stack();

  return result;
}


ExecutionResult Executor::execute (const NodeBlock& block, const LoopWhile& loop)
{
  ExecutionResult result;

  while (is_true(execute(block, *loop.expr)))
  {
    if (result = execute(loop.body); result.returned || result.broken) {
      break;
    }
  }

  result.continued = false;
  result.broken = false;

  return result;
}


ExecutionResult Executor::execute (const NodeBlock& block, const LoopForEach& loop)
{
  ExecutionResult result;

  auto iterable_result = execute(block, *loop.iterable) ;

  const auto array = std::get<std::shared_ptr<ShlArray>> (iterable_result.value);

  for (const auto& item : array->items)
  {
    if (result = execute(loop.body, {{loop.var_name, item}}); result.returned || result.broken) {
      break;
    }
  }

  result.continued = false;
  result.broken = false;

  return result;
}


ExecutionResult Executor::execute (const NodeBlock& block, const ConditionIf& cond)
{
  ExecutionResult result;

  auto if_result = execute(block, *cond.if_.condition);

  if (is_true(if_result)) {
    result = execute(cond.if_body());
  }
  else
  {
    auto condition_true = [this, &block](const ConditionIf::Condition& cb)
    {
      return is_true(execute(block, *cb.condition));
    };

    const auto it = rg::find_if(cond.else_if, condition_true);

    if (it != rg::end(cond.else_if)) {
      result = execute(it->body);
    }
    else if (cond.have_else()) {
      result = execute(*cond.else_body);
    }
  }

  return result;
}


void Executor::execute (const NodeBlock& block, const VariableDecl& decl)
{
  auto& var = get_variable(decl.var_name);

  if (decl.is_literal_initialised()) {
    var.value() = value_from_literal_expr(*decl.initialiser);
  }
  else if (decl.has_initialiser())
  {
    auto value = execute(block, *decl.initialiser).value;

    // if var initialised from an array var:
    //   a := ["1", "2", "3"];
    //   b := a;
    // we create a new array for `b` and copy items, otherwise `b` refers to `a`
    if (decl.initialiser->is_expr_type(ExpressionType::VariableUse) && std::holds_alternative<ShlArrayPtr>(value)) {
      var.value() = copy_array(value);
    }
    else {
      var.value() = std::move(value) ;
    }
  }
  else if (decl.is_array())
  {
    // an array without an initialiser, must intiialise the array manually
    var.value() = std::make_shared<ShlArray>();
  }
}


void Executor::execute (const NodeBlock& block, const VariableAssign& assign)
{
  auto get_current_value = [this, &block, &assign]() -> VarValue&
  {
    auto& var = get_variable(assign.name);

    if (assign.is_subscript())
    {
      auto index = std::get<ShlInt>(execute(block, *assign.index).value);
      auto& array  = std::get<ShlArrayPtr>(var.value());
      return get_array_item(array, index, assign.name);
    }
    else {
      return var.value();
    }
  };

  auto& curr_val = get_current_value();
  const auto& new_value = execute(block, *assign.value).value;

  // assigning from an array: copy the source array otherwise we're just assigning the shared_ptr
  if (assign.value->is_expr_type(ExpressionType::VariableUse) && std::holds_alternative<ShlArrayPtr>(new_value)) {
    curr_val = copy_array(new_value);
  }
  else
  {
    if (assign.op == AssignOperator::Assign) {
      curr_val = std::move(new_value) ;
    }
    else if (assign.op == AssignOperator::Add) {
      curr_val += new_value;
    }
    else if (assign.op == AssignOperator::Sub) {
      curr_val -= new_value;
    }
  }
}


ExecutionResult Executor::execute (const NodeBlock& block, const Expression& expr)
{
  ExecutionResult result;

  if (expr.is_literal()) {
    result = value_from_literal_expr(expr);
  }
  else if (expr.is_expr_type(ExpressionType::FuncCall)) {
    result = execute(block, static_cast<const FunctionCall&>(expr));
  }
  else if (expr.is_expr_type(ExpressionType::Unary))
  {
    const auto& unary_expr = static_cast<const UnaryExpression&>(expr);
    result = apply_operator(block, *unary_expr.operand, unary_expr.op);

    if (unary_expr.op == UnaryOperator::PreDecrement || unary_expr.op == UnaryOperator::PreIncrement)
    {
      // semantic checker should only allow `++a`, but for sanity we confirm
      if (unary_expr.operand->expr_type() == ExpressionType::VariableUse)
      {
        const auto& var_name = static_cast<const VariableUse&>(*unary_expr.operand).name;
        auto& var = get_variable(var_name);
        var = result.value;
      }
    }
  }
  else if (expr.is_expr_type(ExpressionType::Binary))
  {
    const auto& bin_expr = static_cast<const BinaryExpression&>(expr);
    result = apply_operator(block, *bin_expr.lhs, *bin_expr.rhs, bin_expr.op);
  }
  else if (expr.is_expr_type(ExpressionType::Return))
  {
    const auto& ret = static_cast<const Return&>(expr);

    // found: `return;`
    if (!ret.has_condition() && !ret.has_expression()) {
      result.returned = true;
    }
    else
    {
      const bool can_return = !ret.has_condition() || (ret.has_condition() && is_true(execute(block, *ret.condition_expr)));

      if (can_return && ret.has_expression())
      {
        if (ret.return_expr->is_literal()) {
          result = value_from_literal_expr(*ret.return_expr);
        }
        else {
          result = execute(block, *ret.return_expr);
        }
      }

      result.returned = can_return;
    }
  }
  else if (expr.is_expr_type(ExpressionType::VariableUse))
  {
    const auto& ref = static_cast<const VariableUse&>(expr);
    const auto& variable = get_variable(ref.name);
    result = variable.value();
  }
  else if (expr.is_expr_type(ExpressionType::Array))
  {
    const auto& array = static_cast<const ArrayLiteral&>(expr);

    auto shl_array = std::make_shared<ShlArray>();
    shl_array->items.reserve(array.items.size());

    for (const auto& item : array.items) {
      shl_array->items.emplace_back(execute(block, *item).value);
    }

    result.value = shl_array;
  }
  else if (expr.is_expr_type(ExpressionType::IndexedVariable))
  {
    const auto& index_var = static_cast<const IndexedVariable&>(expr);
    const auto& variable = get_variable(index_var.name);

    const auto index_result = execute(block, *index_var.index_expr);
    const auto index = std::get<ShlInt>(index_result.value);
    const auto& array = std::get<ShlArrayPtr>(variable.value());

    result.value = get_array_item(array, index, index_var.name);
  }
  else if (expr.is_expr_type(ExpressionType::Ternary))
  {
    const auto& ternary = static_cast<const Ternary&>(expr);

    if (is_true(execute(block, *ternary.condition))) {
      result = execute(block, *ternary.true_expr);
    }
    else {
      result = execute(block, *ternary.false_expr);
    }
  }

  return result;
}


ExecutionResult Executor::execute (const NodeBlock& block, const FunctionCall& call)
{
  const auto& def = m_sym_table.get_function(call.name);

  if (m_sym_table.has_native_function(call.name))
  {
    std::vector<VarValue> values;

    for (size_t i = 0 ; i < call.args.size() ; ++i)
    {
      auto arg_result = execute(block, *call.args[i].expr);
      values.push_back(std::move(arg_result.value));
    }

    m_rt_context.call_node = &call;
    return m_sym_table.get_native_function(call.name).implementation(m_rt_context, values);
  }
  else
  {
    std::map<VarName, Variable> args;

    for (size_t i = 0 ; i < call.args.size() ; ++i)
    {
      Variable variable;

      if (def.params[i].is_ref)
      {
        // param is passed by reference

        //  a: int;
        //  foo (ref x);
        // we need to find `a` so `x` acts on `a`
        const auto& var_ref = static_cast<const VariableUse&>(*call.args[i].expr);
        variable.set_ref_target(&get_variable(var_ref.name));
      }
      else
      {
        // param is passed by value
        auto result = execute(block, *call.args[i].expr);

        // must copy arrays otherwise we're passing the same shared_ptr
        if (std::holds_alternative<ShlArrayPtr>(result.value)) {
          variable.value() = copy_array(result.value);
        }
        else {
          variable.value() = std::move(result.value);
        }
      }

      args.emplace(def.params[i].name, std::move(variable));
    }

    m_rt_context.call_node = &call;

    auto result = execute(def.ast->body, std::move(args));
    result.returned = false;
    return result;
  }
}

void Executor::push_stack (const NodeBlock& block, std::map<VarName, Variable> func_args)
{
  const auto parent = m_stack.empty() ? nullptr : m_stack.top().get();

  if (const auto block_vars = m_sym_table.get_variables(block); block_vars) {
    m_stack.emplace(std::make_unique<StackEntry>(*block_vars, parent));
  }

  for (auto& [name, var] : func_args)
  {
    if (var.is_ref()) {
      m_stack.top()->get_var(name).set_ref_target(var.get_ref());
    }
    else {
      m_stack.top()->get_var(name).value() = std::move(var.value());
    }
  }
}


void Executor::pop_stack ()
{
  if (!m_stack.empty()) {
    m_stack.pop();
  }
  else {
    // not managing the stack correctly
    throw std::logic_error{"Executor:;pop_stack() called on empty stack"};
  }
}


Variable& Executor::get_variable (const VarName name)
{
  StackEntry * entry = m_stack.empty() ? nullptr : m_stack.top().get();

  while (entry && !entry->have_var(name)) {
    entry = entry->get_parent();
  }

  if (!entry) {
    throw std::runtime_error{std::format("get_variable(): failed to find resolved variable: {}", name)};
  }

  auto& var = entry->get_var(name);
  return var.is_ref() ? var.get_ref_target() : var;
}


VarValue Executor::apply_operator(const NodeBlock& block, const Expression& operand, const UnaryOperator op)
{
  ExecutionResult result = execute(block, operand);

  switch (op)
  {
    using enum UnaryOperator;

    case Not:
      return !result.value;
    case Negate:
      return -result.value;
    case BitwiseNot:
      return ~result.value;
    case PreDecrement:
      return result.value - 1;
    case PreIncrement:
      return result.value + 1;
  }

  throw std::logic_error{"Invalid UnaryOperator"};
}


VarValue Executor::apply_operator(const NodeBlock& block, const Expression& lhs, const Expression& rhs, const BinaryOperator op)
{
  using enum BinaryOperator;

  const auto& lhs_val = execute(block, lhs).value;

  // Short-circuit logical operators before evaluating the RHS.
  if (op == LogicalAnd && !std::get<ShlBool>(lhs_val))
    return ShlBool{false};

  if (op == LogicalOr && std::get<ShlBool>(lhs_val))
    return ShlBool{true};

  const auto& rhs_val = execute(block, rhs).value;

  switch (op)
  {
    case Add:
      return lhs_val + rhs_val;
    case Subtract:
      return lhs_val - rhs_val;
    case Divide:
      return lhs_val / rhs_val;
    case Remainder:
      return lhs_val % rhs_val;
    case Multiply:
      return lhs_val * rhs_val;
    case Less:
      return lhs_val < rhs_val;
    case LessEqual:
      return lhs_val <= rhs_val;
    case Greater:
      return lhs_val > rhs_val;
    case GreaterEqual:
      return lhs_val >= rhs_val;
    case Equal:
      return lhs_val == rhs_val;
    case NotEqual:
      return lhs_val != rhs_val;
    case RegSearch:
      return regex_search(lhs_val, rhs_val);
    case LogicalAnd:
      return lhs_val && rhs_val;
    case LogicalOr:
      return lhs_val || rhs_val;
    case Pipe:
      return lhs_val | rhs_val;
  }

  throw std::logic_error{"Invalid BinaryOperator"};
}
