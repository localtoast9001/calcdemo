/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file library.cpp
 * Implementation of the library class.
 */
#include "calclang.hpp"
#include <cmath>
#include <map>

using namespace std;
using namespace calc;

class fn_reg
{
public:
    fn_reg(const char* name, bool can_fail = false, const char* extern_prefix = nullptr)
    : _name(name), _can_fail(can_fail), _extern_prefix(extern_prefix)
    {
    }

    const char* name() const { return _name; }
    bool can_fail() const { return _can_fail; }
    const char* extern_prefix() const { return _extern_prefix; }

    unique_ptr<function_info> to_info(const function_type& ft) const
    {
        string n = name();
        return make_unique<function_info>(
            n,
            ft,
            extern_prefix() ? _extern_prefix + n : n,
            can_fail());
    }

private:
    const char* _name;
    bool _can_fail;
    const char* _extern_prefix;
};

const fn_reg UnaryScalarFunctions[] =
{
    "sin",
    "cos",
    "tan",
    "sqrt",
    "ln",
    "log",
    "floor",
    "ceil",
    "round",
    "sq",
    "abs",
    "exp",
    "rad",
    "deg",
};

const fn_reg BinaryScalarFunctions[] =
{
    "pow",
    "logn",
};

// function xxx(range[], func(i)) ...
const fn_reg ScalarOfRangeUnaryDelegateFunctions[] = 
{
    { "sum", true, },
    { "product", true, },
};

const char* MatrixPrefix = "MATRIX_";
const fn_reg UnaryMatrixOfMatrixFunctions[] = 
{
    { "inv", true, MatrixPrefix },
    { "transpose", false, MatrixPrefix },
    { "ref", true, MatrixPrefix },
    { "rref", true, MatrixPrefix },
};

const fn_reg UnaryScalarOfMatrixFunctions[] = 
{
    { "det", true, MatrixPrefix },
    { "rows", false, MatrixPrefix },
    { "cols", false, MatrixPrefix },
};

const fn_reg UnaryMatrixOfScalarFunctions[] = 
{
    { "id", true, MatrixPrefix },
};

const fn_reg BinaryMatrixOfScalarScalarFunctions[] =
{
    { "zero", true, MatrixPrefix },
};

const fn_reg BinaryMatrixOfMatrixScalarFunctions[] =
{
    { "row", true, MatrixPrefix },
    { "col", true, MatrixPrefix },
};

const fn_reg BinaryMatrixOfMatrixMatrixFunctions[] = 
{
    { "augment", true, MatrixPrefix },
};

const fn_reg MatrixOfMatrixScalarScalarFunctions[] = 
{
    { "rswap", true, MatrixPrefix },
    { "multr", true, MatrixPrefix },
};

const fn_reg MatrixOfMatrixScalarScalarScalarFunctions[] = 
{
    { "mradd", true, MatrixPrefix },
};

const fn_reg ReduceFunction("reduce", true);
const fn_reg RReduceFunction("rreduce", true);
const fn_reg CReduceFunction("creduce", true);
const fn_reg AnyFunction("any", true);
const fn_reg FilterFunction("filter", true);
const fn_reg ForeachFunction("foreach", true);
const fn_reg ForFunction("for", true, "_");

map<string, double> Constants = 
{
    { "pi", M_PI },
    { "e", M_E },
    { "tau", 2 * M_PI },
    { "phi", (1.0 + sqrt(5)) / 2.0 },
};

const function_info* library::find(const string& name) const
{
    auto it = _functions.find(name);
    return it != _functions.end() ? it->second.get() : nullptr;
}

bool library::find(const string& name, double& value) const
{
    auto it = _constants.find(name);
    if (it == _constants.end())
    {
        return false;
    }

    value = it->second;
    return true;
}

