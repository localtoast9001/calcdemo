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

code_generator::code_generator(code_generator& parent)
: 
    _ctx(parent._ctx),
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
                    Function* neg_fn = _ctx.get_matrix_neg();
                    _result = _ctx.builder().CreateCall(neg_fn, { operand_val }, "negtmp");
                    free_matrix(operand_val);
                }
                else
                {
                    _result = _ctx.builder().CreateFNeg(operand_val, "negtmp");
                }
            } break;
        case unary_operator::UNARY_OPERATOR_NOT:
            {
                if (expr.operand()->result_type() == value_type_primitive::VALUE_TYPE_SCALAR)
                {
                    Value* cmp_ne = _ctx.builder().CreateFCmpONE(
                        operand_val,
                        _ctx.get_zero(),
                        "cmpnetemp");
                    operand_val = cmp_ne;
                }

                _result = _ctx.builder().CreateNot(operand_val, "nottmp");
            } break;
        case unary_operator::UNARY_OPERATOR_PLUS:
            _result = operand_val;
            break;
    }
}

void code_generator::visit_call(call_expression& expr)
{
    auto& sym = expr.sym_ref();

    vector<Value*> args;
    list<Value*> mat_cleanup;
    list<Value*> del_cleanup;
    for (auto& arg : expr.args())
    {
        auto arg_val = visit_child(*arg);
        if (!arg_val)
        {
            return;
        }

        auto& rt = arg->result_type();
        if (rt == value_type_primitive::VALUE_TYPE_MATRIX)
        {
            mat_cleanup.push_back(arg_val);
        }
        else if (rt == value_type_primitive::VALUE_TYPE_DELEGATE)
        {
            del_cleanup.push_back(arg_val);
        }

        args.push_back(arg_val);
    }

    if (sym.data_type() == VALUE_TYPE_PURE_FUNCTION)
    {
        Function* fn = _ctx.mod().getFunction(sym.name());
        if (!fn)
        {
            _ctx.LOG_INTERNAL_ERROR(expr.start().location());
            return;
        }

        _result = _ctx.builder().CreateCall(fn, args, "calltmp");
    }
    else
    {
        // delegate dispatch.
        Value* ptr = nullptr;
        Value* delegate_obj_ptr = nullptr;
        auto ptr_type = PointerType::get(_ctx.context(), 0);
        switch(sym.type())
        {
            case SYMBOL_TYPE_PARAM:
                delegate_obj_ptr = _ctx.find_named_value(sym.name());
                break;
            case SYMBOL_TYPE_LOCAL:
                ptr = _ctx.find_named_value(sym.name());
                trace_ptr(ptr);
                delegate_obj_ptr = _ctx.builder().CreateLoad(ptr_type, ptr, "delegateobj");
                break;
            case SYMBOL_TYPE_GLOBAL:
                ptr = _ctx.mod().getGlobalVariable(sym.name(), true);
                trace_ptr(ptr);
                delegate_obj_ptr = _ctx.builder().CreateLoad(ptr_type, ptr, "delegateobj");
                break;
            case SYMBOL_TYPE_CAPTURE_MEMBER:
            {
                auto cur_fn = _ctx.builder().GetInsertBlock()->getParent();
                ptr = delegate_ref_delegate(cur_fn->getArg(0), sym.capture_index());
                trace_ptr(ptr);
                delegate_obj_ptr = _ctx.builder().CreateLoad(ptr_type, ptr, "delegateobj");
            } break;
            default:
                break;
        }

        if (!delegate_obj_ptr)
        {
            _ctx.LOG_INTERNAL_ERROR(expr.start().location());
            return;
        }

        trace_ptr(delegate_obj_ptr);
        auto vtbl_ptr = _ctx.builder().CreateLoad(ptr_type, delegate_obj_ptr, "vtbl");
        trace_ptr(vtbl_ptr);
        auto method_slot = _ctx.builder().CreateGEP(
            _ctx.get_delegate_vtbl_type(), 
            vtbl_ptr, 
            {
                ConstantInt::getIntegerValue(_ctx.get_size_t_type(), APInt(32, 0)), // if everything was an array index.
                ConstantInt::getIntegerValue(_ctx.get_size_t_type(), APInt(32, 1)) // field index.
            }, 
            "invoke_slot");
        trace_ptr(method_slot);
        auto fn_type = _ctx.convert(sym.data_type().fn_type(), true);
        auto method_ptr = _ctx.builder().CreateLoad(ptr_type, method_slot, "invoke");
        trace_ptr(method_ptr);
        args.insert(args.begin(), delegate_obj_ptr);
        _result = _ctx.builder().CreateCall(fn_type, method_ptr, args, "calltmp");
    }

    // delete matrix arguments.
    for (auto& m : mat_cleanup)
    {
        free_matrix(m);
    }

    // delegate delegate arguments.
    for (auto& d : del_cleanup)
    {
        free_delegate(d);
    }

    // generate error handling if the function can fail.
    auto fn_info = expr.info();
    if (!fn_info || fn_info->can_fail())
    {
        break_on_fail();
    }
}

