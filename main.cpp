/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file main.cpp
 * Main entry point for the application.
 */
#include "calcdemo.hpp"
#include "runtime.h"
#include <iostream>
#include <fstream>
#include <sstream>

using namespace calc;
using namespace std;
using namespace llvm;
using namespace llvm::orc;

static ExitOnError ExitOnErr;

class expression_printer : public expression_visitor
{
public:
    expression_printer(ostream& os)
    : expression_visitor(), _os(os), _indent(0)
    {
    }

    virtual void visit_add(add_expression& expr) override
    {
        _os << indent() << (expr.op() == add_operator::ADD_OPERATOR_ADD ? '+' : '-') << endl;
        _indent++;
        visit(*expr.left());
        visit(*expr.right());
        _indent--;
    }

    virtual void visit_mul(mul_expression& expr) override
    {
        char op_char = '?';
        switch(expr.op())
        {
            case mul_operator::MUL_OPERATOR_DIV:
                op_char = '/';
                break;
            case mul_operator::MUL_OPERATOR_MOD:
                op_char = '%';
                break;
            case mul_operator::MUL_OPERATOR_MUL:
                op_char = '*';
                break;
        }

        _os << indent() << op_char << endl;
        _indent++;
        visit(*expr.left());
        visit(*expr.right());
        _indent--;
    }

    virtual void visit_unary(unary_expression& expr) override
    {
        char op_char = expr.op() == unary_operator:: UNARY_OPERATOR_PLUS ? '+' : '-';
        _os << indent() << op_char << endl;
        _indent++;
        visit(*expr.operand());
        _indent--;
    }

    virtual void visit_call(call_expression& expr) override
    {
        _os << indent() << expr.function_name() << endl;
        _indent++;
        for (auto& arg : expr.args())
        {
            visit(*arg);
        }

        _indent--;
    }

    virtual void visit_literal(literal_expression& expr) override
    {
        _os << indent() << expr.value() << endl;
    }
    
    virtual void visit_index(index_expression& expr) override
    {
        _os << indent() << "index" << endl;
        _indent++;
        _os << indent() << "matrix" << endl;
        _indent++;
        visit(*expr.matrix());
        _indent--;
        _os << indent() << "indices" << endl;
        _indent++;
        for (auto& index : expr.indices())
        {
            visit(*index);
        }

        _indent--;
        _indent--;
    }

    virtual void visit_matrix(matrix_expression& expr) override
    {
        int row_count = expr.rows().size();
        int col_count = row_count > 0 ? expr.rows().begin()->size() : 0;
        _os << indent() << row_count << 'x' << col_count << endl;
        _indent++;
        int row_index = 0;
        for (auto& row : expr.rows())
        {
            _os << indent() << row_index++ << endl;
            _indent++;
            for (auto& element : row)
            {
                visit(*element);
            }

            _indent--;
        }

        _indent--;
    }

    virtual void visit_var(var_expression& expr) override
    {
        _os << indent() << expr.identifier() << endl;
    }

    virtual void visit_pow(pow_expression& expr) override
    {
        _os << indent() << "pow" << endl;
        _indent++;
        visit(*expr.base());
        visit(*expr.exponent());
        _indent--;
    }

    virtual void visit_inv(inv_expression& expr) override
    {
        _os << indent() << "inv" << endl;
        _indent++;
        visit(*expr.operand());
        _indent--;
    }

    virtual void visit_transpose(transpose_expression& expr) override
    {
        _os << indent() << "transpose" << endl;
        _indent++;
        visit(*expr.operand());
        _indent--;
    }

private:
    ostream& _os;
    int _indent;

    string indent() const
    {
        if (_indent == 0)
        {
            return string();
        }

        string result;
        for (int i = 0; i < _indent - 1; i++)
        {
            result += "│";
        }

        result += "├";

        return result;
    }
};

void message_log(const source_location& loc, const string& text);
bool run(const string& line);
bool run_parsed(expression* root);
Function* gen_calc_main(
    library& lib,
    expression* root,
    LLVMContext& context,
    Module& module,
    IRBuilder<>& builder);

int main(int argc, const char* argv[])
{
    InitializeNativeTarget();
    InitializeNativeTargetAsmPrinter();
    InitializeNativeTargetAsmParser();

    while (true)
    {
        string line;
        getline(cin, line);
        if (line == "q")
        {
            break;
        }

        if (line.size() == 0)
        {
            continue;
        }

        if (!run(line))
        {
            return 1;
        }
    }

    return 0;
}