void library::init()
{
    _constants = Constants;
    
    function_type unary_function_type(
        value_type_primitive::VALUE_TYPE_SCALAR, 
        { value_type_primitive::VALUE_TYPE_SCALAR });

    function_type binary_function_type(
        value_type_primitive::VALUE_TYPE_SCALAR,
        vector<value_type>(2, value_type_primitive::VALUE_TYPE_SCALAR));

    for (const auto& fr : UnaryScalarFunctions)
    {
        _functions[fr.name()] = fr.to_info(unary_function_type);
    }

    for (const auto& fr : BinaryScalarFunctions)
    {
        _functions[fr.name()] = fr.to_info(binary_function_type);
    }

    function_type unary_m_of_m_fn_type(
        value_type_primitive::VALUE_TYPE_MATRIX,
        { value_type_primitive::VALUE_TYPE_MATRIX });
    function_type unary_m_of_s_fn_type(
        value_type_primitive::VALUE_TYPE_MATRIX,
        { value_type_primitive::VALUE_TYPE_SCALAR });
    function_type unary_s_of_m_fn_type(
        value_type_primitive::VALUE_TYPE_SCALAR,
        { value_type_primitive::VALUE_TYPE_MATRIX });

    function_type binary_m_of_s_s_fn_type(
        value_type_primitive::VALUE_TYPE_MATRIX,
        {
            value_type_primitive::VALUE_TYPE_SCALAR,
            value_type_primitive::VALUE_TYPE_SCALAR
        });
    function_type binary_m_of_m_s_fn_type(
        value_type_primitive::VALUE_TYPE_MATRIX,
        {
            value_type_primitive::VALUE_TYPE_MATRIX,
            value_type_primitive::VALUE_TYPE_SCALAR
        });
    function_type binary_m_of_m_m_fn_type(
        value_type_primitive::VALUE_TYPE_MATRIX,
        {
            value_type_primitive::VALUE_TYPE_MATRIX,
            value_type_primitive::VALUE_TYPE_MATRIX
        });

    function_type m_of_m_s_s_fn_type(
        value_type_primitive::VALUE_TYPE_MATRIX,
        {
            value_type_primitive::VALUE_TYPE_MATRIX,
            value_type_primitive::VALUE_TYPE_SCALAR,
            value_type_primitive::VALUE_TYPE_SCALAR
        });
    function_type m_of_m_s_s_s_fn_type(
        value_type_primitive::VALUE_TYPE_MATRIX,
        {
            value_type_primitive::VALUE_TYPE_MATRIX,
            value_type_primitive::VALUE_TYPE_SCALAR,
            value_type_primitive::VALUE_TYPE_SCALAR,
            value_type_primitive::VALUE_TYPE_SCALAR,
        });

    for (const auto& fr : UnaryMatrixOfMatrixFunctions)
    {
        _functions[fr.name()] = fr.to_info(unary_m_of_m_fn_type);
    }

    for (const auto& fr : UnaryMatrixOfScalarFunctions)
    {
        _functions[fr.name()] = fr.to_info(unary_m_of_s_fn_type);
    }

    for (const auto& fr : UnaryScalarOfMatrixFunctions)
    {
        _functions[fr.name()] = fr.to_info(unary_s_of_m_fn_type);
    }

    for (const auto& fr : BinaryMatrixOfScalarScalarFunctions)
    {
        _functions[fr.name()] = fr.to_info(binary_m_of_s_s_fn_type);
    }

    for (const auto& fr : BinaryMatrixOfMatrixScalarFunctions)
    {
        _functions[fr.name()] = fr.to_info(binary_m_of_m_s_fn_type);
    }

    for (const auto& fr : BinaryMatrixOfMatrixMatrixFunctions)
    {
        _functions[fr.name()] = fr.to_info(binary_m_of_m_m_fn_type);
    }

    for (const auto& fr : MatrixOfMatrixScalarScalarFunctions)
    {
        _functions[fr.name()] = fr.to_info(m_of_m_s_s_fn_type);
    }

    for (const auto& fr : MatrixOfMatrixScalarScalarScalarFunctions)
    {
        _functions[fr.name()] = fr.to_info(m_of_m_s_s_s_fn_type);
    }

    function_type s_of_m_fn_s_s(
        value_type_primitive::VALUE_TYPE_SCALAR,
        {
            value_type_primitive::VALUE_TYPE_MATRIX,
            unary_function_type,
        });
    for (const auto& fr : ScalarOfRangeUnaryDelegateFunctions)
    {
        _functions[fr.name()] = fr.to_info(s_of_m_fn_s_s);
    }

    function_type reduce_type(
        value_type_primitive::VALUE_TYPE_SCALAR,
        {
            value_type_primitive::VALUE_TYPE_MATRIX,
            binary_function_type,
            value_type_primitive::VALUE_TYPE_SCALAR,
        });
    _functions[ReduceFunction.name()] = ReduceFunction.to_info(reduce_type);

    function_type mreduce_type(
        value_type_primitive::VALUE_TYPE_MATRIX,
        {
            value_type_primitive::VALUE_TYPE_MATRIX,
            binary_m_of_m_m_fn_type,
            value_type_primitive::VALUE_TYPE_MATRIX,
        });
    _functions[RReduceFunction.name()] = RReduceFunction.to_info(mreduce_type);
    _functions[CReduceFunction.name()] = CReduceFunction.to_info(mreduce_type);

    function_type any_type(
        value_type_primitive::VALUE_TYPE_SCALAR,
        {
            value_type_primitive::VALUE_TYPE_MATRIX,
            unary_function_type,
        });
    _functions[AnyFunction.name()] = AnyFunction.to_info(any_type);
    
    function_type filter_or_map_type(
        value_type_primitive::VALUE_TYPE_MATRIX,
        {
            value_type_primitive::VALUE_TYPE_MATRIX,
            unary_function_type,
        });
    _functions[FilterFunction.name()] = FilterFunction.to_info(filter_or_map_type);
    _functions[ForeachFunction.name()] = ForeachFunction.to_info(filter_or_map_type);
    
    function_type for_type(
        value_type_primitive::VALUE_TYPE_MATRIX,
        {
            value_type_primitive::VALUE_TYPE_SCALAR,
            value_type_primitive::VALUE_TYPE_SCALAR,
            binary_function_type,
        });
    _functions[ForFunction.name()] = ForFunction.to_info(for_type);
}