void code_generator::visit_literal(literal_expression& expr)
{
    _result = ConstantFP::get(_ctx.context(), APFloat(expr.value()));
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
        _ctx.LOG_INTERNAL_ERROR(expr.start().location());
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

        Type* int_type = Type::getInt32Ty(_ctx.context());

        Value* row_index_int = _ctx.builder().CreateFPToUI(
            row_index_value, 
            int_type,
            "rowtmp");

        Value* col_index_int = _ctx.builder().CreateFPToUI(
            col_index_value,
            int_type,
            "coltmp");

        Function* get_fn = _ctx.get_matrix_get();
        if (!get_fn)
        {
            _ctx.LOG_INTERNAL_ERROR(expr.start().location());
            return; // internal error.
        }

        _result = _ctx.builder().CreateCall(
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
        Function* row_fn = _ctx.mod().getFunction("MATRIX_row");
        if (!row_fn)
        {
            _ctx.LOG_INTERNAL_ERROR(expr.start().location());
            return; // internal error.
        }

        _result = _ctx.builder().CreateCall(row_fn, { m, row_index_value }, "rowtmp");
    }

    free_matrix(m);
    break_on_fail();
}

Value* code_generator::alloc_matrix(int32_t rows, int32_t cols)
{
    Value* row_count = ConstantInt::get(_ctx.context(), APInt(32, rows));
    Value* col_count = ConstantInt::get(_ctx.context(), APInt(32, cols));
    Function* alloc_fn = _ctx.get_matrix_alloc();
    return _ctx.builder().CreateCall(
        alloc_fn,
        {
            row_count,
            col_count
        },
        "newtmp");
}

void code_generator::set_matrix(llvm::Value* m, int32_t row_index, int32_t col_index, llvm::Value* v)
{
    Function* set_fn = _ctx.get_matrix_set();
    _ctx.builder().CreateCall(
        set_fn,
        {
            m,
            ConstantInt::get(_ctx.context(), APInt(32, row_index)),
            ConstantInt::get(_ctx.context(), APInt(32, col_index)),
            v
        });
}

void code_generator::visit_matrix(matrix_expression& expr)
{
    const auto& rows = const_cast<const matrix_expression&>(expr).rows();
    const auto& row0 = *rows.begin();

    Value* new_mat = alloc_matrix(rows.size(), row0.size());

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

            set_matrix(new_mat, row_index, col_index, v);

            col_index++;
        }

        row_index++;
    }

    _result = new_mat;
}

void code_generator::visit_var(var_expression& expr)
{
    auto& sym = expr.sym_ref();
    Value* v = nullptr;
    switch (sym.type())
    {
        case SYMBOL_TYPE_CONSTANT:
        {
            double value = 0;
            if (_ctx.lib().find(expr.identifier(), value))
            {
                _result = ConstantFP::get(_ctx.context(), APFloat(value));
                return;
            }

        } break;
        case SYMBOL_TYPE_GLOBAL:
        {
            auto gv = _ctx.mod().getGlobalVariable(sym.name(), true);
            if (!gv)
            {
                _ctx.LOG_INTERNAL_ERROR(expr.start().location());
                return;
            }

            v = _ctx.builder().CreateLoad(
                _ctx.convert(sym.data_type()),
                gv,
                sym.name());
        } break;
        case SYMBOL_TYPE_LOCAL:
        {
            auto pv = _ctx.find_named_value(sym.name());
            if (!pv)
            {
                _ctx.LOG_INTERNAL_ERROR(expr.start().location());
                return;
            }

            v = _ctx.builder().CreateLoad(
                _ctx.convert(sym.data_type()),
                pv,
                sym.name() + "load");
        } break;
        case SYMBOL_TYPE_PARAM:
        {
            v = _ctx.find_named_value(sym.name());
            if (!v)
            {
                _ctx.LOG_INTERNAL_ERROR(expr.start().location());
                return;
            }
        } break;
        case SYMBOL_TYPE_CAPTURE_MEMBER:
        {
            auto cur_fn = _ctx.builder().GetInsertBlock()->getParent();
            auto this_ptr = cur_fn->getArg(0);
            Value* member_ref = nullptr;
            switch (sym.data_type().primitive())
            {
                case VALUE_TYPE_SCALAR:
                    member_ref = delegate_ref_scalar(this_ptr, sym.capture_index());
                    v = _ctx.builder().CreateLoad(_ctx.get_double_type(), member_ref, sym.name());
                    break;
                case VALUE_TYPE_MATRIX:
                    member_ref = delegate_ref_matrix(this_ptr, sym.capture_index());
                    v = _ctx.builder().CreateLoad(_ctx.get_matrix_ptr_type(), member_ref, sym.name());
                    break;
                case VALUE_TYPE_DELEGATE:
                    member_ref = delegate_ref_delegate(this_ptr, sym.capture_index());
                    v = _ctx.builder().CreateLoad(_ctx.get_delegate_ptr_type(), member_ref, sym.name());
                    break;
                default:
                    _ctx.LOG_INTERNAL_ERROR(expr.start().location());
                    return;
            }
        } break;
        default:
            break;
    }

    if (!v)
    {
        _ctx.log()(expr.start().location(), "error: unknown variable '" + expr.identifier() + "'.");
        return;
    }

    if (sym.data_type().primitive() == VALUE_TYPE_MATRIX)
    {
        // copy the matrix. Whatever uses it will free the copy.
        _result = copy_matrix(v);
    }
    else
    {
        _result = v;
    }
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
    Function* fn = _ctx.mod().getFunction("pow");
    if (!fn)
    {
        return;
    }

    _result = _ctx.builder().CreateCall(fn, args, "powtmp");
}

