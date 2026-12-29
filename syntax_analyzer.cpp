/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file syntax_analyzer.cpp
 * Implementation of the syntax_analyzer class.
 */
#include "calclang.hpp"

using namespace std;
using namespace calc;

void syntax_analyzer::visit_or(or_expression& expr)
{
    visit_logical_operator(expr);
}

void syntax_analyzer::visit_and(and_expression& expr)
{
    visit_logical_operator(expr);
}

void syntax_analyzer::visit_logical_operator(binary_expression& expr)
{
    auto& left = *expr.left();
    auto& right = *expr.right();
    visit(left);
    visit(right);
    if (_has_errors)
    {
        return;
    }

    if (left.result_type() != value_type_primitive::VALUE_TYPE_BOOL &&
        right.result_type() != value_type_primitive::VALUE_TYPE_BOOL &&
        left.result_type() != value_type_primitive::VALUE_TYPE_SCALAR &&
        right.result_type() != value_type_primitive::VALUE_TYPE_SCALAR)
    {
        _log(expr.start().location(), "error: operands for logical operators must be scalar or boolean values.");
        _has_errors = true;        
    }

    expr.result_type(value_type_primitive::VALUE_TYPE_BOOL);
    expr.can_fail(left.can_fail() || right.can_fail());
}

void syntax_analyzer::visit_cmp(cmp_expression& expr)
{
    auto& left = *expr.left();
    auto& right = *expr.right();
    visit(left);
    visit(right);
    if (_has_errors)
    {
        return;
    }

    if (left.result_type() != value_type_primitive::VALUE_TYPE_SCALAR &&
        right.result_type() != value_type_primitive::VALUE_TYPE_SCALAR)
    {
        _log(expr.start().location(), "Comparisons are only supported for scalar values.");
        _has_errors = true;
    }

    expr.result_type(value_type_primitive::VALUE_TYPE_BOOL);
    expr.can_fail(left.can_fail() || right.can_fail());
}

void syntax_analyzer::visit_add(add_expression& expr)
{
    visit(*expr.left());
    visit(*expr.right());
    if (_has_errors)
    {
        return;
    }

    bool can_fail = false;
    if (expr.left()->result_type() == value_type_primitive::VALUE_TYPE_MATRIX ||
        expr.right()->result_type() == value_type_primitive::VALUE_TYPE_MATRIX)
    {
        expr.result_type(value_type_primitive::VALUE_TYPE_MATRIX);
        can_fail = true; // operands with different dimensions.
    }
    else
    {
        expr.result_type(value_type_primitive::VALUE_TYPE_SCALAR);
    }

    expr.can_fail(can_fail || expr.left()->can_fail() || expr.right()->can_fail());
}

void syntax_analyzer::visit_mul(mul_expression& expr)
{
    visit(*expr.left());
    visit(*expr.right());
    if (_has_errors)
    {
        return;
    }

    auto left_type = expr.left()->result_type();
    auto right_type = expr.right()->result_type();
    switch (expr.op())
    {
        case mul_operator::MUL_OPERATOR_DIV:
        case mul_operator::MUL_OPERATOR_MOD:
            {
                if (left_type == value_type_primitive::VALUE_TYPE_MATRIX &&
                    right_type != value_type_primitive::VALUE_TYPE_SCALAR)
                {
                    _log(expr.right()->start().location(), "error: cannot divide by matrix.");
                    _has_errors = true;
                }
                else
                {
                    expr.result_type(left_type);
                }

                expr.can_fail(true); // div by zero.
            } break;
        case mul_operator::MUL_OPERATOR_MUL:
            {
                if (left_type == value_type_primitive::VALUE_TYPE_SCALAR &&
                    right_type == value_type_primitive::VALUE_TYPE_SCALAR)
                {
                    expr.result_type(value_type_primitive::VALUE_TYPE_SCALAR);
                }
                else
                {
                    expr.result_type(value_type_primitive::VALUE_TYPE_MATRIX);
                    if (left_type == value_type_primitive::VALUE_TYPE_MATRIX && right_type == value_type_primitive::VALUE_TYPE_MATRIX)
                    {
                        expr.can_fail(true);
                        return;
                    }
                }

                expr.can_fail(expr.left()->can_fail() || expr.right()->can_fail());

            } break;
    }
}

