/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file call_expression.cpp
 * Implementation of the call_expression class.
 */

#include "calcdemo.hpp"

using namespace std;
using namespace calc;

call_expression::call_expression(
    const token& start,
    const string& fn,
    list<unique_ptr<expression>>&& move_args)
: expression(start), _function_name(fn), _args(std::move(move_args))
{
}

expression_type call_expression::type() const
{
    return expression_type::EXPRESSION_CALL;
}

void call_expression::accept(expression_visitor& v) const
{
    v.visit_call(*this);
}