void code_generator::visit_inv(inv_expression& expr)
{
    if (expr.operand()->result_type() == value_type_primitive::VALUE_TYPE_MATRIX)
    {
        Function* inv_fn = _ctx.get_matrix_inv();
        auto op_val = visit_child(*expr.operand());
        if (!op_val)
        {
            return;
        }

        _result = _ctx.builder().CreateCall(inv_fn, { op_val }, "invtmp");
        free_matrix(op_val);
        break_on_fail();
    }
    else
    {
        auto one = ConstantFP::get(_ctx.context(), APFloat(1.0));
        auto op_result = visit_child(*expr.operand());
        if(!op_result)
        {
            return;
        }

        _result = _ctx.builder().CreateFDiv(one, op_result, "invtmp");
    }
}

void code_generator::visit_transpose(transpose_expression& expr)
{
    Value* op_val = visit_child(*expr.operand());
    if (!op_val)
    {
        return;
    }

    Function* transpose_fn = _ctx.get_matrix_transpose();
    _result = _ctx.builder().CreateCall(transpose_fn, { op_val }, "transtmp");
    free_matrix(op_val);
}

void code_generator::visit_or(or_expression& expr)
{
    Function* cur_fn = _ctx.builder().GetInsertBlock()->getParent();
    auto& left = *expr.left();
    Value* left_val = visit_child(left);
    if (!left_val)
    {
        return;
    }

    if (left.result_type() == value_type_primitive::VALUE_TYPE_SCALAR)
    {
        Value* cmp_ne = _ctx.builder().CreateFCmpONE(
            left_val,
            _ctx.get_zero(), 
            "leftnezero");
        left_val = cmp_ne;
    }

    BasicBlock* or_right_block = BasicBlock::Create(_ctx.context(), "or_right_block", cur_fn);
    BasicBlock* or_end_block = BasicBlock::Create(_ctx.context(), "or_end_block", cur_fn);
    BasicBlock* or_start_block = _ctx.builder().GetInsertBlock();
    _ctx.builder().CreateCondBr(left_val, or_end_block, or_right_block);

    _ctx.builder().SetInsertPoint(or_right_block);
    auto& right = *expr.right();
    Value* right_val = visit_child(right);
    if (!right_val)
    {
        return;
    }

    if (right.result_type() == value_type_primitive::VALUE_TYPE_SCALAR)
    {
        Value* cmp_ne = _ctx.builder().CreateFCmpONE(
            right_val,
            _ctx.get_zero(),
            "rightnezero");
        right_val = cmp_ne;
    }

    _ctx.builder().CreateBr(or_end_block);
    _ctx.builder().SetInsertPoint(or_end_block);
    PHINode* phi = _ctx.builder().CreatePHI(_ctx.get_bool_type(), 2, "or_end");
    phi->addIncoming(left_val, or_start_block);
    phi->addIncoming(right_val, or_right_block);
    _result = phi;
}

void code_generator::visit_and(and_expression& expr)
{
    Function* cur_fn = _ctx.builder().GetInsertBlock()->getParent();
    auto& left = *expr.left();
    Value* left_val = visit_child(left);
    if (!left_val)
    {
        return;
    }

    if (left.result_type() == value_type_primitive::VALUE_TYPE_SCALAR)
    {
        Value* cmp_ne = _ctx.builder().CreateFCmpONE(
            left_val,
            _ctx.get_zero(), 
            "leftnezero");
        left_val = cmp_ne;
    }

    BasicBlock* and_right_block = BasicBlock::Create(_ctx.context(), "and_right_block", cur_fn);
    BasicBlock* and_end_block = BasicBlock::Create(_ctx.context(), "and_end_block", cur_fn);
    BasicBlock* and_start_block = _ctx.builder().GetInsertBlock();
    _ctx.builder().CreateCondBr(left_val, and_right_block, and_end_block);

    _ctx.builder().SetInsertPoint(and_right_block);
    auto& right = *expr.right();
    Value* right_val = visit_child(right);
    if (!right_val)
    {
        return;
    }

    if (right.result_type() == value_type_primitive::VALUE_TYPE_SCALAR)
    {
        Value* cmp_ne = _ctx.builder().CreateFCmpONE(
            right_val,
            _ctx.get_zero(),
            "rightnezero");
        right_val = cmp_ne;
    }

    _ctx.builder().CreateBr(and_end_block);
    _ctx.builder().SetInsertPoint(and_end_block);
    PHINode* phi = _ctx.builder().CreatePHI(_ctx.get_bool_type(), 2, "or_end");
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
            _result = _ctx.builder().CreateFCmpOEQ(left_val, right_val, "eqtmp");
            break;
        case cmp_operator::CMP_OPERATOR_GE:
            _result = _ctx.builder().CreateFCmpOGE(left_val, right_val, "getmp");
            break;
        case cmp_operator::CMP_OPERATOR_GT:
            _result = _ctx.builder().CreateFCmpOGT(left_val, right_val, "gttmp");
            break;
        case cmp_operator::CMP_OPERATOR_LE:
            _result = _ctx.builder().CreateFCmpOLE(left_val, right_val, "letmp");
            break;
        case cmp_operator::CMP_OPERATOR_LT:
            _result = _ctx.builder().CreateFCmpOLT(left_val, right_val, "lttmp");
            break;
        case cmp_operator::CMP_OPERATOR_NE:
            _result = _ctx.builder().CreateFCmpONE(left_val, right_val, "netmp");
    }
}

