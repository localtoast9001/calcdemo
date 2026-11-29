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

namespace calc
{
    class source_location;
    class token;
    class expression;
    class expression_visitor;
    class token_reader;
    class parser;

    /**
     * Represents a location in the source code with line and column information.
     */
    class source_location
    {
    public:
        source_location(const std::string& file, int line = 0, int column = 0)
            : _file(file), _line(line), _column(column) {}
        source_location(const source_location& copy) = default;
        source_location(source_location&& move) = default;
        ~source_location() = default;

        const std::string& file() const { return _file; }
        int line() const { return _line; }
        int column() const { return _column; }

        std::string to_string() const;

        source_location& operator=(const source_location& copy) = default;
        source_location& operator=(source_location&& move) = default;

    private:
        std::string _file;
        int _line;
        int _column;
    };

    /**
     * Represents the type of a token in the source code.
     */
    enum token_type
    {
        TOKEN_NONE = 0,
        TOKEN_IDENTIFIER,
        TOKEN_NUMBER,
        TOKEN_SYMBOL,
    };

    /**
     * Represents a token in the source code, including its location, type, text, and value.
     */
    class token
    {
    public:
        token(const token& copy) = default;
        token(token&& move) = default;
        ~token() = default;

        token& operator=(const token& copy) = default;
        token& operator=(token&& move) = default;

        static token identifier(const source_location& location, const std::string& text);
        static token number(const source_location& location, double value, const std::string& original_text);
        static token symbol(const source_location& location, const std::string& text);

        const source_location& location() const { return _location; }
        token_type type() const { return _type; }
        const std::string& text() const { return _text; }
        double value() const { return _value; }

        bool is_symbol(char sym) const;

    private:
        token(const source_location& location, token_type type, const std::string& text, double value)
            : _location(location), _type(type), _text(text), _value(value) {}

        source_location _location;
        token_type _type;
        std::string _text;
        double _value;
    };

    /**
     * Represents the type of an expression in the parse tree.
     */
    enum expression_type
    {
        EXPRESSION_NONE = 0,
        EXPRESSION_ADD,
        EXPRESSION_MUL,
        EXPRESSION_POW,
        EXPRESSION_INV,
        EXPRESSION_TRANSPOSE,
        EXPRESSION_UNARY,
        EXPRESSION_LITERAL,
        EXPRESSION_CALL,
        EXPRESSION_INDEX,
        EXPRESSION_MATRIX,
        EXPRESSION_VAR,
    };

    /**
     * Abstract base class for expressions in the parse tree.
     */
    class expression
    {
    public:
        virtual ~expression() = default;

        inline const token& start() const { return _start; }

        virtual expression_type type() const = 0;
        virtual void accept(expression_visitor& v) const = 0;

    protected:
        expression(const token& start);

    private:
        token _start;
    };

    enum add_operator
    {
        ADD_OPERATOR_ADD = 0,
        ADD_OPERATOR_SUB
    };

    /**
     * An expression for addition or subtraction of two terms.
     */
    class add_expression : public expression
    {
    public:
        add_expression(
            const token& start,
            add_operator op,
            std::unique_ptr<expression>&& left,
            std::unique_ptr<expression>&& right)
            : expression(start), _op(op), _left(std::move(left)), _right(std::move(right)) {}

        virtual expression_type type() const override;
        virtual void accept(expression_visitor& v) const override;

        const std::unique_ptr<expression>& left() const { return _left; }
        const std::unique_ptr<expression>& right() const { return _right; }
        add_operator op() const { return _op; }

    private:
        add_operator _op;
        std::unique_ptr<expression> _left;
        std::unique_ptr<expression> _right;
    };

    enum mul_operator
    {
        MUL_OPERATOR_MUL = 0,
        MUL_OPERATOR_DIV,
        MUL_OPERATOR_MOD
    };

    /**
     * An expression for multiplication, division, or modulo of two factors.
     */
    class mul_expression : public expression
    {
    public:
        mul_expression(
            const token& start,
            mul_operator op,
            std::unique_ptr<expression>&& left,
            std::unique_ptr<expression>&& right)
            : expression(start), _op(op), _left(std::move(left)), _right(std::move(right)) {}

        virtual expression_type type() const override;
        virtual void accept(expression_visitor& v) const override;

        const std::unique_ptr<expression>& left() const { return _left; }
        const std::unique_ptr<expression>& right() const { return _right; }
        mul_operator op() const { return _op; }

    private:
        mul_operator _op;
        std::unique_ptr<expression> _left;
        std::unique_ptr<expression> _right;
    };

