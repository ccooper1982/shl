#pragma once

#include "shl/functional.hpp"
#include <shl/ast/ast_node.hpp>
#include <shl/ast/expressions.hpp>
#include <concepts>
#include <functional>
#include <ranges>

#include <shl/ast/ast.hpp>
#include <shl/common.hpp>
#include <shl/issues.hpp>
#include <shl/symbol_table.hpp>



bool valid_string_escapes(const std::string_view str);


///
/// 1. Function definitions
///   - function name does not exist
///   - parameters are valid types
///   - return type is valid
/// 2. Root block:
///   - Function calls: function exists, parameters correct
///   - Var declaration: don't already exist, type and initialiser valid
///   - Conditions: condition is returns boolean, validate body block
/// 3. Function bodies:
///   - Enter each defined function, validating body
class Semantics
{
  struct Context
  {
    Context(SourceFile& src, Issues& issues) : ast(src), issues(issues)
    {}

    SourceFile& ast;
    Issues& issues;
  };

public:
  void process(Script& script);
  const SymbolTable& symbol_table() const { return m_symbol_table; }

private:
  template<typename NodeT>
  using NodeHandler = std::function<void(const NodeT&)>;

  // blocks
  void process_block(Context& ctx, const AstNode& parent, const NodeBlock& block, const bool add_scope = true);
  void process_function_block(Context& ctx, const FunctionDef& def);
  void process_loop_block(Context& ctx, const AstNode& parent, const LoopWhile& loop);
  void process_loop_block(Context& ctx, const AstNode& parent, const LoopForEach& loop, const VarType element_type);

  // functions
  void process_function_signatures(Context& ctx);
  void process_function_bodies(Context& ctx, const NodeBlock& block);
  VarType process_function_call_argument(Context& ctx, const AstNode& parent, const NodeBlock& block, const FunctionCall& call, const size_t param_index);
  void process_function_return_paths(Context& ctx);
  bool has_return();

  // variables
  void process_variable_declaration(Context& ctx, const NodeBlock& block, const VariableDecl& decl);
  void process_variable_assign(Context& ctx, const NodeBlock& block, const VariableAssign& assign);

  // expressions
  VarType process_expression(Context& ctx, const AstNode& parent, const NodeBlock& block, const FunctionCall& expr);
  VarType process_expression(Context& ctx, const AstNode& parent, const NodeBlock& block, const VariableUse& expr);
  VarType process_expression(Context& ctx, const AstNode& parent, const NodeBlock& block, const UnaryExpression& expr);
  VarType process_expression(Context& ctx, const AstNode& parent, const NodeBlock& block, const BinaryExpression& expr);
  VarType process_expression(Context& ctx, const AstNode& parent, const NodeBlock& block, const Return& expr);
  VarType process_expression(Context& ctx, const AstNode& parent, const NodeBlock& block, const ArrayLiteral& expr);
  VarType process_expression(Context& ctx, const AstNode& parent, const NodeBlock& block, const IndexedVariable& expr);
  VarType process_expression(Context& ctx, const AstNode& parent, const NodeBlock& block, const Ternary& expr);

  // operators
  VarType process_operator(Context& ctx, const VarType& operand_type, const UnaryExpression& expr);
  VarType process_operator(Context& ctx, const VarType& a, const VarType& b, const BinaryExpression& expr);

  // conditions
  void process_condition(Context& ctx, const AstNode& parent, const NodeBlock& block, const ConditionIf& cond);

  // loops
  void process_while(Context& ctx, const AstNode& parent, const NodeBlock& block, const LoopWhile& loop);
  void process_for_each(Context& ctx, const AstNode& parent, const NodeBlock& block, const LoopForEach& loop);

  // utils
  template<typename NodeT, typename Handler>
    requires std::derived_from<NodeT, AstNode> &&
             std::convertible_to<decltype(NodeT::Type), NodeType>
  void walk_nodes(const std::vector<std::unique_ptr<AstNode>>& nodes, Handler&& handler)
  {
    const constexpr NodeType nt = NodeT::Type;

    auto by_node_type = [](const std::unique_ptr<AstNode>& n) {
      return n->is_node_type(nt);
    };

    for (const auto& node : nodes | vw::filter(by_node_type)) {
      handler(static_cast<const NodeT&>(*node));
    }
  }

