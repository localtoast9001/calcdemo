/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file or_expression.cpp
 * Implementation of the or_expression class.
 */
#include "calclang.hpp"

using namespace std;
using namespace calc;

expression_type or_expression::type() const
{
    return expression_type::EXPRESSION_OR;
}

void or_expression::accept(expression_visitor& v)
{
    v.visit_or(*this);
}