    /**
     * Power expression.
     */
    class pow_expression : public expression
    {
    public:
        pow_expression(
            const token& start,
            std::unique_ptr<expression>&& move_base,
            std::unique_ptr<expression>&& move_exp);
        virtual ~pow_expression() = default;

        const std::unique_ptr<expression>& base() const
        {
            return _base;
        }

        const std::unique_ptr<expression>& exponent() const
        {
            return _exponent;
        }

        virtual expression_type type() const override;
        virtual void accept(expression_visitor& v) const override;

    private:
        std::unique_ptr<expression> _base;
        std::unique_ptr<expression> _exponent;
    };

    /**
     * Inverse power expression that can be used for both scalar and matrix operands.
     */
    class inv_expression : public expression
    {
    public:
        inv_expression(
            const token& start,
            std::unique_ptr<expression>&& move_operand);
        virtual ~inv_expression() = default;

        virtual expression_type type() const override;
        virtual void accept(expression_visitor& v) const override;

        const std::unique_ptr<expression>& operand() const
        {
            return _operand;
        }

    private:
        std::unique_ptr<expression> _operand;
    };

    /**
     * Power expression that represents a transpose operation.
     */
    class transpose_expression : public expression
    {
    public:
        transpose_expression(
            const token& start,
            std::unique_ptr<expression>&& move_operand);
        virtual ~transpose_expression() = default;

        virtual expression_type type() const override;
        virtual void accept(expression_visitor& v) const override;

        const std::unique_ptr<expression>& operand() const
        {
            return _operand;
        }

    private:
        std::unique_ptr<expression> _operand;
    };

    enum unary_operator
    {
        UNARY_OPERATOR_PLUS = 0,
        UNARY_OPERATOR_NEG,
    };

    /**
     * An expression for unary operations such as plus or negation.
     */
    class unary_expression : public expression
    {
    public:
        unary_expression(
            const token& start,
            unary_operator op,
            std::unique_ptr<expression>&& operand)
            : expression(start), _op(op), _operand(std::move(operand)) {}

        virtual expression_type type() const override;
        virtual void accept(expression_visitor& v) const override;

        const std::unique_ptr<expression>& operand() const { return _operand; }
        unary_operator op() const { return _op; }

    private:
        unary_operator _op;
        std::unique_ptr<expression> _operand;
    };

    /**
     * An expression for function calls.
     */
    class call_expression : public expression
    {
    public:
        call_expression(
            const token& start,
            const std::string& fn,
            std::list<std::unique_ptr<expression>>&& move_args);
        virtual ~call_expression() = default;

        virtual expression_type type() const override;
        virtual void accept(expression_visitor& v) const override;

        const std::string& function_name() const { return _function_name; }
        const std::list<std::unique_ptr<expression>>& args() const { return _args; }

    private:
        std::string _function_name;
        std::list<std::unique_ptr<expression>> _args;
    };

    /**
     * An expression for matrix literals.
     */
    class matrix_expression : public expression
    {
    public:
        typedef std::list<std::unique_ptr<expression>> row;

        matrix_expression(
            const token& start,
            std::list<row>&& move_rows);
        virtual ~matrix_expression() = default;

        virtual expression_type type() const override;
        virtual void accept(expression_visitor& v) const override;

        const std::list<row>& rows() const { return _rows; }
    private:
        std::list<row> _rows;
    };

    /**
     * An expression for literal values such as numbers.
     */
    class literal_expression : public expression
    {
    public:
        literal_expression(
            const token& start,
            double value)
            : expression(start), _start(start), _value(value) {}

        virtual expression_type type() const override;
        virtual void accept(expression_visitor& v) const override;

        double value() const { return _value; }
    private:
        token _start;
        double _value;
    };

    /**
     * An expression for a variable or constant reference.  
     */
    class var_expression : public expression
    {
    public:
        var_expression(const token& start)
        : expression(start)
        {
        }

        virtual ~var_expression() = default;

        virtual expression_type type() const override;
        virtual void accept(expression_visitor& v) const override;

        const std::string& identifier() const 
        {
            return start().text();
        }
    };

    /**
     * An expression for indexing into arrays or matrices.
     */
    class index_expression : public expression
    {
    public:
        index_expression(
            const token& start,
            std::unique_ptr<expression>&& move_matrix,
            std::list<std::unique_ptr<expression>>&& move_indices);
        virtual ~index_expression() = default;

        virtual expression_type type() const override;
        virtual void accept(expression_visitor& v) const override;

