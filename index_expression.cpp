/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file index_expression.cpp
 * Implementation of the index_expression class.
 */
#include "calcdemo.hpp"

using namespace std;
using namespace calc;

index_expression::index_expression(
    const token& start,
    std::unique_ptr<expression>&& move_matrix,
    std::list<std::unique_ptr<expression>>&& move_indices)
: expression(start), _matrix(std::move(move_matrix)), _indices(std::move(move_indices))
{
}

expression_type index_expression::type() const
{
    return expression_type::EXPRESSION_INDEX;
}

void index_expression::accept(expression_visitor& v) const
{
    v.visit_index(*this);
}

