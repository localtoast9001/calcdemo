/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file main.cpp
 * Main entry point for the application.
 */
#include "calcdemo.hpp"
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

    virtual void visit_add(const add_expression& expr) override
    {
        _os << indent() << (expr.op() == add_operator::ADD_OPERATOR_ADD ? '+' : '-') << endl;
        _indent++;
        visit(*expr.left());
        visit(*expr.right());
        _indent--;
    }

    virtual void visit_mul(const mul_expression& expr) override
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

    virtual void visit_unary(const unary_expression& expr) override
    {
        char op_char = expr.op() == unary_operator:: UNARY_OPERATOR_PLUS ? '+' : '-';
        _os << indent() << op_char << endl;
        _indent++;
        visit(*expr.operand());
        _indent--;
    }

    virtual void visit_call(const call_expression& expr) override
    {
        _os << indent() << expr.function_name() << endl;
        _indent++;
        for (auto& arg : expr.args())
        {
            visit(*arg);
        }

        _indent--;
    }

    virtual void visit_literal(const literal_expression& expr) override
    {
        _os << indent() << expr.value() << endl;
    }
    
    virtual void visit_index(const index_expression& expr) override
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

    virtual void visit_matrix(const matrix_expression& expr) override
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

    virtual void visit_var(const var_expression& expr) override
    {
        _os << indent() << expr.identifier() << endl;
    }

    virtual void visit_pow(const pow_expression& expr) override
    {
        _os << indent() << "pow" << endl;
        _indent++;
        visit(*expr.base());
        visit(*expr.exponent());
        _indent--;
    }

    virtual void visit_inv(const inv_expression& expr) override
    {
        _os << indent() << "inv" << endl;
        _indent++;
        visit(*expr.operand());
        _indent--;
    }

    virtual void visit_transpose(const transpose_expression& expr) override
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

bool run(const string& line);
bool run_parsed(const expression* root);
Function* gen_calc_main(
    const expression* root,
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
    token_reader reader(ss);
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

bool run_parsed(const expression* root)
{
    unique_ptr<LLVMContext> context = make_unique<LLVMContext>();
    unique_ptr<Module> module = make_unique<Module>("calc demo", *context);
    unique_ptr<IRBuilder<>> builder = make_unique<IRBuilder<>>(*context);
    unique_ptr<calc_jit> jit = ExitOnErr(calc_jit::create());
    module->setTargetTriple(jit->target_triple());
    module->setDataLayout(jit->data_layout());

    Function* calc_main_fn = gen_calc_main(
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
    double (*func)() = expr_sym.toPtr<double (*)()>();

    double result = func();
    cout << "= " << result << endl;

    return true;
}

Function* gen_calc_main(
    const expression* root,
    LLVMContext& context,
    Module& module,
    IRBuilder<>& builder)
{
    code_generator gen(context, module, builder);
    gen.declare_externs();

    // Create a 'calc_main' function.
    vector<Type*> calc_main_arg_types;
    FunctionType* calc_main_ft = FunctionType::get(
        Type::getDoubleTy(context), 
        calc_main_arg_types, 
        false);
    Function* calc_main_fn = Function::Create(
        calc_main_ft,
        Function::ExternalLinkage, 
        "calc_main",
        &module);
    BasicBlock *bb = BasicBlock::Create(context, "entry", calc_main_fn);
    builder.SetInsertPoint(bb);

    // Fill in the function body.
    gen.visit(*root);
    Value* result = gen.result();
    if (!result)
    {
        cerr << "Error generating code." << endl;
        return nullptr;
    }

    builder.CreateRet(result);

    verifyFunction(*calc_main_fn);

    return calc_main_fn;
}
