/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file if_expression.cpp
 * Implementation of the if_expression class.
 */
#include "calclang.hpp"

using namespace std;
using namespace calc;

expression_type if_expression::type() const
{
    return expression_type::EXPRESSION_IF;
}

void if_expression::accept(expression_visitor& v)
{
    v.visit_if(*this);
}