void syntax_analyzer::visit_unary(unary_expression& expr)
{
    visit(*expr.operand());
    auto operand_result_type = expr.operand()->result_type(); 
    expr.result_type(operand_result_type);
    if (expr.op() == unary_operator::UNARY_OPERATOR_NOT)
    {
        expr.result_type(value_type_primitive::VALUE_TYPE_BOOL);
        
        if (operand_result_type != value_type_primitive::VALUE_TYPE_BOOL &&
            operand_result_type != value_type_primitive::VALUE_TYPE_SCALAR)
        {
            _log(expr.start().location(), "error: logical not is only supported for boolean and scalar values.");
            _has_errors = true;
        }
    }

    expr.can_fail(expr.operand()->can_fail());
}

void syntax_analyzer::visit_call(call_expression& expr)
{
    const scope* owning_scope = nullptr;
    auto sym = _scope.find(expr.function_name(), owning_scope);
    if (!sym)
    {
        _log(expr.start().location(), "error: function '" + expr.function_name() + "' not found.");
        _has_errors = true;
        return;
    }

    if (sym->data_type().primitive() != VALUE_TYPE_DELEGATE && sym->data_type().primitive() != VALUE_TYPE_PURE_FUNCTION)
    {
        _log(expr.start().location(), "error: '" + expr.function_name() + "' is not a function.");
        _has_errors = true;
        return;
    }

    auto resolved_sym = sym;
    if (&_scope != owning_scope &&
        sym->type() != SYMBOL_TYPE_EXTERN &&
        sym->type() != SYMBOL_TYPE_GLOBAL)
    {
        auto s = &_scope;
        while (s != owning_scope && s)
        {
            auto fnb = s->function();
            symbol_info capture_sym(
                sym->name(),
                SYMBOL_TYPE_CAPTURE_MEMBER,
                sym->data_type(), 
                fnb->captures().size());
            if (!s->define(sym->name(), capture_sym))
            {
                _log(expr.start().location(), "internal error: defining capture member " + sym->name());
                _has_errors = true;
                return;
            }

            fnb->add_capture(capture_sym);
            fnb->delegate_invoke(true);
            s = const_cast<scope*>(s->parent());
        }

        resolved_sym = _scope.find(sym->name(), owning_scope);
    }

    auto expr_args = expr.args();

    auto& fn_type = sym->data_type().fn_type();
    if (expr_args.size() != fn_type.arg_types().size())
    {
        _log(
            expr.start().location(),
            "error: function should have " + to_string(fn_type.arg_types().size()) + " args, not " + to_string(expr_args.size()) + ".");
        _has_errors = true;
        return;
    }

    int i = 0;
    bool args_can_fail = false;
    for (auto arg_expr : expr_args)
    {
        auto expected_arg_type = fn_type.arg_types().at(i);
        visit(*arg_expr);
        if (_has_errors)
        {
            break;
        }

        if (arg_expr->can_fail())
        {
            args_can_fail = true;
        }

        if (expected_arg_type != arg_expr->result_type())
        {
            _log(arg_expr->start().location(), "error: type mismatch for argument.");
            _has_errors = true;
            break;
        }

        i++;
    }

    expr.result_type(fn_type.return_type());
    expr.sym_ref(*resolved_sym);
    bool call_can_fail = true;
    if (sym->data_type() == VALUE_TYPE_PURE_FUNCTION)
    {
        // Assume any delegate calls can fail. Only direct calls that cannot fail will be clear.
        const function_builder* fnb = nullptr;
        const function_info* finfo = nullptr;
        if (!_scope.find_function(*sym, fnb, finfo))
        {
            _log(expr.start().location(), "internal error: function info cannot be found.");
            _has_errors = true;
            return;
        }

        if (finfo)
        {
            call_can_fail = finfo->can_fail();
            expr.info(finfo);
        }
        else
        {
            call_can_fail = fnb->can_fail();
            function_info info(fnb->to_info());
            expr.info(&info);
        }
    }

    expr.can_fail(args_can_fail || call_can_fail);
}

void syntax_analyzer::visit_literal(literal_expression& expr)
{
    expr.result_type(value_type_primitive::VALUE_TYPE_SCALAR);
}

