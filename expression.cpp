/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file expression.cpp
 * Implementation of the expression class.
 */
#include "calclang.hpp"

using namespace calc;
using namespace std;

expression::expression(const token& start)
: parse_node(start), _result_type(), _can_fail(false)
{
}