void code_generator::visit_range(range_expression& expr)
{
    auto mat_ptr = alloc_matrix(1, 2);
    auto from_val = visit_child(*expr.from());
    if (!from_val)
    {
        return;
    }

    auto to_val = visit_child(*expr.to());
    if (!to_val)
    {
        return;
    }

    set_matrix(mat_ptr, 0, 0, from_val);
    set_matrix(mat_ptr, 0, 1, to_val);
    _result = mat_ptr;
}

void code_generator::visit_if(if_expression& expr)
{
    Function* cur_fn = _ctx.builder().GetInsertBlock()->getParent();

    // NOTE: Attempt to insert the needed blocks ahead of time to make debugging easier.
    BasicBlock* then_block = BasicBlock::Create(_ctx.context(), "then", cur_fn);
    BasicBlock* else_block = BasicBlock::Create(_ctx.context(), "else", cur_fn);
    BasicBlock* end_block = BasicBlock::Create(_ctx.context(), "endif", cur_fn);

    auto& condition = *expr.condition();
    Value* cond_val = visit_child(condition);
    if (!cond_val)
    {
        return;
    }

    if (condition.result_type() == value_type_primitive::VALUE_TYPE_SCALAR)
    {
        Value* ne_zero = _ctx.builder().CreateFCmpONE(
            cond_val, 
            _ctx.get_zero(), 
            "nezerotmp");
        cond_val = ne_zero;
    }

    _ctx.builder().CreateCondBr(cond_val, then_block, else_block);

    _ctx.builder().SetInsertPoint(then_block);
    auto& then = *expr.then();
    Value* then_val = visit_child(then);
    if (!then_val)
    {
        return;
    }

    _ctx.builder().CreateBr(end_block);

    // NOTE: With nested branches, the end of the then block may be different than the starting then block.
    auto end_then_block = _ctx.builder().GetInsertBlock();

    _ctx.builder().SetInsertPoint(else_block);
    auto& else_branch = *expr.else_branch();
    Value* else_val = visit_child(else_branch);
    if (!else_val)
    {
        return;
    }

    _ctx.builder().CreateBr(end_block);
    auto end_else_block = _ctx.builder().GetInsertBlock();

    _ctx.builder().SetInsertPoint(end_block);
    PHINode* phi = _ctx.builder().CreatePHI(_ctx.convert(expr.result_type()), 2, "iftmp");
    phi->addIncoming(then_val, end_then_block);
    phi->addIncoming(else_val, end_else_block);
    _result = phi;
}

