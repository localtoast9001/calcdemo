/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file add_expression.cpp
 * Implementation of the add_expression class.
 */

 #include "calcdemo.hpp"

 using namespace std;
 using namespace calc;

expression_type add_expression::type() const 
{ 
    return EXPRESSION_ADD; 
}

void add_expression::accept(expression_visitor& v) const
{
    v.visit_add(*this);
}
