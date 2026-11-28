/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file expression.cpp
 * Implementation of the expression class.
 */
#include "calcdemo.hpp"

using namespace calc;
using namespace std;

expression::expression(const token& start)
: _start(start)
{
}
