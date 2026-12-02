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

namespace calc
{
    class source_location;
    class token;
    class expression;
    class expression_visitor;
    class token_reader;
    class parser;
    class library;

    /**
     * Represents a location in the source code with line and column information.
     */
    class source_location
    {
    public:
        static const source_location Default;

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
     * Indicates the data type of values that are supported by calc expressions.
     */
    enum value_type
    {
        VALUE_TYPE_NONE = 0,
        VALUE_TYPE_SCALAR,
        VALUE_TYPE_MATRIX,
    };

    /**
     * Describes the return and argument types for a function.
     */
    class function_type
    {
    public:
        function_type(value_type return_type, const std::vector<value_type>& arg_types)
        : _return_type(return_type), _arg_types(arg_types)
        {
        }

        function_type(const function_type& copy)
        : _return_type(copy._return_type), _arg_types(copy._arg_types)
        {
        }

        function_type(function_type&& move)
        : _return_type(move._return_type), _arg_types(std::move(move._arg_types))
        {
        }

        ~function_type() = default;

        value_type return_type() const
        {
            return _return_type;
        }

        const std::vector<value_type>& arg_types() const
        {
            return _arg_types;
        }

        function_type& operator=(const function_type& copy)
        {
            _return_type = copy._return_type;
            _arg_types = copy._arg_types;
            return *this;
        }

        function_type& operator=(function_type&& move)
        {
            _return_type = move._return_type;
            _arg_types = std::move(move._arg_types);
            return *this;
        }

    private:
        value_type _return_type;
        std::vector<value_type> _arg_types;
    };

    /**
     * Information about a registered function used to bind it to call expressions and code generation.
     */
    class function_info
    {
    public:
        function_info(
            const std::string& name, 
            const function_type& signature, 
            const std::string& extern_symbol,
            bool can_fail = false)
        : 
            _name(name),
            _signature(signature), 
            _extern_symbol(extern_symbol), 
            _can_fail(can_fail)
        {
        }

        function_info(const function_info& copy)
        :
            _name(copy._name),
            _signature(copy._signature),
            _extern_symbol(copy._extern_symbol),
            _can_fail(copy._can_fail)
        {
        }

        ~function_info() = default;

        function_info& operator=(const function_info& copy)
        {
            _name = copy._name;
            _signature = copy._signature;
            _extern_symbol = copy._extern_symbol;
            return *this;
        }

        const std::string& name() const
        {
            return _name;
        }

        const function_type& signature() const
        {
            return _signature;
        }

        const std::string& extern_symbol() const
        {
            return _extern_symbol;
        }

        bool can_fail() const
        {
            return _can_fail;
        }

    private:
        std::string _name;
        function_type _signature;
        std::string _extern_symbol;
        bool _can_fail;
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
        virtual void accept(expression_visitor& v) = 0;

        inline value_type result_type() const
        {
            return _result_type;
        }

        inline void result_type(value_type v)
        {
            _result_type = v;
        }

    protected:
        expression(const token& start);

    private:
        token _start;
        value_type _result_type;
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
        virtual void accept(expression_visitor& v) override;

        const expression* left() const { return _left.get(); }
        expression* left() { return _left.get(); }
        const expression* right() const { return _right.get(); }
        expression* right() { return _right.get(); }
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
        virtual void accept(expression_visitor& v) override;

        const expression* left() const { return _left.get(); }
        expression* left() { return _left.get(); }
        const expression* right() const { return _right.get(); }
        expression* right() { return _right.get(); }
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

        const expression* base() const
        {
            return _base.get();
        }

        expression* base()
        {
            return _base.get();
        }

        const expression* exponent() const
        {
            return _exponent.get();
        }

        expression* exponent()
        {
            return _exponent.get();
        }

        virtual expression_type type() const override;
        virtual void accept(expression_visitor& v) override;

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
        virtual void accept(expression_visitor& v) override;

        const expression* operand() const
        {
            return _operand.get();
        }