void code_generator::visit_function(function_expression& expr)
{
    function_builder* fnb = expr.fnb();
    if (!generate_function(fnb, expr.body()))
    {
        return;
    }

    Function* fn = _ctx.mod().getFunction(fnb->full_name());
    if (!fn)
    {
        // internal error.
        _ctx.LOG_INTERNAL_ERROR(expr.start().location());
        return;
    }

    // Create a destructor method.
    Function* dtor = generate_delegate_dtor(fnb);

    // Create the vtbl global.
    auto vtbl = generate_delegate_vtbl(fnb, fn, dtor);

    // create the delegate object.
    Function* new_fn = generate_delegate_new(fnb, vtbl);
    if (!new_fn)
    {
        _ctx.LOG_INTERNAL_ERROR(expr.start().location());
        return;
    }

    // NOTE: Not copying objects before passing them to the delegate new function. They will be copied internally. 
    // NOTE: arguments to the new function do not need to be freed after the call as a result.
    vector<Value*> args;
    for (auto& c : fnb->capture_sources())
    {
        switch (c.type())
        {
            case SYMBOL_TYPE_PARAM:
            {
                auto arg = _ctx.find_named_value(c.name());
                args.push_back(arg);
            } break;
            case SYMBOL_TYPE_LOCAL:
            {
                auto local_var = _ctx.find_named_value(c.name());
                auto v = _ctx.builder().CreateLoad(_ctx.convert(c.data_type()), local_var, c.name() + "value");
                args.push_back(v);
            } break;
            case SYMBOL_TYPE_CAPTURE_MEMBER:
            {
                auto current_fn = _ctx.builder().GetInsertBlock()->getParent();
                auto this_ptr = current_fn->getArg(0);
                Value* member_ref = nullptr;
                Value* member_val = nullptr;
                switch (c.data_type().primitive())
                {
                    case VALUE_TYPE_SCALAR:
                        member_ref = delegate_ref_scalar(this_ptr, c.capture_index());
                        member_val = _ctx.builder().CreateLoad(_ctx.get_double_type(), member_ref, c.name());
                        break;
                    case VALUE_TYPE_MATRIX:
                        member_ref = delegate_ref_matrix(this_ptr, c.capture_index());
                        member_val = _ctx.builder().CreateLoad(_ctx.get_matrix_ptr_type(), member_ref, c.name());
                        break;
                    case VALUE_TYPE_DELEGATE:
                        member_ref = delegate_ref_delegate(this_ptr, c.capture_index());
                        member_val = _ctx.builder().CreateLoad(_ctx.get_delegate_ptr_type(), member_ref, c.name());
                        break;
                    default:
                        _ctx.LOG_INTERNAL_ERROR(expr.start().location());
                        return;
                }

                args.push_back(member_val);
            } break;
            default:
                _ctx.LOG_INTERNAL_ERROR(expr.start().location());
                return;
        }
    }

    Value* delegate_ptr = _ctx.builder().CreateCall(
        new_fn, 
        args,
        "newdelegate");

    _result = delegate_ptr;
}

Function* code_generator::generate_delegate_dtor(function_builder* fnb)
{
    FunctionType* dtor_type = FunctionType::get(
        Type::getVoidTy(_ctx.context()),
        {
            PointerType::get(_ctx.context(), 0),
        }, 
        false);
    Function* dtor = Function::Create(
        dtor_type, 
        GlobalValue::InternalLinkage, 
        0, 
        fnb->full_name() + "$dtor", 
        &_ctx.mod());
    auto implicit_arg = dtor->getArg(0);
    implicit_arg->setName("this$");
    BasicBlock* entry = BasicBlock::Create(_ctx.context(), "entry", dtor);
    IRBuilder<> dtor_builder = IRBuilder<>(_ctx.context());
    dtor_builder.SetInsertPoint(entry);
    size_t index = 0;

    // create a child context and generator for the function body.
    code_generator_context dtor_ctx(
        _ctx.log(),
        _ctx.mb(),
        _ctx.lib(),
        _ctx.context(),
        _ctx.mod(),
        dtor_builder);
    code_generator dtor_gen(dtor_ctx);    
    for (auto& c : fnb->captures())
    {
        Value* ref = nullptr;
        Value* ptr = nullptr;
        switch (c.data_type().primitive())
        {
            case VALUE_TYPE_DELEGATE:
                ref = dtor_gen.delegate_ref_delegate(implicit_arg, index);
                ptr = dtor_builder.CreateLoad(_ctx.get_delegate_ptr_type(), ref, c.name());
                dtor_gen.free_delegate(ptr);
                break;
            case VALUE_TYPE_MATRIX:
                ref = dtor_gen.delegate_ref_matrix(implicit_arg, index);
                ptr = dtor_builder.CreateLoad(_ctx.get_matrix_ptr_type(), ref, c.name());
                dtor_gen.free_matrix(ptr);
                break;
            default:
                break; // no cleanup needed.
        }

        index++;
    }

    dtor_builder.CreateRetVoid();
    return dtor;
}

GlobalVariable* code_generator::generate_delegate_vtbl(
    function_builder* fnb, 
    llvm::Function* invoke, 
    llvm::Function* dtor)
{
    auto vtbl_type = _ctx.get_delegate_vtbl_type();
    auto vtbl_init = ConstantStruct::get(vtbl_type, { dtor, invoke });
    return new GlobalVariable(
        _ctx.mod(),
        vtbl_type, 
        true, 
        GlobalValue::InternalLinkage, 
        vtbl_init, 
        fnb->full_name() + "$vtbl");
}

/**
 * @brief Generates a function that allocates and initializes a delegate instance.
 * @param fnb function builder for the delegate.
 * @param vtbl global variable for the delegate vtbl.
 * @returns the function to allocate and initialize the delegate.
 */
