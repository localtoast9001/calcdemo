/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file transpose_expression.cpp
 * Implementation of the transpose_expression class.
 */
#include "calcdemo.hpp"

using namespace std;
using namespace calc;

transpose_expression::transpose_expression(
    const token& start,
    unique_ptr<expression>&& move_operand)
: expression(start), _operand(std::move(move_operand))
{
}

expression_type transpose_expression::type() const
{
    return expression_type::EXPRESSION_TRANSPOSE;
}

void transpose_expression::accept(expression_visitor& v) const
{
    v.visit_transpose(*this);
}
