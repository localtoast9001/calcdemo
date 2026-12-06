/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file cmp_expression.cpp
 * Implementation of the cmp_expression class.
 */
#include "calclang.hpp"

using namespace std;
using namespace calc;

expression_type cmp_expression::type() const
{
    return expression_type::EXPRESSION_CMP;
}

void cmp_expression::accept(expression_visitor& v)
{
    v.visit_cmp(*this);
}