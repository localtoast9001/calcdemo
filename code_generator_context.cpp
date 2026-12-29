/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file code_generator_context.cpp
 * Implementation of the code_generator_context class.
 */
#include "calcdemo.hpp"

using namespace std;
using namespace llvm;
using namespace calc;

const char code_generator_context::DelegateVtblTypeName[] = "DELEGATE_VTBL";
const char code_generator_context::MatrixAllocFuncName[] = "MATRIX_alloc";
const char code_generator_context::MatrixFreeFuncName[] = "MATRIX_free";
const char code_generator_context::MatrixCopyFuncName[] = "MATRIX_copy";
const char code_generator_context::MatrixGetFuncName[] = "MATRIX_get";
const char code_generator_context::MatrixSetFuncName[] = "MATRIX_set";
const char code_generator_context::MatrixNegFuncName[] = "MATRIX_neg";
const char code_generator_context::MatrixInvFuncName[] = "MATRIX_inv";
const char code_generator_context::MatrixTransposeFuncName[] = "MATRIX_transpose";
const char code_generator_context::MatrixAddFuncName[] = "MATRIX_add";
const char code_generator_context::MatrixSubFuncName[] = "MATRIX_sub";
const char code_generator_context::MatrixMulFuncName[] = "MATRIX_mul";
const char code_generator_context::MatrixAddSFuncName[] = "MATRIX_adds";
const char code_generator_context::MatrixSubSFuncName[] = "MATRIX_subs";
const char code_generator_context::MatrixSSubFuncName[] = "MATRIX_ssub";
const char code_generator_context::MatrixMulSFuncName[] = "MATRIX_muls";
const char code_generator_context::MatrixDivSFuncName[] = "MATRIX_divs";

const char code_generator_context::DelegateAllocFuncName[] = "DELEGATE_alloc";
const char code_generator_context::DelegateFreeFuncName[] = "DELEGATE_free";
const char code_generator_context::DelegateCopyFuncName[] = "DELEGATE_copy";
const char code_generator_context::DelegateRefScalarFuncName[] = "DELEGATE_ref_scalar";
const char code_generator_context::DelegateRefMatrixFuncName[] = "DELEGATE_ref_matrix";
const char code_generator_context::DelegateRefDelegateFuncName[] = "DELEGATE_ref_delegate";

const char code_generator_context::TracePtrFuncName[] = "TRACE_ptr";

