/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file calcdemo.hpp
 * Header file for the calcdemo application.
 */
#pragma once
#ifndef __CALCDEMO_HPP__
#define __CALCDEMO_HPP__

#include <string>
#include <memory>
#include <list>
#include <functional>
#include "llvm/ADT/APFloat.h"
#include "llvm/ADT/STLExtras.h"
#include "llvm/IR/BasicBlock.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/DerivedTypes.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/Type.h"
#include "llvm/IR/Verifier.h"
#include "llvm/ADT/StringRef.h"
#include "llvm/Passes/PassBuilder.h"
#include "llvm/Passes/StandardInstrumentations.h"
#include "llvm/Support/TargetSelect.h"
#include "llvm/Target/TargetMachine.h"
#include "llvm/Transforms/InstCombine/InstCombine.h"
#include "llvm/Transforms/Scalar.h"
#include "llvm/Transforms/Scalar/GVN.h"
#include "llvm/Transforms/Scalar/Reassociate.h"
#include "llvm/Transforms/Scalar/SimplifyCFG.h"
#include "llvm/ExecutionEngine/JITSymbol.h"
#include "llvm/ExecutionEngine/Orc/CompileUtils.h"
#include "llvm/ExecutionEngine/Orc/Core.h"
#include "llvm/ExecutionEngine/Orc/ExecutionUtils.h"
#include "llvm/ExecutionEngine/Orc/ExecutorProcessControl.h"
#include "llvm/ExecutionEngine/Orc/IRCompileLayer.h"
#include "llvm/ExecutionEngine/Orc/JITTargetMachineBuilder.h"
#include "llvm/ExecutionEngine/Orc/RTDyldObjectLinkingLayer.h"
#include "llvm/ExecutionEngine/Orc/SelfExecutorProcessControl.h"
#include "llvm/ExecutionEngine/Orc/Shared/ExecutorSymbolDef.h"
#include "llvm/ExecutionEngine/SectionMemoryManager.h"
#include "calclang.hpp"

namespace calc
{
    /**
     * State passed around for code generation.
     */
    class code_generator_context
    {
    public:
        code_generator_context(
            logger log,
            module_builder& mb,
            library& lib,
            llvm::LLVMContext& context,
            llvm::Module& module,
            llvm::IRBuilder<>& builder,
            llvm::BasicBlock* fail_block = nullptr)
        :
            _log(log),
            _mb(mb),
            _lib(lib),
            _context(context),
            _module(module),
            _builder(builder),
            _fail_block(fail_block)
        {            
        }

        ~code_generator_context() = default;

        calc::logger& log()
        {
            return _log;
        }

        library& lib()
        {
            return _lib;
        }

        calc::module_builder& mb()
        {
            return _mb;
        }

        llvm::LLVMContext& context()
        {
            return _context;
        }

        llvm::Module& mod()
        {
            return _module;
        }

        llvm::IRBuilder<>& builder()
        {
            return _builder;
        }

        llvm::BasicBlock* fail_block()
        {
            return _fail_block;
        }

        llvm::Type* convert(value_type source);
        llvm::FunctionType* convert(const function_type& source, bool delegate_invoke = false);
        llvm::StructType* create_matrix_type();
        llvm::StructType* get_delegate_vtbl_type();
        llvm::Type* get_size_t_type();
        llvm::Type* get_bool_type();
        llvm::Type* get_double_type();
        llvm::Type* get_int32_type();
        llvm::Type* get_matrix_ptr_type();
        llvm::Type* get_delegate_ptr_type();
        llvm::Value* get_false();
        llvm::Value* get_zero();
        llvm::Value* get_nullptr();

        llvm::Function* get_matrix_alloc();
        llvm::Function* get_matrix_free();
        llvm::Function* get_matrix_copy();
        llvm::Function* get_matrix_get();
        llvm::Function* get_matrix_set();
        llvm::Function* get_matrix_neg();
        llvm::Function* get_matrix_inv();
        llvm::Function* get_matrix_transpose();
        llvm::Function* get_matrix_add();
        llvm::Function* get_matrix_sub();
        llvm::Function* get_matrix_mul();
        llvm::Function* get_matrix_adds();
        llvm::Function* get_matrix_subs();
        llvm::Function* get_matrix_ssub();
        llvm::Function* get_matrix_muls();
        llvm::Function* get_matrix_divs();