        expression* operand()
        {
            return _operand.get();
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
        virtual void accept(expression_visitor& v) override;

        const expression* operand() const
        {
            return _operand.get();
        }

        expression* operand()
        {
            return _operand.get();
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
        virtual void accept(expression_visitor& v) override;

        const expression* operand() const { return _operand.get(); }
        expression* operand() { return _operand.get(); }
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
        virtual void accept(expression_visitor& v) override;

        const std::string& function_name() const { return _function_name; }
        const std::list<std::unique_ptr<expression>>& args() const { return _args; }
        std::list<expression*> args()
        {
            std::list<expression*> result;
            for (auto& arg : _args)
            {
                result.push_back(arg.get());
            }

            return result;
        }

        const function_info* info() const
        {
            return _info;
        }

        void info(const function_info* info)
        {
            _info = info;
        }

    private:
        std::string _function_name;
        std::list<std::unique_ptr<expression>> _args;
        const function_info* _info;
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
        virtual void accept(expression_visitor& v) override;

        const std::list<row>& rows() const { return _rows; }

        std::list<std::list<expression*>> rows()
        {
            std::list<std::list<expression*>> result;
            for (auto& row : _rows)
            {
                std::list<expression*> result_row;
                for (auto& cell : row)
                {
                    result_row.push_back(cell.get());
                }

                result.push_back(result_row);
            }

            return result;
        }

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
        virtual void accept(expression_visitor& v) override;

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
        virtual void accept(expression_visitor& v) override;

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
        virtual void accept(expression_visitor& v) override;

        const expression* matrix() const
        {
            return _matrix.get();
        }

        expression* matrix()
        {
            return _matrix.get();
        }

        const std::list<std::unique_ptr<expression>>& indices() const
        {
            return _indices;
        }

        std::list<expression*> indices()
        {
            std::list<expression*> result;
            for (auto& index : _indices)
            {
                result.push_back(index.get());
            }

            return result;
        }

    private:
        std::unique_ptr<expression> _matrix;
        std::list<std::unique_ptr<expression>> _indices;
    };

    /**
     * Function type for logging messsages.
     */
    typedef std::function<void(const source_location&, const std::string&)> logger;

    /**
     * Lexer for text input.
     */
    class token_reader
    {
    public:
        token_reader(
            std::istream& inner,
            logger log);
        token_reader(
            std::istream& inner,
            logger log,
            const source_location& loc);
        ~token_reader() = default;

        /**
         * Peeks the next token in the stream.
         */
        std::unique_ptr<token> peek();

        /**
         * Reads the next token in the stream.
         */
        std::unique_ptr<token> read();

        /**
         * Gets the log to write messages.
         */
        logger& log()
        {
            return _log;
        }

        source_location loc() const
        {
            return _inner.loc();
        }

    private:
        class istream_wrapper
        {
        public:
            inline istream_wrapper(std::istream& inner, const source_location& loc)
            : _inner(inner), _loc(loc), _line(loc.line()), _col(loc.column())
            {
            }

            ~istream_wrapper() = default;

            int peek();
            int get();

            source_location loc() const;

        private:
            std::istream& _inner;
            source_location _loc;
            int _line;
            int _col;
        };

        static bool is_identifier_start(int ch);
        static bool is_identifier_char(int ch);
        static bool is_digit(int ch);
        static bool is_symbol(int ch);

        istream_wrapper _inner;
        logger _log;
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

        inline logger& log()
        {
            return _reader.log();
        }

    private:
        token_reader& _reader;

        bool expect(char sym);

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

        inline void visit(expression& expr)
        {
            expr.accept(*this);
        }

        virtual void visit_add(add_expression& expr) = 0;
        virtual void visit_mul(mul_expression& expr) = 0;
        virtual void visit_unary(unary_expression& expr) = 0;
        virtual void visit_call(call_expression& expr) = 0;
        virtual void visit_literal(literal_expression& expr) = 0;
        virtual void visit_index(index_expression& expr) = 0;
        virtual void visit_matrix(matrix_expression& expr) = 0;
        virtual void visit_var(var_expression& expr) = 0;
        virtual void visit_pow(pow_expression& expr) = 0;
        virtual void visit_inv(inv_expression& expr) = 0;
        virtual void visit_transpose(transpose_expression& expr) = 0;
    };

    /**
     * Registration of functions
     */
    class library
    {
    public:
        const std::map<std::string, std::unique_ptr<function_info>>& functions() const
        {
            return _functions;
        }

        const function_info* find(const std::string& name) const;

        bool find(const std::string& name, double& value) const;

        void init();
    private:
        std::map<std::string, std::unique_ptr<function_info>> _functions;
    };

    /**
     * Analyzes the results of the parser for errors before code generation.
     */
    class syntax_analyzer : public expression_visitor
    {
    public:
        syntax_analyzer(logger log, library& lib)
        : _log(log), _has_errors(false), _lib(lib)
        {
        }

        virtual ~syntax_analyzer() = default;

        bool has_errors() const
        {
            return _has_errors;
        }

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

    private:
        logger _log;
        bool _has_errors;
        library& _lib;
    };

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

#ifdef _WIN32
#define DLLEXPORT __declspec(dllexport)
#else
#define DLLEXPORT
#endif

/**
 * Internal representation of a matrix.
 */
typedef struct __matrix
{
    uint32_t rows;
    uint32_t cols;
    double data[0];
} MATRIX;

extern "C"
{
    // Error tracking.
    DLLEXPORT int CALC_failed();
    DLLEXPORT void CALC_fail(const char* message);
    DLLEXPORT void CALC_clear_failure();
    DLLEXPORT const char* CALC_get_failure();

    // Supplemental scalar functions not available in the C runtime.

    DLLEXPORT double ln(double x);
    DLLEXPORT double sq(double x);
    DLLEXPORT double rad(double x);
    DLLEXPORT double deg(double x);
    DLLEXPORT double logn(double x, double y);

    // Matrix functions used internally by the generated code.

    DLLEXPORT MATRIX* MATRIX_alloc(uint32_t rows, uint32_t cols);
    DLLEXPORT void MATRIX_free(MATRIX* m);
    DLLEXPORT double MATRIX_get(MATRIX* m, uint32_t row, uint32_t col);
    DLLEXPORT void MATRIX_set(MATRIX* m, uint32_t row, uint32_t col, double value);
    DLLEXPORT MATRIX* MATRIX_copy(MATRIX* m);

    DLLEXPORT MATRIX* MATRIX_add(MATRIX* left, MATRIX* right);
    DLLEXPORT MATRIX* MATRIX_adds(MATRIX* left, double right);
    DLLEXPORT MATRIX* MATRIX_sub(MATRIX* left, MATRIX* right);
    DLLEXPORT MATRIX* MATRIX_subs(MATRIX* left, double right);
    DLLEXPORT MATRIX* MATRIX_ssub(double left, MATRIX* right);
    DLLEXPORT MATRIX* MATRIX_neg(MATRIX* m);
    DLLEXPORT MATRIX* MATRIX_mul(MATRIX* left, MATRIX* right);
    DLLEXPORT MATRIX* MATRIX_muls(MATRIX* left, double right);
    DLLEXPORT MATRIX* MATRIX_divs(MATRIX* left, double right);

    // Matrix functions exposed to the calculator language.
    DLLEXPORT double MATRIX_det(MATRIX* m);
    DLLEXPORT MATRIX* MATRIX_transpose(MATRIX* m);
    DLLEXPORT MATRIX* MATRIX_inv(MATRIX* m);
    DLLEXPORT MATRIX* MATRIX_id(double x);
    DLLEXPORT MATRIX* MATRIX_row(MATRIX* m, double index);
    DLLEXPORT MATRIX* MATRIX_col(MATRIX* m, double index);
    DLLEXPORT MATRIX* MATRIX_zero(MATRIX* m, double r, double c);
    DLLEXPORT double MATRIX_rows(MATRIX* m);
    DLLEXPORT double MATRIX_cols(MATRIX* m);
    DLLEXPORT MATRIX* MATRIX_augment(MATRIX* m1, MATRIX* m2);
    DLLEXPORT MATRIX* MATRIX_ref(MATRIX* m);
    DLLEXPORT MATRIX* MATRIX_rref(MATRIX* m);
    DLLEXPORT MATRIX* MATRIX_rswap(MATRIX* m, double r1, double r2);
    DLLEXPORT MATRIX* MATRIX_multr(MATRIX* m, double r, double x);
    DLLEXPORT MATRIX* MATRIX_mradd(MATRIX* m, double x, double r1, double r2);
}

#endif // __CALCDEMO_HPP__
