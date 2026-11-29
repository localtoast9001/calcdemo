/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file var_expression.cpp
 * Implementation of the var_expression class.
 */
#include "calcdemo.hpp"

using namespace std;
using namespace calc;

expression_type var_expression::type() const
{
    return expression_type::EXPRESSION_VAR;
}

void var_expression::accept(expression_visitor& v) const
{
    v.visit_var(*this);
}