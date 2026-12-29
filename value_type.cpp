/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file value_type.cpp
 * Implementation of the value_type class.
 */
#include "calclang.hpp"

using namespace calc;
using namespace std;

bool value_type::operator==(const value_type& other) const
{
    bool result = _primitive == other._primitive;
    if (!result)
    {
        return result;
    }

    if (_primitive != VALUE_TYPE_DELEGATE)
    {
        return result;
    }

    if (_fn_type && other._fn_type)
    {
        return *_fn_type == *other._fn_type;
    }

    return false;
}