        const std::unique_ptr<expression>& matrix() const
        {
            return _matrix;
        }

        const std::list<std::unique_ptr<expression>>& indices() const
        {
            return _indices;
        }

    private:
        std::unique_ptr<expression> _matrix;
        std::list<std::unique_ptr<expression>> _indices;
    };

    /**
     * Lexer for text input.
     */
    class token_reader
    {
    public:
        token_reader(std::istream& inner);
        ~token_reader() = default;

        /**
         * Peeks the next token in the stream.
         */
        std::unique_ptr<token> peek();

        /**
         * Reads the next token in the stream.
         */
        std::unique_ptr<token> read();

    private:
        static bool is_identifier_start(int ch);
        static bool is_identifier_char(int ch);
        static bool is_digit(int ch);
        static bool is_symbol(int ch);

        std::istream& _inner;
        source_location _loc;
        std::unique_ptr<token> _current;

        std::unique_ptr<token> inner_read();
        void skip_whitespace();
        std::unique_ptr<token> read_identifier();
        std::unique_ptr<token> read_number();
        std::unique_ptr<token> read_symbol();
    };

    /**
     * Parses an input token stream into an AST.
     */
    class parser
    {
    public:
        parser(token_reader& reader);
        ~parser() = default;

        std::unique_ptr<expression> parse();
    private:
        token_reader& _reader;

        std::unique_ptr<expression> parse_add();
        std::unique_ptr<expression> parse_mul();
        std::unique_ptr<expression> parse_pow();
        std::unique_ptr<expression> parse_unary();
        std::unique_ptr<expression> parse_call_or_var();
        std::unique_ptr<expression> parse_matrix();
        std::unique_ptr<expression> parse_index(std::unique_ptr<expression>&& m);
    };

    /**
     * Abstract base class of a visitor pattern for traversing the expression AST.
     */
    class expression_visitor
    {
    public:
        virtual ~expression_visitor() = default;

        inline void visit(const expression& expr)
        {
            expr.accept(*this);
        }

        virtual void visit_add(const add_expression& expr) = 0;
        virtual void visit_mul(const mul_expression& expr) = 0;
        virtual void visit_unary(const unary_expression& expr) = 0;
        virtual void visit_call(const call_expression& expr) = 0;
        virtual void visit_literal(const literal_expression& expr) = 0;
        virtual void visit_index(const index_expression& expr) = 0;
        virtual void visit_matrix(const matrix_expression& expr) = 0;
        virtual void visit_var(const var_expression& expr) = 0;
        virtual void visit_pow(const pow_expression& expr) = 0;
        virtual void visit_inv(const inv_expression& expr) = 0;
        virtual void visit_transpose(const transpose_expression& expr) = 0;
    };

    /**
     * Uses LLVM to generate code from expressions.
     */
    class code_generator : public expression_visitor
    {
    public:
        code_generator(
            llvm::LLVMContext& context,
            llvm::Module& module,
            llvm::IRBuilder<>& builder);
        code_generator(code_generator& parent);
        virtual ~code_generator() = default;

        virtual void visit_add(const add_expression& expr) override;
        virtual void visit_mul(const mul_expression& expr) override;
        virtual void visit_unary(const unary_expression& expr) override;
        virtual void visit_call(const call_expression& expr) override;
        virtual void visit_literal(const literal_expression& expr) override;
        virtual void visit_index(const index_expression& expr) override;
        virtual void visit_matrix(const matrix_expression& expr) override;
        virtual void visit_var(const var_expression& expr) override;
        virtual void visit_pow(const pow_expression& expr) override;
        virtual void visit_inv(const inv_expression& expr) override;
        virtual void visit_transpose(const transpose_expression& expr) override;

        inline llvm::Value* result() { return _result; }

        void declare_externs();

    protected:
        llvm::Value* visit_child(const expression& expr);

    private:
        static const char* UnaryExternFunctionNames[];
        static const char* BinaryExternFunctionNames[];
        static std::map<std::string, double> Constants;

        llvm::LLVMContext& _context;
        llvm::Module& _module;
        llvm::IRBuilder<>& _builder;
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

#ifdef _WIN32
#define DLLEXPORT __declspec(dllexport)
#else
#define DLLEXPORT
#endif

extern "C"
{
    DLLEXPORT double ln(double x);
    DLLEXPORT double sq(double x);
    DLLEXPORT double rad(double x);
    DLLEXPORT double deg(double x);
    DLLEXPORT double logn(double x, double y);
}

#endif // __CALCDEMO_HPP__
