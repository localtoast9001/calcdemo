/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file code_generator.cpp
 * Implementation of the code_generator class.
 */
#include "calcdemo.hpp"
#include <cmath>

using namespace std;
using namespace calc;
using namespace llvm;

code_generator::code_generator(
    logger log,
    library& lib,
    llvm::LLVMContext& context,
    llvm::Module& module,
    llvm::IRBuilder<>& builder,
    BasicBlock* fail_block = nullptr)
:
    _log(log),
    _lib(lib),
    _context(context),
    _module(module), 
    _builder(builder), 
    _fail_block(fail_block),
    _result(nullptr)
{
}

code_generator::code_generator(code_generator& parent)
: 
    _log(parent._log),
    _lib(parent._lib),
    _context(parent._context),
    _module(parent._module),
    _builder(parent._builder),
    _fail_block(parent._fail_block),
    _result(nullptr)
{
}

void code_generator::visit_add(add_expression& expr)
{
    Value* left_val = visit_child(*expr.left());
    Value* right_val = visit_child(*expr.right());
    if (!left_val || !right_val)
    {
        return;
    }

    value_type left_type = expr.left()->result_type();
    value_type right_type = expr.right()->result_type();

    switch (expr.op())
    {
        case add_operator::ADD_OPERATOR_ADD:
            {
                if (left_type == value_type_primitive::VALUE_TYPE_MATRIX)
                {
                    if (right_type == value_type_primitive::VALUE_TYPE_MATRIX)
                    {
                        generate_add_matrix_matrix(left_val, right_val);
                    }
                    else
                    {
                        generate_add_matrix_scalar(left_val, right_val);
                    }
                }
                else
                {
                    if (right_type == value_type_primitive::VALUE_TYPE_MATRIX)
                    {
                        generate_add_scalar_matrix(left_val, right_val);
                    }
                    else
                    {
                        generate_add_scalar_scalar(left_val, right_val);
                    }
                }
            } break;
        case add_operator::ADD_OPERATOR_SUB:
            {
                if (left_type == value_type_primitive::VALUE_TYPE_MATRIX)
                {
                    if (right_type == value_type_primitive::VALUE_TYPE_MATRIX)
                    {
                        generate_sub_matrix_matrix(left_val, right_val);
                    }
                    else
                    {
                        generate_sub_matrix_scalar(left_val, right_val);
                    }
                }
                else
                {
                    if (right_type == value_type_primitive::VALUE_TYPE_MATRIX)
                    {
                        generate_sub_scalar_matrix(left_val, right_val);
                    }
                    else
                    {
                        generate_sub_scalar_scalar(left_val, right_val);
                    }
                }
            } break;
    }
}

void code_generator::visit_mul(mul_expression& expr)
{
    auto left_val = visit_child(*expr.left());
    auto right_val = visit_child(*expr.right());
    if (!left_val || !right_val)
    {
        return;
    }

    value_type left_type = expr.left()->result_type();
    value_type right_type = expr.right()->result_type();

    switch (expr.op())
    {
        case mul_operator::MUL_OPERATOR_DIV:
            {
                if (left_type == value_type_primitive::VALUE_TYPE_MATRIX)
                {
                    generate_div_matrix_scalar(left_val, right_val);
                }
                else
                {
                    generate_div_scalar_scalar(left_val, right_val);
                }
            } break;
        case mul_operator::MUL_OPERATOR_MOD:
            // TODO.
            break;
        case mul_operator::MUL_OPERATOR_MUL:
            {
                if (left_type == value_type_primitive::VALUE_TYPE_MATRIX)
                {
                    if (right_type == value_type_primitive::VALUE_TYPE_MATRIX)
                    {
                        generate_mul_matrix_matrix(left_val, right_val);
                    }
                    else
                    {
                        generate_mul_matrix_scalar(left_val, right_val);
                    }
                }
                else
                {
                    if (right_type == value_type_primitive::VALUE_TYPE_MATRIX)
                    {
                        generate_mul_scalar_matrix(left_val, right_val);
                    }
                    else
                    {
                        generate_mul_scalar_scalar(left_val, right_val);
                    }
                }
            } break;
    }
}