Function* code_generator::generate_delegate_new(
    function_builder* fnb, 
    llvm::GlobalVariable* vtbl)
{
    vector<Type*> arg_types;
    for(auto& c: fnb->captures())
    {
        arg_types.push_back(_ctx.convert(c.data_type()));
    }

    FunctionType* fn_type = FunctionType::get(
        _ctx.get_delegate_ptr_type(),
        arg_types,
        false);
    Function* fn = Function::Create(
        fn_type,
        GlobalValue::InternalLinkage, 
        0, 
        fnb->full_name() + "$new", 
        &_ctx.mod());

    BasicBlock* entry = BasicBlock::Create(_ctx.context(), "entry", fn);
    IRBuilder<> fn_builder = IRBuilder<>(_ctx.context());
    fn_builder.SetInsertPoint(entry);

    // create a child context and generator for the function body.
    code_generator_context fn_ctx(
        _ctx.log(),
        _ctx.mb(),
        _ctx.lib(),
        _ctx.context(),
        _ctx.mod(),
        fn_builder);
    code_generator fn_gen(fn_ctx);

    // Invoke DELEGATE_alloc extern.
    Value* new_obj = fn_gen.alloc_delegate(vtbl, fnb->captures().size());
    
    // initialize the capture members.
    unsigned int arg_index = 0;
    for (auto& c : fnb->captures())
    {
        auto arg = fn->getArg(arg_index);
        arg->setName(c.name());

        Value* member_ptr = nullptr;
        switch (c.data_type().primitive())
        {
            case VALUE_TYPE_SCALAR:
            {
                member_ptr = fn_gen.delegate_ref_scalar(new_obj, arg_index);
                fn_builder.CreateStore(arg, member_ptr);
            } break;
            case VALUE_TYPE_MATRIX:
            {
                member_ptr = fn_gen.delegate_ref_matrix(new_obj, arg_index);
                auto mat_copy = fn_gen.copy_matrix(arg);
                fn_builder.CreateStore(mat_copy, member_ptr);
            } break;
            case VALUE_TYPE_DELEGATE:
            {
                member_ptr = fn_gen.delegate_ref_delegate(new_obj, arg_index);
                auto del_copy = fn_gen.copy_delegate(arg);
                fn_builder.CreateStore(del_copy, member_ptr);
            } break;
            default:
                return nullptr; // internal error.
        }

        arg_index++;
    }

    // return the new object from the function.
    fn_builder.CreateRet(new_obj);
    return fn;
}

void code_generator::visit_block(block_expression& expr)
{
    visit_block_body(expr.body());
}

void code_generator::free_matrix(Value* m)
{
    Function* free_fn = _ctx.get_matrix_free();
    _ctx.builder().CreateCall(free_fn, { m });
}

void code_generator::break_on_fail()
{
    Function* err_fn = _ctx.mod().getFunction("CALC_failed");
    Function* cur_fn = _ctx.builder().GetInsertBlock()->getParent();

    Value* failed_int = _ctx.builder().CreateCall(err_fn, {}, "failedtmp");
    Value* failed_bool = _ctx.builder().CreateICmpNE(
        failed_int,
        ConstantInt::get(Type::getInt32Ty(_ctx.context()), APInt(32, 0)), 
        "failedcmp");

    BasicBlock* next_block = BasicBlock::Create(
        _ctx.context(), 
        "next", 
        cur_fn);
    _ctx.builder().CreateCondBr(failed_bool, _ctx.fail_block(), next_block);

    _ctx.builder().SetInsertPoint(next_block);
}

void code_generator::declare_externs()
{
    auto matrix_type = _ctx.create_matrix_type();
    declare_error_helpers();
    for (auto it = _ctx.lib().functions().begin(); it != _ctx.lib().functions().end(); it++)
    {
        // register based on the external symbol, not the name used by the expressions.
        auto& fn_info = *it->second;
        auto fn_type = _ctx.convert(fn_info.signature());
        Function::Create(
            fn_type, 
            Function::ExternalLinkage,
            fn_info.extern_symbol(),
            &_ctx.mod());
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
        Type::getInt32Ty(_ctx.context()),
        {},
        false);
    Function::Create(
        failed_fn_type,
        Function::ExternalLinkage,
        "CALC_failed",
        &_ctx.mod());
}

void code_generator::generate_add_scalar_scalar(Value* left, Value* right)
{
    _result = _ctx.builder().CreateFAdd(left, right, "addtmp");
}

void code_generator::generate_add_scalar_matrix(Value* left, Value* right)
{
    generate_add_matrix_scalar(right, left); // flip operands.
}

void code_generator::generate_add_matrix_scalar(Value* left, Value* right)
{
    Function* add_fn = _ctx.get_matrix_adds();
    _result = _ctx.builder().CreateCall(add_fn, { left, right }, "addstmp");
    free_matrix(left);
}

void code_generator::generate_add_matrix_matrix(Value* left, Value* right)
{
    Function* add_fn = _ctx.get_matrix_add();
    _result = _ctx.builder().CreateCall(add_fn, { left, right }, "addtmp");
    free_matrix(left);
    free_matrix(right);
    break_on_fail();
}

void code_generator::generate_sub_scalar_scalar(Value* left, Value* right)
{
    _result = _ctx.builder().CreateFSub(left, right, "subtmp");
}

void code_generator::generate_sub_scalar_matrix(Value* left, Value* right)
{
    Function* sub_fn = _ctx.get_matrix_ssub();
    _result = _ctx.builder().CreateCall(sub_fn, { left, right }, "subtmp");
    free_matrix(right);
}

void code_generator::generate_sub_matrix_scalar(Value* left, Value* right)
{
    Function* sub_fn = _ctx.get_matrix_subs();
    _result = _ctx.builder().CreateCall(sub_fn, { left, right }, "subtmp");
    free_matrix(left);
}

