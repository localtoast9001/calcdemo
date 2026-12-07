/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file function_expression.cpp
 * Implementation of the function_expression class.
 */
#include "calclang.hpp"

using namespace std;
using namespace calc;

expression_type function_expression::type() const
{
    return expression_type::EXPRESSION_FUNCTION;
}

void function_expression::accept(expression_visitor& v)
{
    v.visit_function(*this);
}