        llvm::Function* get_delegate_alloc();
        llvm::Function* get_delegate_free();
        llvm::Function* get_delegate_copy();
        llvm::Function* get_delegate_ref_scalar();
        llvm::Function* get_delegate_ref_matrix();
        llvm::Function* get_delegate_ref_delegate();
        
        llvm::Function* get_trace_ptr();

        void add_named_value(const std::string& name, llvm::Value* v)
        {
            _named_values[name] = v;
        }

        llvm::Value* find_named_value(const std::string& name)
        {
            auto it = _named_values.find(name);
            if (it != _named_values.end())
            {
                return it->second;
            }

            return nullptr;
        }

        void log_internal_error(const calc::source_location& source_loc, const char* file, unsigned line);

#define LOG_INTERNAL_ERROR(x) log_internal_error(x, __FILE__, __LINE__)

    private:
        static const char DelegateVtblTypeName[];

        static const char MatrixAllocFuncName[];
        static const char MatrixFreeFuncName[];
        static const char MatrixGetFuncName[];
        static const char MatrixSetFuncName[];
        static const char MatrixCopyFuncName[];
        static const char MatrixNegFuncName[];
        static const char MatrixInvFuncName[];
        static const char MatrixTransposeFuncName[];
        static const char MatrixAddFuncName[];
        static const char MatrixSubFuncName[];
        static const char MatrixMulFuncName[];
        static const char MatrixAddSFuncName[];
        static const char MatrixSubSFuncName[];
        static const char MatrixSSubFuncName[];
        static const char MatrixMulSFuncName[];
        static const char MatrixDivSFuncName[];

        static const char DelegateAllocFuncName[];
        static const char DelegateFreeFuncName[];
        static const char DelegateCopyFuncName[];
        static const char DelegateRefScalarFuncName[];
        static const char DelegateRefMatrixFuncName[];
        static const char DelegateRefDelegateFuncName[];

        static const char TracePtrFuncName[];

        calc::logger _log;
        calc::library& _lib;
        calc::module_builder& _mb;
        llvm::LLVMContext& _context;
        llvm::Module& _module;
        llvm::IRBuilder<>& _builder;
        llvm::BasicBlock* _fail_block;
        std::map<std::string, llvm::Value*> _named_values;

        llvm::StructType* create_delegate_vtbl_type();
        llvm::Function* get_matrix_unary_function(const char* name);
        llvm::Function* get_matrix_binary_function(const char* name);
        llvm::Function* get_matrix_of_matrix_scalar_function(const char* name);
        llvm::Function* get_matrix_of_scalar_matrix_function(const char* name);
        llvm::Function* get_delegate_capture_ref_function(const char* name);
    };

    /**
     * Uses LLVM to generate code from expressions.
     */
    class code_generator : public expression_visitor
    {
    public:
        code_generator(
            code_generator_context& ctx)
        : _ctx(ctx), _result(nullptr)
        {
        }

        code_generator(code_generator& parent);
        virtual ~code_generator() = default;

        void generate_program(block_body& program);

        virtual void visit_or(or_expression& expr) override;
        virtual void visit_and(and_expression& expr) override;
        virtual void visit_cmp(cmp_expression& expr) override;
        virtual void visit_add(add_expression& expr) override;
        virtual void visit_mul(mul_expression& expr) override;
        virtual void visit_unary(unary_expression& expr) override;
        virtual void visit_call(call_expression& expr) override;
        virtual void visit_literal(literal_expression& expr) override;
        virtual void visit_index(index_expression& expr) override;
        virtual void visit_matrix(matrix_expression& expr) override;
        virtual void visit_var(var_expression& expr) override;
        virtual void visit_pow(pow_expression& expr) override;
        virtual void visit_inv(inv_expression& expr) override;
        virtual void visit_transpose(transpose_expression& expr) override;
        virtual void visit_range(range_expression& expr) override;
        virtual void visit_if(if_expression& expr) override;
        virtual void visit_function(function_expression& expr) override;
        virtual void visit_block(block_expression& expr) override;

        inline llvm::Value* result() { return _result; }


    protected:
        class statement_generator : public statement_visitor
        {
        public:
            statement_generator(code_generator_context& ctx)
            : _ctx(ctx)
            {
            }