void syntax_analyzer::visit_index(index_expression& expr)
{
    visit(*expr.matrix());
    if (_has_errors)
    {
        return;
    }

    if (expr.matrix()->result_type() != value_type_primitive::VALUE_TYPE_MATRIX)
    {
        _log(expr.start().location(), "error: index operation only supported on matrix types.");
        _has_errors = true;
        return;
    }

    auto indices = expr.indices();
    if (indices.size() != 1 && indices.size() != 2)
    {
        _log(expr.start().location(), "error: only 1 or 2 indices are supported.");
        _has_errors = true;
        return;
    }

    for (auto index : indices)
    {
        visit(*index);
        if (_has_errors)
        {
            return;
        }

        if (index->result_type() != value_type_primitive::VALUE_TYPE_SCALAR)
        {
            _log(index->start().location(), "error: index values must be scalar.");
            _has_errors = true;
            return;
        }
    }

    expr.result_type(indices.size() == 2 ? value_type_primitive::VALUE_TYPE_SCALAR : value_type_primitive::VALUE_TYPE_MATRIX);
    expr.can_fail(true);
}

void syntax_analyzer::visit_matrix(matrix_expression& expr)
{
    auto rows = expr.rows();
    int cols = -1;
    if (rows.size() == 0)
    {
        _log(expr.start().location(), "error: matrix must have at least one row.");
        _has_errors = true;
        return;
    }

    bool can_fail = false;
    for (auto& row : rows)
    {
        if (cols == -1)
        {
            cols = row.size();
        }

        if (row.size() == 0)
        {
            _log(expr.start().location(), "error: each row must have at least one column.");
            _has_errors = true;
            return;
        }

        if (row.size() != cols)
        {
            _log(expr.start().location(), "error: row does not have " + to_string(cols) + " columns.");
            _has_errors = true;
            break;
        }

        for (auto& cell : row)
        {
            visit(*cell);
            if (_has_errors)
            {
                return;
            }

            if (cell->result_type() != value_type_primitive::VALUE_TYPE_SCALAR)
            {
                _log(cell->start().location(), "error: cell values must be scalar.");
                _has_errors = true;
                return;
            }

            can_fail = can_fail || cell->can_fail();
        }
    }

    expr.result_type(value_type_primitive::VALUE_TYPE_MATRIX);
    expr.can_fail(can_fail);
}

void syntax_analyzer::visit_var(var_expression& expr)
{
    const scope* owning_scope = nullptr;
    auto sym = _scope.find(expr.identifier(), owning_scope);
    if (!sym)
    {
        _log(expr.start().location(), "error: identifier '" + expr.identifier() + "' not defined.");
        _has_errors = true;
        return;
    }

    auto resolved_sym = sym;
    if (sym->type() != SYMBOL_TYPE_CONSTANT && 
        sym->type() != SYMBOL_TYPE_GLOBAL && 
        sym->type() != SYMBOL_TYPE_EXTERN && 
        owning_scope != &_scope)
    {
        auto s = &_scope;
        while (s != owning_scope && s)
        {
            auto fnb = s->function();
            symbol_info capture_sym(
                sym->name(),
                SYMBOL_TYPE_CAPTURE_MEMBER,
                sym->data_type(), 
                fnb->captures().size());
            if (!s->define(sym->name(), capture_sym))
            {
                _log(expr.start().location(), "internal error: defining capture member " + sym->name());
                _has_errors = true;
                return;
            }

            fnb->add_capture(capture_sym);
            fnb->delegate_invoke(true);
            s = const_cast<scope*>(s->parent());
        }

        resolved_sym = _scope.find(sym->name(), owning_scope);
    }

    expr.sym_ref(*resolved_sym);
    expr.result_type(resolved_sym->data_type());
}

void syntax_analyzer::visit_pow(pow_expression& expr)
{
    visit(*expr.base());
    if (_has_errors)
    {
        return;
    }

    visit(*expr.exponent());
    if (_has_errors)
    {
        return;
    }

    if (expr.base()->result_type() != value_type_primitive::VALUE_TYPE_SCALAR ||
        expr.exponent()->result_type() != value_type_primitive::VALUE_TYPE_SCALAR)
    {
        _log(expr.start().location(), "error: only scalars are supported for the power function.");
        _has_errors = true;
    }

    expr.result_type(value_type_primitive::VALUE_TYPE_SCALAR);
    expr.can_fail(expr.base()->can_fail() || expr.exponent()->can_fail());
}

