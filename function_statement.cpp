/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file function_statement.cpp
 * Implementation of the function_statement class.
 */
#include "calclang.hpp"

using namespace std;
using namespace calc;

statement_type function_statement::type() const
{
    return statement_type::STATEMENT_FUNCTION;
}

void function_statement::accept(statement_visitor& v)
{
    v.visit_function(*this);
}