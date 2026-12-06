/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file range_expression.cpp
 * Implementation of the range_expression class.
 */
#include "calclang.hpp"

using namespace std;
using namespace calc;

expression_type range_expression::type() const
{
    return expression_type::EXPRESSION_RANGE;
}

void range_expression::accept(expression_visitor& v)
{
    v.visit_range(*this);
}