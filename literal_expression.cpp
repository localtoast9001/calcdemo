/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file literal_expression.cpp
 * Implementation of the literal_expression class.
 */
#include "calcdemo.hpp"

using namespace std;
using namespace calc;

expression_type literal_expression::type() const
{
    return EXPRESSION_LITERAL;
}

void literal_expression::accept(expression_visitor& v) const
{
    v.visit_literal(*this);
}
