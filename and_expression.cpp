/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file and_expression.cpp
 * Implementation of the and_expression class.
 */
#include "calclang.hpp"

using namespace std;
using namespace calc;

expression_type and_expression::type() const
{
    return expression_type::EXPRESSION_AND;
}

void and_expression::accept(expression_visitor& v)
{
    v.visit_and(*this);
}