void code_generator::visit_unary(unary_expression& expr)
{
    auto operand_val = visit_child(*expr.operand());
    if (!operand_val)
    {
        return;
    }

    switch (expr.op())
    {
        case unary_operator::UNARY_OPERATOR_NEG:
            {
                if (expr.operand()->result_type() == value_type_primitive::VALUE_TYPE_MATRIX)
                {
                    Function* neg_fn = _module.getFunction("MATRIX_neg");
                    _result = _builder.CreateCall(neg_fn, { operand_val }, "negtmp");
                    free_matrix(operand_val);
                }
                else
                {
                    _result = _builder.CreateFNeg(operand_val, "negtmp");
                }
            } break;
        case unary_operator::UNARY_OPERATOR_NOT:
            {
                if (expr.operand()->result_type() == value_type_primitive::VALUE_TYPE_SCALAR)
                {
                    Value* cmp_ne = _builder.CreateFCmpONE(
                        operand_val,
                        ConstantFP::getZero(Type::getDoubleTy(_context)),
                        "cmpnetemp");
                    operand_val = cmp_ne;
                }

                _result = _builder.CreateNot(operand_val, "nottmp");
            } break;
        case unary_operator::UNARY_OPERATOR_PLUS:
            _result = operand_val;
            break;
    }
}

void code_generator::visit_call(call_expression& expr)
{
    auto fn_info = _lib.find(expr.function_name());
    if (!fn_info)
    {
        _log(expr.start().location(), "error: undefined function '" + expr.function_name() + "'.");
        return;
    }

    Function* fn = _module.getFunction(fn_info->extern_symbol());
    if (!fn)
    {
        _log(expr.start().location(), "error: internal error. Function not mapped.");
        return;
    }

    vector<Value*> args;
    list<Value*> cleanup;
    for (auto& arg : expr.args())
    {
        auto arg_val = visit_child(*arg);
        if (!arg_val)
        {
            return;
        }

        if (arg->result_type() == value_type_primitive::VALUE_TYPE_MATRIX)
        {
            cleanup.push_back(arg_val);
        }

        args.push_back(arg_val);
    }

    _result = _builder.CreateCall(fn, args, "calltmp");

    // delete matrix arguments.
    for (auto& m : cleanup)
    {
        free_matrix(m);
    }

    // generate error handling if the function can fail.
    if (fn_info->can_fail())
    {
        break_on_fail();
    }
}

void code_generator::visit_literal(literal_expression& expr)
{
    _result = ConstantFP::get(_context, APFloat(expr.value()));
}

void code_generator::visit_index(index_expression& expr)
{
    Value* m = visit_child(*expr.matrix());
    if (!m)
    {
        return;
    }

    const auto& indices = const_cast<const index_expression&>(expr).indices();
    auto it = indices.begin();
    if (it == indices.end())
    {
        _log(expr.start().location(), "Internal error. There should be at least one index.");
        return; // internal error. Should have been caught in syntax analysis.
    }
    
    Value* row_index_value = visit_child(*it->get());
    if (!row_index_value)
    {
        return;
    }

    ++it;
    if (it != indices.end())
    {
        Value* col_index_value = visit_child(*it->get());
        if (!col_index_value)
        {
            return;
        }

        Type* int_type = Type::getInt32Ty(_context);

        Value* row_index_int = _builder.CreateFPToUI(
            row_index_value, 
            int_type,
            "rowtmp");

        Value* col_index_int = _builder.CreateFPToUI(
            col_index_value,
            int_type,
            "coltmp");

        Function* get_fn = _module.getFunction("MATRIX_get");
        if (!get_fn)
        {
            return; // internal error.
        }

        _result = _builder.CreateCall(
            get_fn,
            {
                m,
                row_index_int,
                col_index_int
            },
            "gettmp");
    }
    else
    {
        // This function is exposed, so it takes a double for the row.
        Function* row_fn = _module.getFunction("MATRIX_row");
        if (!row_fn)
        {
            return; // internal error.
        }

        _result = _builder.CreateCall(row_fn, { m, row_index_value }, "rowtmp");
    }

    free_matrix(m);
    break_on_fail();
}

