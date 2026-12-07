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
     * Uses LLVM to generate code from expressions.
     */
    class code_generator : public expression_visitor
    {
    public:
        code_generator(
            logger log,
            library& lib,
            llvm::LLVMContext& context,
            llvm::Module& module,
            llvm::IRBuilder<>& builder,
            llvm::BasicBlock* fail_block);
        code_generator(code_generator& parent);
        virtual ~code_generator() = default;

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

        void declare_externs();

    protected:
        llvm::Value* visit_child(expression& expr);

        llvm::Type* convert(value_type source, llvm::StructType* matrix_type);
        llvm::FunctionType* convert(const function_type& source, llvm::StructType* matrix_type);
        llvm::StructType* create_matrix_type();

        void declare_error_helpers();
        void declare_matrix_helpers(llvm::StructType* matrix_type);

        void free_matrix(llvm::Value* m);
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

    private:
        logger _log;
        library& _lib;
        llvm::LLVMContext& _context;
        llvm::Module& _module;
        llvm::IRBuilder<>& _builder;
        llvm::Value* _result;
        llvm::BasicBlock* _fail_block;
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
