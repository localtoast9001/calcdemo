/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file param_decl.cpp
 * Implementation of the param_decl class.
 */
#include "calclang.hpp"

using namespace std;
using namespace calc;

value_type param_decl::to_value_type() const
{
    return to_value_type(_has_matrix_qualifier, _function_qualifiers);
}

value_type param_decl::to_value_type(
    bool has_matrix_qualifier,
    stdhelp::const_enumerable<param_list> fn_qualifiers)
{
    value_type result = has_matrix_qualifier ?
        VALUE_TYPE_MATRIX :
        VALUE_TYPE_SCALAR;
    for (auto plist : fn_qualifiers)
    {
        function_type fn_type = function_type(result, plist->to_value_types());
        result = fn_type;
    }

    return result;
}