void code_generator::visit_matrix(matrix_expression& expr)
{
    const auto& rows = const_cast<const matrix_expression&>(expr).rows();
    Value* row_count = ConstantInt::get(_context, APInt(32, rows.size()));
    const auto& row0 = *rows.begin();
    Value* col_count = ConstantInt::get(_context, APInt(32, row0.size()));
    Function* alloc_fn = _module.getFunction("MATRIX_alloc");
    Function* set_fn = _module.getFunction("MATRIX_set");

    Value* new_mat = _builder.CreateCall(
        alloc_fn,
        {
            row_count,
            col_count
        },
        "newtmp");

    unsigned row_index = 0;
    for (const auto& r : rows)
    {
        unsigned col_index = 0;
        for (const auto& e : r)
        {
            auto v = visit_child(*e);
            if (!v)
            {
                return;
            }

            _builder.CreateCall(
                set_fn,
                {
                    new_mat,
                    ConstantInt::get(_context, APInt(32, row_index)),
                    ConstantInt::get(_context, APInt(32, col_index)),
                    v
                });

            col_index++;
        }

        row_index++;
    }

    _result = new_mat;
}

void code_generator::visit_var(var_expression& expr)
{
    double value = 0;
    if (!_lib.find(expr.identifier(), value))
    {
        _log(expr.start().location(), "error: unknown constant '" + expr.identifier() + "'.");
        return;
    }

    _result = ConstantFP::get(_context, APFloat(value));
}

void code_generator::visit_pow(pow_expression& expr)
{
    auto base_val = visit_child(*expr.base());
    auto exp_val = visit_child(*expr.exponent());
    if (!base_val || !exp_val)
    {
        return;
    }

    vector<Value*> args = { base_val, exp_val };
    Function* fn = _module.getFunction("pow");
    if (!fn)
    {
        return;
    }

    _result = _builder.CreateCall(fn, args, "powtmp");
}

void code_generator::visit_inv(inv_expression& expr)
{
    if (expr.operand()->result_type() == value_type_primitive::VALUE_TYPE_MATRIX)
    {
        Function* inv_fn = _module.getFunction("MATRIX_inv");
        auto op_val = visit_child(*expr.operand());
        if (!op_val)
        {
            return;
        }

        _result = _builder.CreateCall(inv_fn, { op_val }, "invtmp");
        free_matrix(op_val);
        break_on_fail();
    }
    else
    {
        auto one = ConstantFP::get(_context, APFloat(1.0));
        auto op_result = visit_child(*expr.operand());
        if(!op_result)
        {
            return;
        }

        _result = _builder.CreateFDiv(one, op_result, "invtmp");
    }
}

void code_generator::visit_transpose(transpose_expression& expr)
{
    Value* op_val = visit_child(*expr.operand());
    if (!op_val)
    {
        return;
    }

    Function* transpose_fn = _module.getFunction("MATRIX_transpose");
    _result = _builder.CreateCall(transpose_fn, { op_val }, "transtmp");
    free_matrix(op_val);
}

