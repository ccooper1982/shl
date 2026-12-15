#pragma once

#include <shl/functional.hpp>


inline ResolvedSymbol make_variadic_param (const std::string_view name, const bool is_ref = false)
{
  // the type is not set because it's not generally known until runtime, but we may want a reference.
  // there are functions, such as array::remove_at() where all three param types are known but the validator
  // checks that
  ResolvedSymbol sym{.name = name, .type = NativeType::Unset};
  sym.is_ref = is_ref;
  return sym;
}


template<auto F>
struct DefineNative
{
  using FunctionEntry = std::pair<std::string_view, NativeFunctionDef>;

protected:
  DefineNative(const ParamMode mode, std::string_view name, const VarType ret_type)
  {
    entry.first = name;
    entry.second.implementation = F;
    entry.second.signature.return_type = ret_type;
    entry.second.signature.param_mode = mode;
  }

public:
  DefineNative(std::string_view name, const VarType ret_type = NativeType::Void)
   : DefineNative(ParamMode::Fixed, name, ret_type)
  {
  }

  DefineNative& params(std::initializer_list<ResolvedSymbol> params)
  {
    entry.second.signature.params = params;
    return *this;
  }

  FunctionEntry operator()() const { return entry; }

protected:
  FunctionEntry entry;
};


template<auto F>
struct DefineVariadic : public DefineNative<F>
{
protected:
  using DefineNative<F>::entry;

public:
  DefineVariadic(std::string_view name, const VarType ret_type = NativeType::Void)
    : DefineNative<F>(ParamMode::VariadicAny, name, ret_type)
  {
  }

  DefineVariadic& params(std::initializer_list<ResolvedSymbol> params, const size_t min = 0, const std::optional<size_t> max = {})
  {
    entry.second.signature.params = params;
    entry.second.min_args = min;
    entry.second.max_args = max;
    return *this;
  }

  DefineVariadic& unnamed_params(const size_t min, const std::optional<size_t> max = {})
  {
    return params({}, min, max);
  }

  DefineVariadic& validator(NativeArgValidator&& v)
  {
    entry.second.validator = std::move(v);
    return *this;
  }

  DefineVariadic& return_resolver(NativeReturnResolver&& v)
  {
    // the return type is resolved by the resolver during semantic
    // checks (if the validator returns true)
    entry.second.signature.return_type = unresolved_type;
    entry.second.return_resolver = std::move(v);
    return *this;
  }
};
