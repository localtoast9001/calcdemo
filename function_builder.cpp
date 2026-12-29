/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file function_builder.cpp
 * Implementation of the function_builder class.
 */
#include "calclang.hpp"

using namespace std;
using namespace calc;

function_builder::function_builder()
:
    _full_name(),
    _parameters(),
    _local_vars(),
    _captures(),
    _return_type(),
    _can_fail(false),
    _delegate_invoke(false)
{
}

function_info function_builder::to_info() const
{
    std::vector<value_type> arg_types;
    for (auto p : _parameters)
    {
        arg_types.push_back(p.data_type());
    }

    return function_info(_full_name, function_type(_return_type, arg_types), _full_name, _can_fail);
}