void code_generator::visit_or(or_expression& expr)
{
    Function* cur_fn = _builder.GetInsertBlock()->getParent();
    auto& left = *expr.left();
    Value* left_val = visit_child(left);
    if (!left_val)
    {
        return;
    }

    if (left.result_type() == value_type_primitive::VALUE_TYPE_SCALAR)
    {
        Value* cmp_ne = _builder.CreateFCmpONE(
            left_val,
            ConstantFP::getZero(Type::getDoubleTy(_context)), 
            "leftnezero");
        left_val = cmp_ne;
    }

    BasicBlock* or_right_block = BasicBlock::Create(_context, "or_right_block", cur_fn);
    BasicBlock* or_end_block = BasicBlock::Create(_context, "or_end_block", cur_fn);
    BasicBlock* or_start_block = _builder.GetInsertBlock();
    _builder.CreateCondBr(left_val, or_end_block, or_right_block);

    _builder.SetInsertPoint(or_right_block);
    auto& right = *expr.right();
    Value* right_val = visit_child(right);
    if (!right_val)
    {
        return;
    }

    if (right.result_type() == value_type_primitive::VALUE_TYPE_SCALAR)
    {
        Value* cmp_ne = _builder.CreateFCmpONE(
            right_val,
            ConstantFP::getZero(Type::getDoubleTy(_context)),
            "rightnezero");
        right_val = cmp_ne;
    }

    _builder.CreateBr(or_end_block);
    _builder.SetInsertPoint(or_end_block);
    PHINode* phi = _builder.CreatePHI(Type::getInt1Ty(_context), 2, "or_end");
    phi->addIncoming(left_val, or_start_block);
    phi->addIncoming(right_val, or_right_block);
    _result = phi;
}

void code_generator::visit_and(and_expression& expr)
{
    Function* cur_fn = _builder.GetInsertBlock()->getParent();
    auto& left = *expr.left();
    Value* left_val = visit_child(left);
    if (!left_val)
    {
        return;
    }

    if (left.result_type() == value_type_primitive::VALUE_TYPE_SCALAR)
    {
        Value* cmp_ne = _builder.CreateFCmpONE(
            left_val,
            ConstantFP::getZero(Type::getDoubleTy(_context)), 
            "leftnezero");
        left_val = cmp_ne;
    }

    BasicBlock* and_right_block = BasicBlock::Create(_context, "and_right_block", cur_fn);
    BasicBlock* and_end_block = BasicBlock::Create(_context, "and_end_block", cur_fn);
    BasicBlock* and_start_block = _builder.GetInsertBlock();
    _builder.CreateCondBr(left_val, and_right_block, and_end_block);

    _builder.SetInsertPoint(and_right_block);
    auto& right = *expr.right();
    Value* right_val = visit_child(right);
    if (!right_val)
    {
        return;
    }

    if (right.result_type() == value_type_primitive::VALUE_TYPE_SCALAR)
    {
        Value* cmp_ne = _builder.CreateFCmpONE(
            right_val,
            ConstantFP::getZero(Type::getDoubleTy(_context)),
            "rightnezero");
        right_val = cmp_ne;
    }

    _builder.CreateBr(and_end_block);
    _builder.SetInsertPoint(and_end_block);
    PHINode* phi = _builder.CreatePHI(Type::getInt1Ty(_context), 2, "or_end");
    phi->addIncoming(left_val, and_start_block);
    phi->addIncoming(right_val, and_right_block);
    _result = phi;
}

void code_generator::visit_cmp(cmp_expression& expr)
{
    Value* left_val = visit_child(*expr.left());
    if (!left_val)
    {
        return;
    }

    Value* right_val = visit_child(*expr.right());
    if (!right_val)
    {
        return;
    }

    switch (expr.op())
    {
        case cmp_operator::CMP_OPERATOR_EQ:
            _result = _builder.CreateFCmpOEQ(left_val, right_val, "eqtmp");
            break;
        case cmp_operator::CMP_OPERATOR_GE:
            _result = _builder.CreateFCmpOGE(left_val, right_val, "getmp");
            break;
        case cmp_operator::CMP_OPERATOR_GT:
            _result = _builder.CreateFCmpOGT(left_val, right_val, "gttmp");
            break;
        case cmp_operator::CMP_OPERATOR_LE:
            _result = _builder.CreateFCmpOLE(left_val, right_val, "letmp");
            break;
        case cmp_operator::CMP_OPERATOR_LT:
            _result = _builder.CreateFCmpOLT(left_val, right_val, "lttmp");
            break;
        case cmp_operator::CMP_OPERATOR_NE:
            _result = _builder.CreateFCmpONE(left_val, right_val, "netmp");
    }
}

