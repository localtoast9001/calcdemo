/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file main.cpp
 * Main entry point for the application.
 */
#include "program.hpp"
#include "runtime.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include "llvm/ExecutionEngine/Orc/Debugging/DebuggerSupport.h"

using namespace calc;
using namespace std;
using namespace llvm;
using namespace llvm::orc;

static ExitOnError ExitOnErr;


int main(int argc, const char* argv[])
{
    InitializeNativeTarget();
    InitializeNativeTargetAsmPrinter();
    InitializeNativeTargetAsmParser();

    arguments args;
    if (!args.parse(argc, argv))
    {
        return 1;
    }

    if (!args.interactive())
    {
        source_location loc(args.path(), 1, 1);
        bool result = false;
        if (args.path() == "--")
        {
            result = run(loc, cin, args.ll());
        }
        else
        {
            ifstream fs(args.path());
            result = run(loc, fs, args.ll());
        }

        return result ? 0 : 1;
    }

    string program;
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

        if (line == "go")
        {
            stringstream ss;
            ss << program;
            source_location loc("--", 1, 1);
            if (!run(loc, ss, string()))
            {
                return 1;
            }

            program.clear();
        }
        else
        {
            program.append(line);
            program.append("\n");
        }
    }

    return 0;
}

bool run(
    const calc::source_location& loc, 
    std::istream& program,
    const std::string& ll)
{
    token_reader reader(program, message_log, loc);
    parser p(reader);

    auto root = p.parse();
    if (!root)
    {
        cerr << "Failed to parse." << endl;
        return false;
    }

    print_parsed(*root.get());

    return run_parsed(*root.get(), ll);
}

bool run_parsed(block_body& root, const std::string& ll)
{
    unique_ptr<LLVMContext> context = make_unique<LLVMContext>();
    unique_ptr<Module> module = make_unique<Module>("calc demo", *context);
    unique_ptr<IRBuilder<>> builder = make_unique<IRBuilder<>>(*context);
    unique_ptr<calc_jit> jit = ExitOnErr(calc_jit::create());

    module->setTargetTriple(jit->target_triple());
    module->setDataLayout(jit->data_layout());

    library lib;
    lib.init();

    module_builder mb;
    scope global_scope(mb);
    global_scope.init(lib);

    syntax_analyzer analyzer(message_log, global_scope);
    analyzer.visit_block_body(root);
    if (analyzer.has_errors())
    {
        return false;
    }

    value_type calc_main_rt = root.final()->result_type();

    Function* calc_main_fn = gen_calc_main(
        lib,
        root,
        mb,
        *context,
        *module,
        *builder);
    if (!calc_main_fn)
    {
        return false;
    }

    if (!ll.empty())
    {
        error_code ec;
        raw_fd_ostream os(ll, ec);
        if (ec)
        {
            cerr << "Unable to open file: " << ll << endl;
            return false;
        }

        module->print(os, nullptr);
        return true;
    }

    module->print(errs(), nullptr);

    // Run the expression.
    auto rt = jit->main_jit_dylib().createResourceTracker();
    auto tsm = ThreadSafeModule(
        std::move(module),
        std::move(context));
    ExitOnErr(jit->add_module(std::move(tsm), rt));

    auto expr_sym = ExitOnErr(jit->lookup("calc_main"));

    if (calc_main_rt == value_type_primitive::VALUE_TYPE_SCALAR)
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
    block_body& root,
    module_builder& mb,
    LLVMContext& context,
    Module& module,
    IRBuilder<>& builder)
{
    value_type result_type = root.final()->result_type();
    Type* calc_main_rt = result_type == value_type_primitive::VALUE_TYPE_MATRIX ?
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
    code_generator_context ctx(message_log, mb, lib, context, module, builder, fail_block);
    code_generator gen(ctx);

    // Fill in the program body.
    gen.generate_program(root);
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
    Value* fail_result = result_type == value_type_primitive::VALUE_TYPE_MATRIX ?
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