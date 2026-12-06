/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file block_expression.cpp
 * Implementation of the block_expression class.
 */
#include "calclang.hpp"

using namespace std;
using namespace calc;

expression_type block_expression::type() const
{
    return expression_type::EXPRESSION_BLOCK;
}

void block_expression::accept(expression_visitor& v)
{
    v.visit_block(*this);
}