void code_generator::visit_range(range_expression& expr)
{

}

void code_generator::visit_if(if_expression& expr)
{
    Function* cur_fn = _builder.GetInsertBlock()->getParent();

    auto& condition = *expr.condition();
    Value* cond_val = visit_child(condition);
    if (!cond_val)
    {
        return;
    }

    if (condition.result_type() == value_type_primitive::VALUE_TYPE_SCALAR)
    {
        Value* ne_zero = _builder.CreateFCmpONE(
            cond_val, 
            ConstantFP::get(_context, APFloat(0.0)), 
            "nezerotmp");
        cond_val = ne_zero;
    }

    BasicBlock* then_block = BasicBlock::Create(_context, "then", cur_fn);
    BasicBlock* else_block = BasicBlock::Create(_context, "else", cur_fn);
    BasicBlock* end_block = BasicBlock::Create(_context, "endif", cur_fn);
    _builder.CreateCondBr(cond_val, then_block, else_block);

    _builder.SetInsertPoint(then_block);
    auto& then = *expr.then();
    Value* then_val = visit_child(then);
    if (!then_val)
    {
        return;
    }

    _builder.CreateBr(end_block);

    _builder.SetInsertPoint(else_block);
    auto& else_branch = *expr.else_branch();
    Value* else_val = visit_child(else_branch);
    if (!else_val)
    {
        return;
    }

    _builder.CreateBr(end_block);
    _builder.SetInsertPoint(end_block);
    PHINode* phi = _builder.CreatePHI(convert(expr.result_type()), 2, "iftmp");
    phi->addIncoming(then_val, then_block);
    phi->addIncoming(else_val, else_block);
    _result = phi;
}

void code_generator::visit_function(function_expression& expr)
{

}

void code_generator::visit_block(block_expression& expr)
{

}

void code_generator::free_matrix(Value* m)
{
    Function* free_fn = _module.getFunction("MATRIX_free");
    _builder.CreateCall(free_fn, { m });
}

void code_generator::break_on_fail()
{
    Function* err_fn = _module.getFunction("CALC_failed");
    Function* cur_fn = _builder.GetInsertBlock()->getParent();

    Value* failed_int = _builder.CreateCall(err_fn, {}, "failedtmp");
    Value* failed_bool = _builder.CreateICmpNE(
        failed_int,
        ConstantInt::get(Type::getInt32Ty(_context), APInt(32, 0)), 
        "failedcmp");

    BasicBlock* next_block = BasicBlock::Create(
        _context, 
        "next", 
        cur_fn);
    _builder.CreateCondBr(failed_bool, _fail_block, next_block);

    _builder.SetInsertPoint(next_block);
}

Type* code_generator::convert(value_type source)
{
    switch (source.primitive())
    {
        case value_type_primitive::VALUE_TYPE_MATRIX:
            return PointerType::get(_context, 0);
        case value_type_primitive::VALUE_TYPE_SCALAR:
            return Type::getDoubleTy(_context);
        case value_type_primitive::VALUE_TYPE_BOOL:
            return Type::getInt1Ty(_context);
        default:
            return PointerType::get(_context, 0);
    }
}

FunctionType* code_generator::convert(const function_type& source)
{
    vector<Type*> args;
    for (auto source_arg : source.arg_types())
    {
        args.push_back(convert(source_arg));
    }

    return FunctionType::get(convert(source.return_type()), args, false);
}

