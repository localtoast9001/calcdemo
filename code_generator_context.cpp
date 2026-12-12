/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file code_generator_context.cpp
 * Implementation of the code_generator_context class.
 */
#include "calcdemo.hpp"

using namespace std;
using namespace llvm;
using namespace calc;

Type* code_generator_context::convert(value_type source)
{
    switch (source.primitive())
    {
        case value_type_primitive::VALUE_TYPE_MATRIX:
            return PointerType::get(context(), 0);
        case value_type_primitive::VALUE_TYPE_SCALAR:
            return Type::getDoubleTy(context());
        case value_type_primitive::VALUE_TYPE_BOOL:
            return Type::getInt1Ty(context());
        default:
            return PointerType::get(context(), 0);
    }
}

FunctionType* code_generator_context::convert(const function_type& source)
{
    vector<Type*> args;
    for (auto source_arg : source.arg_types())
    {
        args.push_back(convert(source_arg));
    }

    return FunctionType::get(convert(source.return_type()), args, false);
}

StructType* code_generator_context::create_matrix_type()
{
    auto matrix_type = StructType::create(context(), "MATRIX");
    matrix_type->setBody(
        {
            Type::getInt32Ty(context()),
            Type::getInt32Ty(context()),
            ArrayType::get(Type::getDoubleTy(context()), 0)
        },
        false);
    return matrix_type;
}