void syntax_analyzer::visit_inv(inv_expression& expr)
{
    visit(*expr.operand());
    expr.result_type(expr.operand()->result_type());
    expr.can_fail(true);
}

void syntax_analyzer::visit_transpose(transpose_expression& expr)
{
    visit(*expr.operand());
    if (_has_errors)
    {
        return;
    }

    if (expr.operand()->result_type() != value_type_primitive::VALUE_TYPE_MATRIX)
    {
        _log(expr.operand()->start().location(), "error: operand to transpose must be a matrix.");
        _has_errors = true;
    }

    expr.result_type(value_type_primitive::VALUE_TYPE_MATRIX);
    expr.can_fail(expr.operand()->can_fail());
}

void syntax_analyzer::visit_range(range_expression& expr)
{
    expression& from = *expr.from();
    expression& to = *expr.to();
    visit(from);
    if (_has_errors)
    {
        return;
    }

    visit(to);
    if (_has_errors)
    {
        return;
    }

    if (from.result_type() != value_type_primitive::VALUE_TYPE_SCALAR ||
        to.result_type() != value_type_primitive::VALUE_TYPE_SCALAR)
    {
        _log(from.start().location(), "error: range operator only supports scalar operands.");
        _has_errors = true;
    }

    expr.result_type(value_type_primitive::VALUE_TYPE_MATRIX);
    expr.can_fail(expr.from()->can_fail() || expr.to()->can_fail());
}

void syntax_analyzer::visit_if(if_expression& expr)
{
    expression& cond = *expr.condition();
    expression& then = *expr.then();
    expression& else_branch = *expr.else_branch();

    visit(cond);
    if (_has_errors)
    {
        return;
    }

    if (cond.result_type() != value_type_primitive::VALUE_TYPE_BOOL && 
        cond.result_type() != value_type_primitive::VALUE_TYPE_SCALAR)
    {
        _log(cond.start().location(), "Condition must be a boolean or scalar value.");
        _has_errors = true;
        return;
    }

    visit(then);
    if (_has_errors)
    {
        return;
    }

    visit(else_branch);
    if (_has_errors)
    {
        return;
    }

    if (then.result_type() != else_branch.result_type())
    {
        _log(else_branch.start().location(), "error: else branch must be the same type as the then branch.");
        _has_errors = true;
    }

    expr.result_type(then.result_type());
    expr.can_fail(cond.can_fail() || then.can_fail() || else_branch.can_fail());
}

void syntax_analyzer::visit_function(function_expression& expr)
{
    function_builder* fnb = _scope.module().create_function();
    fnb->full_name(string("$anon$") + to_string(_scope.module().functions().size()));
    fnb->delegate_invoke(true);
    expr.fnb(fnb);

    scope* fn_scope = _scope.start_child_scope(fnb);

    vector<value_type> param_types;
    auto p_list = expr.params();
    for (auto p : p_list->params())
    {
        auto p_type = p->to_value_type();
        param_types.push_back(p_type);
        symbol_info param_sym(
            p->name(), // no qualification.
            SYMBOL_TYPE_PARAM,
            p_type);
        if (!fn_scope->define(
            p->name(), 
            param_sym))
        {
            _log(p->start().location(), "error: parameter '" + p->name() + "' already defined.");
            _has_errors = true;
            return;
        }

        fnb->add_param(param_sym);
    }

    // define the function.

    syntax_analyzer body_analyzer(_log, *fn_scope);
    body_analyzer.visit(*expr.body());
    if (body_analyzer.has_errors())
    {
        _has_errors = true;
        return;
    }

    value_type return_type = expr.body()->result_type();
    if (return_type == value_type_primitive::VALUE_TYPE_BOOL)
    {
        return_type = value_type_primitive::VALUE_TYPE_SCALAR;
    }

    fnb->return_type(return_type);
    fnb->can_fail(expr.body()->can_fail()); // The function expression itself does not fail - only when the function is run.

    value_type fn_type(function_type(fnb->return_type(), param_types));
    expr.result_type(fn_type);

    // Create references to the symbols that are referenced by the captures, so the code that initializes the delegate can use them.
    for (auto& c : fnb->captures())
    {
        const scope* owning_scope = nullptr;
        auto cs = _scope.find(c.name(), owning_scope);
        if (owning_scope != &_scope)
        {
            _log(expr.start().location(), "internal error: capture source scope is not the current source. That should have been filled in.");
            _has_errors = true;
            return;
        }

        fnb->add_capture_source(*cs); 
    }
}

