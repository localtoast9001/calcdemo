/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file unary_expression.cpp
 * Implementation of the unary_expression class.
 */
#include "calcdemo.hpp"

using namespace std;
using namespace calc;

expression_type unary_expression::type() const
{
    return EXPRESSION_UNARY;
}

void unary_expression::accept(expression_visitor& v) const
{
    v.visit_unary(*this);
}