bool run(const string& line)
{
    stringstream ss(line);
    token_reader reader(ss, message_log);
    parser p(reader);

    auto root = p.parse();
    if (!root)
    {
        cerr << "Failed to parse." << endl;
        return false;
    }

    cout << "Parsed!" << endl;
    expression_printer printer(cout);
    printer.visit(*root);

    return run_parsed(root.get());
}

bool run_parsed(expression* root)
{
    unique_ptr<LLVMContext> context = make_unique<LLVMContext>();
    unique_ptr<Module> module = make_unique<Module>("calc demo", *context);
    unique_ptr<IRBuilder<>> builder = make_unique<IRBuilder<>>(*context);
    unique_ptr<calc_jit> jit = ExitOnErr(calc_jit::create());
    module->setTargetTriple(jit->target_triple());
    module->setDataLayout(jit->data_layout());

    library lib;
    lib.init();

    syntax_analyzer analyzer(message_log, lib);
    analyzer.visit(*root);
    if (analyzer.has_errors())
    {
        return false;
    }

    value_type calc_main_rt = root->result_type();

    Function* calc_main_fn = gen_calc_main(
        lib,
        root,
        *context,
        *module,
        *builder);

    module->print(errs(), nullptr);

    // Run the expression.
    auto rt = jit->main_jit_dylib().createResourceTracker();
    auto tsm = ThreadSafeModule(
        std::move(module),
        std::move(context));
    ExitOnErr(jit->add_module(std::move(tsm), rt));

    auto expr_sym = ExitOnErr(jit->lookup("calc_main"));

    if (calc_main_rt == value_type::VALUE_TYPE_SCALAR)
    {
        double (*func)() = expr_sym.toPtr<double (*)()>();

        double result = func();
        if (CALC_failed())
        {
            cerr << CALC_get_failure() << endl;
            CALC_clear_failure();
            return true;
        }
        cout << "= " << result << endl;
    }
    else
    {
        MATRIX* (*func)() = expr_sym.toPtr<MATRIX* (*)()>();
        MATRIX* result = func();
        if (CALC_failed())
        {
            cerr << CALC_get_failure() << endl;
            CALC_clear_failure();
            return true;
        }

        cout << "= " << result->rows << "x" << result->cols << " [" << endl;
        for (int r = 0; r < result->rows; r++)
        {
            for (int c = 0; c < result->cols; c++)
            {
                cout << MATRIX_get(result, r, c) << "\t";
            }

            cout << endl;
        }

        cout << "]" << endl;
        MATRIX_free(result);
    }

    return true;
}

Function* gen_calc_main(
    library& lib,
    expression* root,
    LLVMContext& context,
    Module& module,
    IRBuilder<>& builder)
{
    value_type result_type = root->result_type();
    Type* calc_main_rt = result_type == value_type::VALUE_TYPE_MATRIX ?
        PointerType::get(context, 0) :
        Type::getDoubleTy(context);

    // Create a 'calc_main' function.
    vector<Type*> calc_main_arg_types;
    FunctionType* calc_main_ft = FunctionType::get(
        calc_main_rt, 
        calc_main_arg_types, 
        false);
    Function* calc_main_fn = Function::Create(
        calc_main_ft,
        Function::ExternalLinkage, 
        "calc_main",
        &module);
    BasicBlock *bb = BasicBlock::Create(context, "entry", calc_main_fn);
    builder.SetInsertPoint(bb);

    BasicBlock* fail_block = BasicBlock::Create(context, "fail");
    code_generator gen(message_log, lib, context, module, builder, fail_block);
    gen.declare_externs();

    // Fill in the function body.
    gen.visit(*root);
    Value* result = gen.result();
    if (!result)
    {
        cerr << "Error generating code." << endl;
        return nullptr;
    }

    builder.CreateRet(result);

    // fill in the error block.
    calc_main_fn->insert(calc_main_fn->end(), fail_block);
    builder.SetInsertPoint(fail_block);
    Value* fail_result = result_type == value_type::VALUE_TYPE_MATRIX ?
        ConstantPointerNull::getNullValue(PointerType::get(context, 0)) :
        ConstantFP::get(context, APFloat(0.0));
    builder.CreateRet(fail_result);

    verifyFunction(*calc_main_fn);

    return calc_main_fn;
}

void message_log(const source_location& loc, const string& text)
{
    cerr << loc.to_string() << ":" << text << endl;
}