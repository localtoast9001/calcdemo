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

FunctionType* code_generator_context::convert(const function_type& source, bool delegate_invoke)
{
    vector<Type*> args;
    if (delegate_invoke)
    {
        args.push_back(PointerType::get(context(), 0));
    }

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

StructType* code_generator_context::get_delegate_vtbl_type()
{
    StructType* result = StructType::getTypeByName(context(), "DELEGATE_VTBL");
    if (!result)
    {
        result = create_delegate_vtbl_type();
    }

    return result;
}

StructType* code_generator_context::create_delegate_vtbl_type()
{
    auto pt = PointerType::get(context(), 0);

    auto result = StructType::create(context(), "DELEGATE_VTBL");
    result->setBody(
        {
            pt,
            pt
        },
        false);
    return result;
}

Type* code_generator_context::get_size_t_type()
{
    auto& dl = mod().getDataLayout();
    unsigned ptr_size = dl.getPointerSizeInBits();
    return Type::getIntNTy(context(), ptr_size);
}

void code_generator_context::log_internal_error(
    const calc::source_location& source_loc, 
    const char* file,
    unsigned line)
{
    _log(source_loc, "internal error. " + string(file) + ":" + to_string(line));
}
