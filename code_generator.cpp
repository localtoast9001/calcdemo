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
    "exp",
    "rad",
    "deg",
};

const char* code_generator::BinaryExternFunctionNames[] = 
{
    "pow",
    "logn",
};

std::map<std::string, double> code_generator::Constants = 
{
    { "pi", M_PI },
    { "e", M_E },
    { "tau", 2 * M_PI },
    { "phi", (1.0 * sqrt(5)) / 2.0 },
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
    Value* left_val = visit_child(*expr.left());
    Value* right_val = visit_child(*expr.right());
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
    auto left_val = visit_child(*expr.left());
    auto right_val = visit_child(*expr.right());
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
    auto operand_val = visit_child(*expr.operand());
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
        auto arg_val = visit_child(*arg);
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

void code_generator::visit_var(const var_expression& expr)
{
    auto it = Constants.find(expr.identifier());
    if (it == Constants.end())
    {
        // TODO: error.
        return;
    }

    _result = ConstantFP::get(_context, APFloat(it->second));
}

void code_generator::visit_pow(const pow_expression& expr)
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

void code_generator::visit_inv(const inv_expression& expr)
{
    auto one = ConstantFP::get(_context, APFloat(1.0));
    auto op_result = visit_child(*expr.operand());
    if(!op_result)
    {
        return;
    }

    _result = _builder.CreateFDiv(one, op_result, "invtmp");
}

void code_generator::visit_transpose(const transpose_expression& expr)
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

    auto binary_arg_types = vector<Type*>(2, double_type);
    FunctionType* binary_function_type = FunctionType::get(double_type, binary_arg_types, false);

    for (int i = 0; i < sizeof(BinaryExternFunctionNames) / sizeof(BinaryExternFunctionNames[0]); i++)
    {
        auto name = BinaryExternFunctionNames[i];
        Function::Create(
            binary_function_type,
            Function::ExternalLinkage,
            name,
            &_module);
    }
}

Value* code_generator::visit_child(const expression& expr)
{
    code_generator child_gen(*this);
    child_gen.visit(expr);
    return child_gen.result();
}

