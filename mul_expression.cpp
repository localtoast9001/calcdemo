/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file mul_expression.cpp
 * Implementation of the mul_expression class.
 */

 #include "calcdemo.hpp"

 using namespace std;
 using namespace calc;

expression_type mul_expression::type() const
{
    return EXPRESSION_MUL;
}

void mul_expression::accept(expression_visitor& v) const
{
    v.visit_mul(*this);
}
