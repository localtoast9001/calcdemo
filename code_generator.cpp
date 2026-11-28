/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file code_generator.cpp
 * Implementation of the code_generator class.
 */
#include "calcdemo.hpp"

using namespace std;
using namespace calc;
using namespace llvm;

const char* code_generator::UnaryExternFunctionNames[] =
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
};


code_generator::code_generator(
    llvm::LLVMContext& context,
    llvm::Module& module,
    llvm::IRBuilder<>& builder)
: _context(context), _module(module), _builder(builder)
{
}

code_generator::code_generator(code_generator& parent)
: _context(parent._context), _module(parent._module), _builder(parent._builder)
{
}

void code_generator::visit_add(const add_expression& expr)
{
    code_generator left_gen(*this);
    code_generator right_gen(*this);

    left_gen.visit(*expr.left());
    right_gen.visit(*expr.right());

    Value* left_val = left_gen.result();
    Value* right_val = right_gen.result();
    if (!left_val || !right_val)
    {
        return;
    }

    switch (expr.op())
    {
        case add_operator::ADD_OPERATOR_ADD:
            _result = _builder.CreateFAdd(left_val, right_val, "addtmp");
            break;
        case add_operator::ADD_OPERATOR_SUB:
            _result = _builder.CreateFSub(left_val, right_val, "subtmp");
            break;
    }
}

void code_generator::visit_mul(const mul_expression& expr)
{
    code_generator left_gen(*this);
    code_generator right_gen(*this);

    left_gen.visit(*expr.left());
    right_gen.visit(*expr.right());
    auto left_val = left_gen.result();
    auto right_val = right_gen.result();
    if (!left_val || !right_val)
    {
        return;
    }

    switch (expr.op())
    {
        case mul_operator::MUL_OPERATOR_DIV:
            _result = _builder.CreateFDiv(left_val, right_val, "divtmp");
            break;
        case mul_operator::MUL_OPERATOR_MOD:
            // TODO.
            break;
        case mul_operator::MUL_OPERATOR_MUL:
            _result = _builder.CreateFMul(left_val, right_val, "multmp");
            break;
    }
}

void code_generator::visit_unary(const unary_expression& expr)
{
    code_generator operand_gen(*this);
    operand_gen.visit(*expr.operand());
    auto operand_val = operand_gen.result();
    if (!operand_val)
    {
        return;
    }

    switch (expr.op())
    {
        case unary_operator::UNARY_OPERATOR_NEG:
            _result = _builder.CreateFNeg(operand_val, "negtmp");
            break;
        case unary_operator::UNARY_OPERATOR_PLUS:
            _result = operand_val;
            break;
    }
}

void code_generator::visit_call(const call_expression& expr)
{
    Function* fn = _module.getFunction(expr.function_name());
    if (!fn)
    {
        // TODO: error.
        return;
    }

    vector<Value*> args;
    for (auto& arg : expr.args())
    {
        code_generator arg_gen(*this);
        arg_gen.visit(*arg);
        auto arg_val = arg_gen.result();
        if (!arg_val)
        {
            return;
        }

        args.push_back(arg_val);
    }

    _result = _builder.CreateCall(fn, args, "calltmp");
}

void code_generator::visit_literal(const literal_expression& expr)
{
    _result = ConstantFP::get(_context, APFloat(expr.value()));
}

void code_generator::visit_index(const index_expression& expr)
{

}

void code_generator::visit_matrix(const matrix_expression& expr)
{

}

void code_generator::declare_externs()
{
    auto double_type = Type::getDoubleTy(_context);
    auto unary_arg_types = vector<Type*> { double_type };
    FunctionType* unary_function_type = FunctionType::get(double_type, unary_arg_types, false);

    for (int i = 0; i < sizeof(UnaryExternFunctionNames) / sizeof(UnaryExternFunctionNames[0]); i++)
    {
        auto name = UnaryExternFunctionNames[i];
        Function::Create(
            unary_function_type,
            Function::ExternalLinkage,
            name,
            &_module);
    }
}