void syntax_analyzer::visit_block(block_expression& expr)
{
    auto& body = expr.body();
    visit_block_body(body);
    expr.result_type(body.final()->result_type());
    expr.can_fail(body.can_fail());
}

void syntax_analyzer::statement_analyzer::visit_assign(assign_statement& s)
{
    syntax_analyzer value_sa(_log, _scope);
    value_sa.visit(*s.value());
    if (value_sa.has_errors())
    {
        _has_errors = true;
        return;
    }

    auto var_type = s.value()->result_type();
    if (var_type == VALUE_TYPE_PURE_FUNCTION)
    {
        // function references need to be wrapped in a delegate to be saved as a variable.
        var_type = value_type(var_type.fn_type(), false);
    }

    symbol_info sym(
        _scope.name_qualifier() + s.var_name(), 
        _scope.function() ? SYMBOL_TYPE_LOCAL : SYMBOL_TYPE_GLOBAL, 
        var_type);
    if (!_scope.define(s.var_name(), sym))
    {
        _log(s.start().location(), "Variable '" + s.var_name() + "' already defined.");
        _has_errors = true;
    }

    if (_scope.function())
    {
        _scope.function()->add_local(sym);
    }
    else
    {
        _scope.module().add_global(sym);
    }

    s.symbol(sym);
    s.can_fail(s.value()->can_fail());
}

void syntax_analyzer::statement_analyzer::visit_function(function_statement& s)
{
    function_builder* fnb = _scope.module().create_function();
    string full_name = s.name();
    if (_scope.function())
    {
        full_name = _scope.function()->full_name() + "." + s.name();
    }

    fnb->full_name(full_name);
    scope* fn_scope = _scope.start_child_scope(fnb);

    value_type return_type = param_decl::to_value_type(
        s.has_matrix_return_qualifier(),
        s.function_return_qualifiers());

    fnb->return_type(return_type);
    vector<value_type> param_types;
    auto& p_list = s.params();
    for (auto p : p_list.params())
    {
        auto p_type = p->to_value_type();
        param_types.push_back(p_type);
        symbol_info param_sym(
            p->name(), // no qualification.
            SYMBOL_TYPE_PARAM,
            p_type);
        if (!fn_scope->define(
            p->name(), 
            param_sym))
        {
            _log(p->start().location(), "error: parameter '" + p->name() + "' already defined.");
            _has_errors = true;
            return;
        }

        fnb->add_param(param_sym);
    }

    // define the function.
    value_type fn_type(function_type(return_type, param_types), true);
    symbol_info fn_sym(
        s.name(),
        _scope.parent() ? SYMBOL_TYPE_LOCAL : SYMBOL_TYPE_GLOBAL,
        fn_type);
    if (!_scope.define(s.name(), fn_sym))
    {
        _log(s.start().location(), "error: function '" + s.name() + "' already defined.");
        _has_errors = true;
        return;
    }

    syntax_analyzer body_analyzer(_log, *fn_scope);
    body_analyzer.visit(*s.body());
    if (body_analyzer.has_errors())
    {
        _has_errors = true;
        return;
    }

    if (s.body()->result_type() != fnb->return_type())
    {
        _log(s.start().location(), "error: return type mismatch.");
        _has_errors = true;
        return;
    }

    fnb->can_fail(s.body()->can_fail()); // The function statement itself does not fail - only when the function is run.
    s.symbol(fnb); 
}

void syntax_analyzer::visit_block_body(block_body& program)
{
    statement_analyzer sta(_log, _scope);
    for (auto st : program.statements())
    {
        sta.visit(*st);
        if (sta.has_error())
        {
            _has_errors = true;
            return;
        }

        if (st->can_fail())
        {
            program.can_fail(true);
        }
    }

    visit(*program.final());
    if (program.final()->can_fail())
    {
        program.can_fail(true);
    }
}