            virtual void visit_assign(assign_statement& s) override;
            virtual void visit_function(function_statement& s) override;

        private:
            code_generator_context& _ctx;
        };

        void visit_block_body(block_body& body);

        bool generate_function(
            const function_builder* fnb, 
            expression* body);


        void declare_externs();
        void declare_module();

        llvm::Value* visit_child(expression& expr);

        void declare_error_helpers();

        llvm::Value* alloc_matrix(int32_t rows, int32_t cols);
        void free_matrix(llvm::Value* m);
        void set_matrix(llvm::Value* m, int32_t row_index, int32_t col_index, llvm::Value* v);
        llvm::Value* copy_matrix(llvm::Value* m);
        llvm::Value* alloc_delegate(llvm::Value* vtbl, size_t capture_count);
        void free_delegate(llvm::Value* d);
        llvm::Value* copy_delegate(llvm::Value* d);
        llvm::Value* delegate_ref_scalar(llvm::Value* d, size_t index);
        llvm::Value* delegate_ref_matrix(llvm::Value* d, size_t index);
        llvm::Value* delegate_ref_delegate(llvm::Value* d, size_t index);
        void break_on_fail();

        void generate_add_scalar_scalar(llvm::Value* left, llvm::Value* right);
        void generate_add_scalar_matrix(llvm::Value* left, llvm::Value* right);
        void generate_add_matrix_scalar(llvm::Value* left, llvm::Value* right);
        void generate_add_matrix_matrix(llvm::Value* left, llvm::Value* right);
        void generate_sub_scalar_scalar(llvm::Value* left, llvm::Value* right);
        void generate_sub_scalar_matrix(llvm::Value* left, llvm::Value* right);
        void generate_sub_matrix_scalar(llvm::Value* left, llvm::Value* right);
        void generate_sub_matrix_matrix(llvm::Value* left, llvm::Value* right);

        void generate_mul_scalar_scalar(llvm::Value* left, llvm::Value* right);
        void generate_mul_scalar_matrix(llvm::Value* left, llvm::Value* right);
        void generate_mul_matrix_scalar(llvm::Value* left, llvm::Value* right);
        void generate_mul_matrix_matrix(llvm::Value* left, llvm::Value* right);
        void generate_div_scalar_scalar(llvm::Value* left, llvm::Value* right);
        void generate_div_matrix_scalar(llvm::Value* left, llvm::Value* right);

        void trace_ptr(llvm::Value* ptr);

        llvm::Function* generate_delegate_dtor(function_builder* fnb);
        llvm::GlobalVariable* generate_delegate_vtbl(function_builder* fnb, llvm::Function* invoke, llvm::Function* dtor);
        llvm::Function* generate_delegate_new(function_builder* fnb, llvm::GlobalVariable* vtbl);

    private:
        code_generator_context& _ctx;
        llvm::Value* _result;
    };

    /**
     * LLVM JIT Compiler for the calculator.
     */
    class calc_jit
    {
    public:
        calc_jit(
            std::unique_ptr<llvm::orc::ExecutionSession>&& es,
            llvm::orc::JITTargetMachineBuilder jtmb, 
            llvm::DataLayout dl);
        ~calc_jit();

        static llvm::Expected<std::unique_ptr<calc_jit>> create();

        const llvm::Triple& target_triple() const
        { 
            return _es->getTargetTriple(); 
        }

        const llvm::DataLayout& data_layout() const 
        {
            return _dl;
        }

        llvm::orc::JITDylib& main_jit_dylib() 
        {
            return _main_jd;
        }

        llvm::Error add_module(
            llvm::orc::ThreadSafeModule tsm, 
            llvm::orc::ResourceTrackerSP rt = nullptr);

        llvm::Expected<llvm::orc::ExecutorSymbolDef> lookup(llvm::StringRef name);
        
    private:
        std::unique_ptr<llvm::orc::ExecutionSession> _es;
        llvm::DataLayout _dl;
        llvm::orc::MangleAndInterner _mangle;
        llvm::orc::RTDyldObjectLinkingLayer _object_layer;
        llvm::orc::IRCompileLayer _compile_layer;

        llvm::orc::JITDylib &_main_jd;
    };
}

#endif // __CALCDEMO_HPP__
