/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file matrix_expression.cpp
 * Implementation of the matrix_expression class.
 */
#include "calcdemo.hpp"

using namespace std;
using namespace calc;

matrix_expression::matrix_expression(
    const token& start,
    std::list<row>&& move_rows)
: expression(start), _rows(std::move(move_rows))
{
}

expression_type matrix_expression::type() const
{
    return expression_type::EXPRESSION_MATRIX;
}

void matrix_expression::accept(expression_visitor& v) const
{
    v.visit_matrix(*this);
}