Type* code_generator_context::convert(value_type source)
{
    switch (source.primitive())
    {
        case value_type_primitive::VALUE_TYPE_MATRIX:
            return get_matrix_ptr_type();
        case value_type_primitive::VALUE_TYPE_SCALAR:
            return get_double_type();
        case value_type_primitive::VALUE_TYPE_BOOL:
            return get_bool_type();
        case value_type_primitive::VALUE_TYPE_DELEGATE:
            return get_delegate_ptr_type();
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
    StructType* result = StructType::getTypeByName(context(), DelegateVtblTypeName);
    if (!result)
    {
        result = create_delegate_vtbl_type();
    }

    return result;
}

StructType* code_generator_context::create_delegate_vtbl_type()
{
    auto pt = PointerType::get(context(), 0);

    auto result = StructType::create(context(), DelegateVtblTypeName);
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

Type* code_generator_context::get_bool_type()
{
    return Type::getInt1Ty(context());
}

Type* code_generator_context::get_double_type()
{
    return Type::getDoubleTy(context());
}

Type* code_generator_context::get_int32_type()
{
    return Type::getInt32Ty(context());
}

Type* code_generator_context::get_matrix_ptr_type()
{
    return PointerType::get(context(), 0);
}

Type* code_generator_context::get_delegate_ptr_type()
{
    return PointerType::get(context(), 0);
}

Value* code_generator_context::get_false()
{
    return ConstantInt::getFalse(get_bool_type());
}

Value* code_generator_context::get_zero()
{
    return ConstantFP::getZero(get_double_type());
}

Value* code_generator_context::get_nullptr()
{
    return ConstantPointerNull::get(PointerType::get(context(), 0));
}

Function* code_generator_context::get_matrix_alloc()
{
    Function* result = _module.getFunction(MatrixAllocFuncName);
    if (!result)
    {
        auto int_type = get_int32_type();
        auto alloc_fn_type = FunctionType::get(
            get_matrix_ptr_type(),
            {
                int_type,
                int_type
            },
            false);
        result = Function::Create(
            alloc_fn_type,
            Function::ExternalLinkage,
            MatrixAllocFuncName,
            &_module);
    }

    return result;
}

Function* code_generator_context::get_matrix_free()
{
    auto result = _module.getFunction(MatrixFreeFuncName);
    if (!result)
    {
        auto free_fn_type = FunctionType::get(
            Type::getVoidTy(context()),
            {
                get_matrix_ptr_type(),
            },
            false);
        result = Function::Create(
            free_fn_type,
            Function::ExternalLinkage,
            MatrixFreeFuncName,
            &_module);
    }

    return result;
}

Function* code_generator_context::get_matrix_copy()
{
    return get_matrix_unary_function(MatrixCopyFuncName);
}

Function* code_generator_context::get_matrix_get()
{
    auto result = _module.getFunction(MatrixGetFuncName);
    if (!result)
    {
        auto double_type = get_double_type();
        auto int_type = get_int32_type();
        auto mat_ptr_type = get_matrix_ptr_type();
        auto get_fn_type = FunctionType::get(
            double_type,
            {
                mat_ptr_type,
                int_type,
                int_type,
            },
            false);
        result = Function::Create(
            get_fn_type,
            Function::ExternalLinkage,
            "MATRIX_get",
            &_module);        
    }

    return result;
}

Function* code_generator_context::get_matrix_set()
{
    auto result = _module.getFunction(MatrixSetFuncName);
    if (!result)
    {
        auto mat_ptr_type = get_matrix_ptr_type();
        auto int_type = get_int32_type();
        auto set_fn_type = FunctionType::get(
            Type::getVoidTy(context()),
            {
                mat_ptr_type,
                int_type,
                int_type,
                get_double_type(),
            },
            false);
        result = Function::Create(
            set_fn_type,
            Function::ExternalLinkage,
            "MATRIX_set",
            _module);
    }

    return result;
}

Function* code_generator_context::get_trace_ptr()
{
    auto result = _module.getFunction(TracePtrFuncName);
    if (!result)
    {
        auto ptr_type = PointerType::get(_context, 0);
        auto fn_type = FunctionType::get(
            Type::getVoidTy(_context),
            {
                ptr_type,
            },
            false);
        result = Function::Create(
            fn_type,
            Function::ExternalLinkage,
            TracePtrFuncName,
            _module);
    }

    return result;
}

Function* code_generator_context::get_matrix_neg()
{
    // function to get the negative of a matrix.
    return get_matrix_unary_function(MatrixNegFuncName);
}

Function* code_generator_context::get_matrix_inv()
{
    return get_matrix_unary_function(MatrixInvFuncName);
}

Function* code_generator_context::get_matrix_transpose()
{
    return get_matrix_unary_function(MatrixTransposeFuncName);
}

Function* code_generator_context::get_matrix_add()
{
    return get_matrix_binary_function(MatrixAddFuncName);
}

Function* code_generator_context::get_matrix_sub()
{
    return get_matrix_binary_function(MatrixSubFuncName);
}

Function* code_generator_context::get_matrix_mul()
{
    return get_matrix_binary_function(MatrixMulFuncName);
}

Function* code_generator_context::get_matrix_adds()
{
    return get_matrix_of_matrix_scalar_function(MatrixAddSFuncName);
}

Function* code_generator_context::get_matrix_subs()
{
    return get_matrix_of_matrix_scalar_function(MatrixSubSFuncName);
}

Function* code_generator_context::get_matrix_ssub()
{
    return get_matrix_of_scalar_matrix_function(MatrixSSubFuncName);
}

Function* code_generator_context::get_matrix_muls()
{
    return get_matrix_of_matrix_scalar_function(MatrixMulSFuncName);
}

Function* code_generator_context::get_matrix_divs()
{
    return get_matrix_of_matrix_scalar_function(MatrixDivSFuncName);
}

Function* code_generator_context::get_delegate_alloc()
{
    auto result = _module.getFunction(DelegateAllocFuncName);
    if (!result)
    {
        auto pt = get_delegate_ptr_type();
        auto size_t_type = get_size_t_type();
        FunctionType* alloc_fn_type = FunctionType::get(
            pt,
            {
                pt,     
                size_t_type,
            },
            false);
        result = Function::Create(
            alloc_fn_type,
            GlobalValue::ExternalLinkage, 
            DelegateAllocFuncName,
            _module);
    }

    return result;
}

Function* code_generator_context::get_delegate_free()
{
    auto result = _module.getFunction(DelegateFreeFuncName);
    if (!result)
    {
        FunctionType* free_fn_type = FunctionType::get(
            Type::getVoidTy(context()),
            {
                get_delegate_ptr_type(),
            },
            false);
        result = Function::Create(
            free_fn_type,
            GlobalValue::ExternalLinkage,
            DelegateFreeFuncName,
            _module);
    }

    return result;
}

Function* code_generator_context::get_delegate_copy()
{
    auto result = _module.getFunction(DelegateCopyFuncName);
    if (!result)
    {
        auto pt = get_delegate_ptr_type();
        FunctionType* copy_fn_type = FunctionType::get(
            pt,
            {
                pt,
            },
            false);
        result = Function::Create(
            copy_fn_type,
            GlobalValue::ExternalLinkage,
            "DELEGATE_copy",
            _module);
    }

    return result;
}

Function* code_generator_context::get_matrix_unary_function(const char* name)
{
    auto result = _module.getFunction(name);
    if (!result)
    {
        auto mat_ptr_type = get_matrix_ptr_type();
        auto fn_type = FunctionType::get(
            mat_ptr_type,
            vector(1, mat_ptr_type),
            false);
        result = Function::Create(
            fn_type, 
            Function::ExternalLinkage,
            name,
            _module);
    }

    return result;
}

Function* code_generator_context::get_matrix_binary_function(const char* name)
{
    auto result = _module.getFunction(name);
    if (!result)
    {
        auto mat_ptr_type = get_matrix_ptr_type();
        auto bin_fn_type = FunctionType::get(
            mat_ptr_type,
            vector(2, mat_ptr_type),
            false);
        result = Function::Create(
            bin_fn_type, 
            Function::ExternalLinkage,
            name,
            _module);
    }

    return result;
}

Function* code_generator_context::get_matrix_of_matrix_scalar_function(const char* name)
{
    auto result = _module.getFunction(name);
    if (!result)
    {
        auto mat_ptr_type = get_matrix_ptr_type();
        auto bin_m_s_type = FunctionType::get(
            mat_ptr_type,
            {
                mat_ptr_type,
                get_double_type(),
            },
            false);
        result = Function::Create(
            bin_m_s_type,
            Function::ExternalLinkage,
            name,
            _module);     
    }

    return result;
}

Function* code_generator_context::get_matrix_of_scalar_matrix_function(const char* name)
{
    auto result = _module.getFunction(name);
    if (!result)
    {
        auto mat_ptr_type = get_matrix_ptr_type();
        auto bin_s_m_type = FunctionType::get(
            mat_ptr_type,
            {
                get_double_type(),
                mat_ptr_type,
            },
            false);
        result = Function::Create(
            bin_s_m_type,
            Function::ExternalLinkage,
            name,
            _module);
    }

    return result;
}

Function* code_generator_context::get_delegate_ref_scalar()
{
    return get_delegate_capture_ref_function(DelegateRefScalarFuncName);
}

Function* code_generator_context::get_delegate_ref_matrix()
{
    return get_delegate_capture_ref_function(DelegateRefMatrixFuncName);
}

Function* code_generator_context::get_delegate_ref_delegate()
{
    return get_delegate_capture_ref_function(DelegateRefDelegateFuncName);
}

Function* code_generator_context::get_delegate_capture_ref_function(const char* name)
{
    auto result = _module.getFunction(name);
    if (!result)
    {
        auto delegate_ptr_type = get_delegate_ptr_type();
        auto fn_type = FunctionType::get(
            PointerType::get(_context, 0),
            {
                delegate_ptr_type,
                get_size_t_type(),
            },
            false);
        result = Function::Create(
            fn_type,
            Function::ExternalLinkage,
            name,
            _module);
    }

    return result;
}


void code_generator_context::log_internal_error(
    const calc::source_location& source_loc, 
    const char* file,
    unsigned line)
{
    _log(source_loc, "internal error. " + string(file) + ":" + to_string(line));
}