StructType* code_generator::create_matrix_type()
{
    auto matrix_type = StructType::create(_context, "MATRIX");
    matrix_type->setBody(
        {
            Type::getInt32Ty(_context),
            Type::getInt32Ty(_context),
            ArrayType::get(Type::getDoubleTy(_context), 0)
        },
        false);
    return matrix_type;
}

void code_generator::declare_externs()
{
    auto matrix_type = create_matrix_type();
    declare_error_helpers();
    declare_matrix_helpers();
    for (auto it = _lib.functions().begin(); it != _lib.functions().end(); it++)
    {
        // register based on the external symbol, not the name used by the expressions.
        auto& fn_info = *it->second;
        auto fn_type = convert(fn_info.signature());
        Function::Create(
            fn_type, 
            Function::ExternalLinkage,
            fn_info.extern_symbol(),
            &_module);
    }
}

Value* code_generator::visit_child(expression& expr)
{
    code_generator child_gen(*this);
    child_gen.visit(expr);
    return child_gen.result();
}

void code_generator::declare_error_helpers()
{
    auto failed_fn_type = FunctionType::get(
        Type::getInt32Ty(_context),
        {},
        false);
    Function::Create(
        failed_fn_type,
        Function::ExternalLinkage,
        "CALC_failed",
        &_module);
}

void code_generator::declare_matrix_helpers()
{
    // function to allocate matrix.
    auto mat_ptr_type = convert(value_type_primitive::VALUE_TYPE_MATRIX);
    auto int_type = Type::getInt32Ty(_context);
    auto double_type = Type::getDoubleTy(_context);
    auto alloc_fn_type = FunctionType::get(
        mat_ptr_type,
        {
            int_type,
            int_type
        },
        false);
    Function::Create(
        alloc_fn_type,
        Function::ExternalLinkage,
        "MATRIX_alloc",
        &_module);

    // function to set values in the matrix.
    auto set_fn_type = FunctionType::get(
        Type::getVoidTy(_context),
        {
            mat_ptr_type,
            int_type,
            int_type,
            double_type
        },
        false);
    Function::Create(
        set_fn_type,
        Function::ExternalLinkage,
        "MATRIX_set",
        &_module);

    // function to free a matrix.
    auto free_fn_type = FunctionType::get(
        Type::getVoidTy(_context),
        {
            mat_ptr_type
        },
        false);
    Function::Create(
        free_fn_type,
        Function::ExternalLinkage,
        "MATRIX_free",
        &_module);

    // function to get the negative of a matrix.
    auto neg_fn_type = FunctionType::get(
        mat_ptr_type,
        {
            mat_ptr_type
        },
        false);
    Function::Create(
        neg_fn_type,
        Function::ExternalLinkage,
        "MATRIX_neg",
        &_module);
    
    auto bin_fn_type = FunctionType::get(
        mat_ptr_type,
        vector(2, mat_ptr_type),
        false);

    // functions for add, sub, mul of 2 matrices.
    Function::Create(
        bin_fn_type,
        Function::ExternalLinkage,
        "MATRIX_add",
        &_module);
    Function::Create(
        bin_fn_type,
        Function::ExternalLinkage,
        "MATRIX_sub",
        &_module);
    Function::Create(
        bin_fn_type,
        Function::ExternalLinkage,
        "MATRIX_mul",
        &_module);
    
    auto bin_m_s_type = FunctionType::get(
        mat_ptr_type,
        {
            mat_ptr_type,
            double_type,
        },
        false);
    auto bin_s_m_type = FunctionType::get(
        mat_ptr_type,
        {
            double_type,
            mat_ptr_type,
        },
        false);
    
    // Functions for operators add, sub, mul, div, that work with a matrix and a scalar.
    Function::Create(
        bin_m_s_type,
        Function::ExternalLinkage,
        "MATRIX_adds",
        &_module);
    Function::Create(
        bin_m_s_type,
        Function::ExternalLinkage,
        "MATRIX_muls",
        &_module);
    Function::Create(
        bin_m_s_type,
        Function::ExternalLinkage,
        "MATRIX_subs",
        &_module);
    Function::Create(
        bin_m_s_type,
        Function::ExternalLinkage,
        "MATRIX_divs",
        &_module);
    Function::Create(
        bin_s_m_type,
        Function::ExternalLinkage,
        "MATRIX_ssub",
        &_module);
}

