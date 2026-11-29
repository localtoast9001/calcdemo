/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file pow_expression.cpp
 * Implementation of the pow_expression class.
 */
#include "calcdemo.hpp"

using namespace std;
using namespace calc;

pow_expression::pow_expression(
    const token& start,
    unique_ptr<expression>&& move_base,
    unique_ptr<expression>&& move_exp)
: expression(start), _base(std::move(move_base)), _exponent(std::move(move_exp))
{
}

expression_type pow_expression::type() const
{
    return expression_type::EXPRESSION_POW;
}

void pow_expression::accept(expression_visitor& v) const
{
    v.visit_pow(*this);
}