  template<typename ExprT, typename Handler>
    requires std::derived_from<ExprT, Expression> &&
             std::convertible_to<decltype(ExprT::ExprType), ExpressionType>
  void walk_expressions(const NodeBlock& block, Handler&& handler)
  {
    const constexpr ExpressionType et = ExprT::ExprType;

    walk_nodes<Expression>(block.nodes(), [&](const Expression& expr_node)
    {
      if (expr_node.is_expr_type(et)) {
        handler(static_cast<const ExprT&>(expr_node));
      }
    });
  }

  template<typename ExprT>
    requires std::derived_from<ExprT, Expression> &&
             std::convertible_to<decltype(ExprT::ExprType), ExpressionType>
  size_t expression_count (const NodeBlock& block, const bool recurse = true)
  {
    size_t count{};
    walk_expressions<ExprT>(block, [&]([[maybe_unused]] const ExprT& expr){ ++count; });

    if (!recurse){
       return count;
    }

    // TODO walk_nodes() does not accept multiple node types
    for (const auto& node : block.nodes())
    {
      if (node->is_node_type(NodeType::NodeBlock)){
        count += expression_count<ExprT>(static_cast<const NodeBlock&> (*node));
      }
      else if (node->is_node_type(NodeType::ConditionIf))
      {
        const auto& cond = static_cast<const ConditionIf&> (*node);

        count += expression_count<ExprT>(cond.if_body());

        for (const auto& elif : cond.else_if) {
          count += expression_count<ExprT>(elif.body);
        }

        if (cond.have_else()) {
          count += expression_count<ExprT>(*cond.else_body);
        }
      }
      else if (node->is_node_type(NodeType::LoopWhile))
      {
        const auto& loop = static_cast<const LoopWhile&> (*node);
        count += expression_count<ExprT>(loop.body);
      }
      else if (node->is_node_type(NodeType::LoopForEach))
      {
        const auto& loop = static_cast<const LoopForEach&> (*node);
        count += expression_count<ExprT>(loop.body);
      }
    }

    return count;
  }

  inline VarType handle_expression (Context& ctx, const AstNode& parent, const NodeBlock& block, const Expression& expr)
  {
    switch (expr.expr_type())
    {
      case ExpressionType::FuncCall:
        return process_expression(ctx, parent, block, static_cast<const FunctionCall&>(expr));
      case ExpressionType::VariableUse:
        return process_expression(ctx, parent, block, static_cast<const VariableUse&>(expr));
      case ExpressionType::Return:
        return process_expression(ctx, parent, block, static_cast<const Return&>(expr));
      case ExpressionType::Unary:
        return process_expression(ctx, parent, block, static_cast<const UnaryExpression&>(expr));
      case ExpressionType::Binary:
        return process_expression(ctx, parent, block, static_cast<const BinaryExpression&>(expr));
      case ExpressionType::Array:
        return process_expression(ctx, parent, block, static_cast<const ArrayLiteral&>(expr));
      case ExpressionType::IndexedVariable:
        return process_expression(ctx, parent, block, static_cast<const IndexedVariable&>(expr));
      case ExpressionType::Ternary:
        return process_expression(ctx, parent, block, static_cast<const Ternary&>(expr));
      default:
      {
        // literal expression. Validate escape sequences in strings
        if (expr.is_expr_type(ExpressionType::String))
        {
          const auto str = static_cast<const StringLiteral&>(expr);
          if (!valid_string_escapes(str.v))
          {
            issue::str_literal_escapes(ctx.issues, expr);
            return unresolved_type;
          }
        }
        return expr.get_var_type();
      }
    }
  }

private:
  SymbolTable m_symbol_table;
  size_t m_loop_depth{};
};


inline bool valid_string_escapes(const std::string_view str)
{
  for (std::size_t i = 0; i < str.size(); ++i)
  {
    if (str[i] != '\\') {
      continue;
    }
    // trailing backslash
    if (++i == str.size()) {
      return false;
    }

    switch (str[i])
    {
      case 'n':
      case 't':
      case 'r':
      case '\\':
      case '"':
        break;
      default:
        return false;
    }
  }

  return true;
}