void code_generator::generate_add_scalar_scalar(Value* left, Value* right)
{
    _result = _builder.CreateFAdd(left, right, "addtmp");
}

void code_generator::generate_add_scalar_matrix(Value* left, Value* right)
{
    generate_add_matrix_scalar(right, left); // flip operands.
}

void code_generator::generate_add_matrix_scalar(Value* left, Value* right)
{
    Function* add_fn = _module.getFunction("MATRIX_adds");
    if (!add_fn)
    {
        return; // internal error.
    }

    _result = _builder.CreateCall(add_fn, { left, right }, "addstmp");
    free_matrix(left);
}

void code_generator::generate_add_matrix_matrix(Value* left, Value* right)
{
    Function* add_fn = _module.getFunction("MATRIX_add");
    if (!add_fn)
    {
        return; // internal error.
    }

    _result = _builder.CreateCall(add_fn, { left, right }, "addtmp");
    free_matrix(left);
    free_matrix(right);
    break_on_fail();
}

void code_generator::generate_sub_scalar_scalar(Value* left, Value* right)
{
    _result = _builder.CreateFSub(left, right, "subtmp");
}

void code_generator::generate_sub_scalar_matrix(Value* left, Value* right)
{
    Function* sub_fn = _module.getFunction("MATRIX_ssub");
    _result = _builder.CreateCall(sub_fn, { left, right }, "subtmp");
    free_matrix(right);
}

void code_generator::generate_sub_matrix_scalar(Value* left, Value* right)
{
    Function* sub_fn = _module.getFunction("MATRIX_subs");
    _result = _builder.CreateCall(sub_fn, { left, right }, "subtmp");
    free_matrix(left);
}

void code_generator::generate_sub_matrix_matrix(Value* left, Value* right)
{
    Function* sub_fn = _module.getFunction("MATRIX_sub");
    _result = _builder.CreateCall(sub_fn, { left, right }, "subtmp");
    free_matrix(left);
    free_matrix(right);
    break_on_fail();
}

void code_generator::generate_mul_scalar_scalar(Value* left, Value* right)
{
    _result = _builder.CreateFMul(left, right, "multmp");
}

void code_generator::generate_mul_scalar_matrix(Value* left, Value* right)
{
    generate_mul_matrix_scalar(right, left);
}

void code_generator::generate_mul_matrix_scalar(Value* left, Value* right)
{
    Function* mul_fn = _module.getFunction("MATRIX_muls");
    _result = _builder.CreateCall(mul_fn, { left, right }, "multmp");
    free_matrix(left);
}

void code_generator::generate_mul_matrix_matrix(Value* left, Value* right)
{
    Function* mul_fn = _module.getFunction("MATRIX_mul");
    _result = _builder.CreateCall(mul_fn, { left, right }, "multmp");
    free_matrix(left);
    free_matrix(right);
    break_on_fail();
}

void code_generator::generate_div_scalar_scalar(Value* left, Value* right)
{
    _result = _builder.CreateFDiv(left, right, "divtmp");
}

void code_generator::generate_div_matrix_scalar(Value* left, Value* right)
{
    Function* div_fn = _module.getFunction("MATRIX_divs");
    _result = _builder.CreateCall(div_fn, { left, right }, "divtmp");
    free_matrix(left);
    break_on_fail();
}

