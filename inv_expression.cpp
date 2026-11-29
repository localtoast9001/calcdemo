/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file inv_expression.cpp
 * Implementation of the inv_expression class.
 */
#include "calcdemo.hpp"

using namespace std;
using namespace calc;

inv_expression::inv_expression(
    const token& start,
    unique_ptr<expression>&& move_operand)
: expression(start), _operand(std::move(move_operand))
{
}

expression_type inv_expression::type() const
{
    return expression_type::EXPRESSION_INV;
}

void inv_expression::accept(expression_visitor& v) const
{
    v.visit_inv(*this);
}