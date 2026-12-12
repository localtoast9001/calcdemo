/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file param_list.cpp
 * Implementation of the param_list class.
 */
#include "calclang.hpp"

using namespace std;
using namespace calc;

vector<value_type> param_list::to_value_types() const
{
    vector<value_type> result;
    for (auto& p : _params)
    {
        result.push_back(p->to_value_type());
    }

    return result;
}