void code_generator::generate_sub_matrix_matrix(Value* left, Value* right)
{
    Function* sub_fn = _ctx.get_matrix_sub();
    _result = _ctx.builder().CreateCall(sub_fn, { left, right }, "subtmp");
    free_matrix(left);
    free_matrix(right);
    break_on_fail();
}

void code_generator::generate_mul_scalar_scalar(Value* left, Value* right)
{
    _result = _ctx.builder().CreateFMul(left, right, "multmp");
}

void code_generator::generate_mul_scalar_matrix(Value* left, Value* right)
{
    generate_mul_matrix_scalar(right, left);
}

void code_generator::generate_mul_matrix_scalar(Value* left, Value* right)
{
    Function* mul_fn = _ctx.get_matrix_muls();
    _result = _ctx.builder().CreateCall(mul_fn, { left, right }, "multmp");
    free_matrix(left);
}

void code_generator::generate_mul_matrix_matrix(Value* left, Value* right)
{
    Function* mul_fn = _ctx.get_matrix_mul();
    _result = _ctx.builder().CreateCall(mul_fn, { left, right }, "multmp");
    free_matrix(left);
    free_matrix(right);
    break_on_fail();
}

void code_generator::generate_div_scalar_scalar(Value* left, Value* right)
{
    _result = _ctx.builder().CreateFDiv(left, right, "divtmp");
}

void code_generator::generate_div_matrix_scalar(Value* left, Value* right)
{
    Function* div_fn = _ctx.get_matrix_divs();
    _result = _ctx.builder().CreateCall(div_fn, { left, right }, "divtmp");
    free_matrix(left);
    break_on_fail();
}

void code_generator::visit_block_body(block_body& body)
{
    statement_generator st_gen(_ctx);
    for (auto st : body.statements())
    {
        st_gen.visit(*st);
    }

    _result = visit_child(*body.final());
}

void code_generator::generate_program(block_body& body)
{
    declare_externs();
    declare_module();
    visit_block_body(body);
}

void code_generator::declare_module()
{
    Module& mod = _ctx.mod();
    for (auto& sym : _ctx.mb().global_vars())
    {
        Type* gbl_var_type = _ctx.convert(sym.data_type());
        Constant* init_val = nullptr;
        switch (sym.data_type().primitive())
        {
            case VALUE_TYPE_SCALAR:
            {
                init_val = ConstantFP::getZero(gbl_var_type);
            } break;
            case VALUE_TYPE_BOOL:
            {
                init_val = ConstantInt::getFalse(gbl_var_type);
            } break;
            case VALUE_TYPE_MATRIX:
            {
                init_val = ConstantPointerNull::get(PointerType::get(_ctx.context(), 0));
            } break;
            default:
            {
                init_val = ConstantPointerNull::get(PointerType::get(_ctx.context(), 0));
            } break;
        }

        GlobalVariable* gbl_var = new GlobalVariable(
            _ctx.mod(),
            gbl_var_type,
            false,
            GlobalValue::InternalLinkage,
            init_val,
            sym.name());
    }

    for (auto fn : _ctx.mb().functions())
    {
        std::vector<value_type> p_types;
        for (auto p : fn->params())
        {
            p_types.push_back(p.data_type());
        }

        function_type fn_sig = function_type(fn->return_type(), p_types);

        FunctionType* fn_type = _ctx.convert(fn_sig, fn->delegate_invoke());
        Function* func = Function::Create(
            fn_type, 
            GlobalValue::InternalLinkage,
            fn->full_name(),
            &mod); 
        int src_index = 0;
        int tgt_index = 0;
        for (auto& arg : func->args())
        {
            if (fn->delegate_invoke() && tgt_index == 0)
            {
                arg.setName("this$");
            }
            else
            {
                auto& p = fn->params()[src_index];
                arg.setName(p.name());
                src_index++;
            }

            tgt_index++;
        }
    }
}

Value* code_generator::copy_matrix(Value* m)
{
    // copy the matrix. Whatever uses it will free the copy.
    Function* mat_copy_fn = _ctx.get_matrix_copy();
    return _ctx.builder().CreateCall(
        mat_copy_fn,
        { m },
        "matcopy");
}

Value* code_generator::alloc_delegate(Value* vtbl, size_t capture_count)
{
    auto fn = _ctx.get_delegate_alloc();
    return _ctx.builder().CreateCall(
        fn,
        {
            vtbl,
            ConstantInt::get(_ctx.get_size_t_type(), APInt(32, capture_count)),
        },
        "newobj");
}


void code_generator::free_delegate(Value* d)
{
    auto fn = _ctx.get_delegate_free();
    _ctx.builder().CreateCall(
        fn,
        {
            d,
        });
}

llvm::Value* code_generator::copy_delegate(llvm::Value* d)
{
    auto fn = _ctx.get_delegate_copy();
    return _ctx.builder().CreateCall(
        fn,
        {
            d,
        },
        "delcopy");
}

