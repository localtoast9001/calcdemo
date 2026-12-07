/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file assign_statement.cpp
 * Implementation of the assign_statement class.
 */
#include "calclang.hpp"

using namespace calc;

statement_type assign_statement::type() const
{
    return statement_type::STATEMENT_ASSIGN;
}

void assign_statement::accept(statement_visitor& v)
{
    v.visit_assign(*this);
}