Value* code_generator::delegate_ref_scalar(Value* d, size_t index)
{
    auto fn = _ctx.get_delegate_ref_scalar();
    return _ctx.builder().CreateCall(
        fn,
        {
            d,
            ConstantInt::get(_ctx.get_size_t_type(), APInt(32, index)),
        },
        "refscalar");
}

Value* code_generator::delegate_ref_matrix(Value* d, size_t index)
{
    auto fn = _ctx.get_delegate_ref_matrix();
    return _ctx.builder().CreateCall(
        fn,
        {
            d,
            ConstantInt::get(_ctx.get_size_t_type(), APInt(32, index)),
        },
        "refmatrix");
}

Value* code_generator::delegate_ref_delegate(Value* d, size_t index)
{
    auto fn = _ctx.get_delegate_ref_delegate();
    return _ctx.builder().CreateCall(
        fn,
        {
            d,
            ConstantInt::get(_ctx.get_size_t_type(), APInt(32, index)),
        },
        "refdelegate");
}

void code_generator::statement_generator::visit_assign(assign_statement& s)
{
    auto& sym = s.symbol();
    code_generator value_gen(_ctx);
    value_gen.visit(*s.value());
    Value* value_result = value_gen.result();
    if (!value_result)
    {
        return;
    }

    switch (sym.type())
    {
        case SYMBOL_TYPE_GLOBAL:
        {
            GlobalVariable* gbl_var = _ctx.mod().getGlobalVariable(sym.name(), true);

            _ctx.builder().CreateStore(value_result, gbl_var);
        } break;
        case SYMBOL_TYPE_LOCAL:
        {
            auto inst = _ctx.builder().CreateAlloca(
                _ctx.convert(s.value()->result_type()),
                nullptr,
                sym.name());
            _ctx.add_named_value(sym.name(), inst);
            _ctx.builder().CreateStore(value_result, inst);
        } break;
        default:
            _ctx.log()(s.start().location(), "Not implemented.");
    }
}

void code_generator::statement_generator::visit_function(function_statement& s)
{
    auto sym = s.symbol();
    code_generator gen(_ctx);
    gen.generate_function(sym, s.body());
}

bool code_generator::generate_function(
    const function_builder* fnb, 
    expression* body)
{
    Function* func = _ctx.mod().getFunction(fnb->full_name());
    if (!func)
    {
        _ctx.LOG_INTERNAL_ERROR(body->start().location());
        return false;
    }

    BasicBlock* entry = BasicBlock::Create(_ctx.context(), "entry", func);

    BasicBlock* fail_block = fnb->can_fail() ?
         BasicBlock::Create(_ctx.context(), "fail") :
         nullptr;

    IRBuilder<> func_builder(_ctx.context());
    code_generator_context func_ctx(
        _ctx.log(),
        _ctx.mb(),
        _ctx.lib(),
        _ctx.context(),
        _ctx.mod(),
        func_builder,
        fail_block);
    func_builder.SetInsertPoint(entry);
    for (auto& arg : func->args())
    {
        func_ctx.add_named_value(string(arg.getName()), &arg);
    }

    code_generator body_gen(func_ctx);
    body_gen.visit(*body);
    auto result = body_gen.result();
    if (!result)
    {
        return false;
    }

    if (body->result_type() == value_type_primitive::VALUE_TYPE_BOOL)
    {
        result = func_builder.CreateUIToFP(result, _ctx.get_double_type(), "convert");
    }

    // free locals.
    for (auto& l : fnb->local_vars())
    {
        auto& vt = l.data_type();
        auto ptr = func_ctx.find_named_value(l.name());
        if (!ptr)
        {
            _ctx.LOG_INTERNAL_ERROR(body->start().location());
            return false;
        }

        if (vt == value_type_primitive::VALUE_TYPE_MATRIX)
        {
            auto val = func_builder.CreateLoad(_ctx.get_matrix_ptr_type(), ptr, l.name());
            body_gen.free_matrix(val);
        }
        else if (vt == value_type_primitive::VALUE_TYPE_DELEGATE)
        {
            auto val = func_builder.CreateLoad(_ctx.get_matrix_ptr_type(), ptr, l.name());
            body_gen.free_delegate(val);
        }
    }

    func_builder.CreateRet(result);

    if (fail_block)
    {
        // NOTE: locals are leaked because the memory may not be initialized yet.
        func->insert(func->end(), fail_block);
        func_builder.SetInsertPoint(fail_block);
        Value* err_result = nullptr;
        switch (fnb->return_type().primitive())
        {
            case VALUE_TYPE_SCALAR:
                err_result = _ctx.get_zero();
                break;
            default:
                err_result = _ctx.get_nullptr();
                break;
        }

        func_builder.CreateRet(err_result);
    }
    
    return true;
}

/* #define TRACE_PTR 1 */

void code_generator::trace_ptr(Value* ptr)
{
#ifdef TRACE_PTR
    auto fn = _ctx.get_trace_ptr();
    _ctx.builder().CreateCall(fn, { ptr });
#endif // TRACE_PTR
}

