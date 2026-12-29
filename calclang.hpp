/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file calclang.hpp
 * Types that are used to parse the calc language separate from LLVM that are used for the front-end.
 * NOTE: This is mostly in its own file to avoid including llvm headers to speed up compilation w/o doing pre-compiled headers.
 */
#pragma once
#ifndef __CALCLANG_HPP__
#define __CALCLANG_HPP__

#include <string>
#include <memory>
#include <list>
#include <functional>
#include <map>
#include "stdhelp.hpp"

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
        TOKEN_KEYWORD,
    };

    /**
     * Represents a specific keyword.
     */
    enum keyword_value
    {
        KEYWORD_NONE = 0,
        KEYWORD_ELSE,
        KEYWORD_FUNCTION,
        KEYWORD_IF,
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
        static token keyword(const source_location& location, keyword_value value, const std::string& text);

        const source_location& location() const { return _location; }
        token_type type() const { return _type; }
        const std::string& text() const { return _text; }
        double value() const { return _value; }
        keyword_value keyword() const { return _keyword; }

        bool is_symbol(char sym) const;
        bool is_symbol(const std::string& sym) const;

    private:
        token(
            const source_location& location,
            token_type type,
            const std::string& text,
            double value,
            keyword_value key = keyword_value::KEYWORD_NONE)
            : _location(location), _type(type), _text(text), _value(value), _keyword(key) {}

        source_location _location;
        token_type _type;
        std::string _text;
        double _value;
        keyword_value _keyword;
    };

    enum value_type_primitive
    {
        VALUE_TYPE_NONE = 0,
        VALUE_TYPE_SCALAR,
        VALUE_TYPE_MATRIX,
        VALUE_TYPE_DELEGATE,
        VALUE_TYPE_BOOL,
        VALUE_TYPE_PURE_FUNCTION,
    };

    class function_type;

    /**
     * Indicates the data type of values that are supported by calc expressions.
     */
    class value_type
    {
    public:
        value_type()
        : _primitive(VALUE_TYPE_NONE)
        {
        }
    
        value_type(const value_type& copy)
        : _primitive(copy._primitive), _fn_type()
        {
            if (copy._fn_type)
            {
                _fn_type = std::make_unique<function_type>(*copy._fn_type);
            }
        }

        value_type(value_type&& move)
        : _primitive(move._primitive), _fn_type(std::move(move._fn_type))
        {
        }

        value_type(value_type_primitive p)
        : _primitive(p), _fn_type()
        {
        }

        value_type(const function_type& fn, bool pure = false)
        : _primitive(pure ? VALUE_TYPE_PURE_FUNCTION : VALUE_TYPE_DELEGATE), _fn_type(std::make_unique<function_type>(fn))
        {
        }

        ~value_type() = default;

        value_type& operator=(const value_type& copy)
        {
            _primitive = copy._primitive;
            _fn_type.reset();
            if (copy._fn_type)
            {
                _fn_type = std::make_unique<function_type>(*copy._fn_type);
            }

            return *this;
        }

        value_type& operator=(value_type&& move)
        {
            _primitive = move._primitive;
            _fn_type = std::move(move._fn_type);
            return *this;
        }

        value_type_primitive primitive() const
        {
            return _primitive;
        }

        const function_type& fn_type() const
        {
            return *_fn_type;
        }

        bool operator==(const value_type& other) const;

        bool operator!=(const value_type& other) const
        {
            return !(*this == other);
        }

        bool operator==(value_type_primitive other) const
        {
            return _primitive == other && other != VALUE_TYPE_DELEGATE;
        }

        bool operator!=(value_type_primitive other) const
        {
            return !(*this == other);
        }

        operator value_type_primitive() const
        {
            return _primitive;
        }

    private:
        value_type_primitive _primitive;
        std::unique_ptr<class function_type> _fn_type;
    };

    /**
     * Describes the return and argument types for a function.
     */
    class function_type
    {
    public:
        function_type(
            const value_type& return_type, 
            const std::vector<value_type>& arg_types)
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


        const value_type& return_type() const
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

        bool operator==(const function_type& other) const
        {
            if (_return_type != other._return_type)
            {
                return false;
            }

            if (_arg_types.size() != other._arg_types.size())
            {
                return false;
            }

            for (size_t i = 0; i < _arg_types.size(); i++)
            {
                auto& lv = _arg_types[i];
                auto& rv = other._arg_types[i];
                if (lv != rv)
                {
                    return false;
                }
            }

            return true;
        }

        bool operator !=(const function_type& other) const
        {
            return !(*this == other);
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

        function_info(
            const std::string& name, 
            const function_type& signature, 
            const std::string& extern_symbol,
            const std::map<std::string, value_type>& captures,
            bool can_fail = false)
        : 
            _name(name),
            _signature(signature), 
            _extern_symbol(extern_symbol), 
            _captures(captures),
            _can_fail(can_fail)
        {
        }

        function_info(const function_info& copy)
        :
            _name(copy._name),
            _signature(copy._signature),
            _extern_symbol(copy._extern_symbol),
            _can_fail(copy._can_fail),
            _captures(copy._captures)
        {
        }

        ~function_info() = default;

        function_info& operator=(const function_info& copy)
        {
            _name = copy._name;
            _signature = copy._signature;
            _extern_symbol = copy._extern_symbol;
            _captures = copy._captures;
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

        const std::map<std::string, value_type>& captures() const
        {
            return _captures;
        }

    private:
        std::string _name;
        function_type _signature;
        std::string _extern_symbol;
        bool _can_fail;
        std::map<std::string, value_type> _captures;
    };

    enum symbol_type
    {
        SYMBOL_TYPE_NONE = 0,
        SYMBOL_TYPE_CONSTANT,
        SYMBOL_TYPE_EXTERN,
        SYMBOL_TYPE_GLOBAL,
        SYMBOL_TYPE_LOCAL,
        SYMBOL_TYPE_CAPTURE_MEMBER,
        SYMBOL_TYPE_PARAM,
    };

    /**
     * Information about a symbol created in the syntax analysis phase.
     */
    class symbol_info
    {
    public:
        symbol_info()
        : _name(), _type(SYMBOL_TYPE_NONE), _data_type(VALUE_TYPE_NONE), _capture_index(0)
        {
        }

        symbol_info(
            const std::string& name,
            symbol_type sym_type,
            const value_type& data_type,
            size_t capture_index = 0)
        : _name(name), _type(sym_type), _data_type(data_type), _capture_index(capture_index)
        {
        }

        symbol_info(const symbol_info& copy);
        symbol_info(symbol_info&& move);

        ~symbol_info() = default;

        const std::string& name() const { return _name; }
        constexpr symbol_type type() const { return _type; }
        const value_type& data_type() const { return _data_type; }
        constexpr size_t capture_index() const { return _capture_index; }

        symbol_info& operator=(const symbol_info& copy);
        symbol_info& operator=(symbol_info&& move);
    private:
        std::string _name;
        symbol_type _type;
        value_type _data_type;
        size_t _capture_index; // for symbols that are captures, this is the index into the capture struct.
    };

    /**
     * Keeps track of function information as it is built up from syntax analysis and later
     * referenced by code generation.
     */
    class function_builder
    {
    public:
        function_builder();
        ~function_builder() = default;

        const std::string& full_name() const
        {
            return _full_name;
        }

        void full_name(const std::string& v)
        {
            _full_name = v;
        }

        const std::vector<symbol_info>& params() const
        {
            return _parameters;
        }

        void add_param(const symbol_info& p)
        {
            _parameters.push_back(p);
        }

        const value_type& return_type() const
        {
            return _return_type;
        }

        void return_type(const value_type& v)
        {
            _return_type = v;
        }

        constexpr bool can_fail() const
        {
            return _can_fail;
        }

        void can_fail(bool v)
        {
            _can_fail = v;
        }

        constexpr bool delegate_invoke() const
        {
            return _delegate_invoke;
        }

        void delegate_invoke(bool v)
        {
            _delegate_invoke = v;
        }

        const std::vector<symbol_info>& local_vars() const
        {
            return _local_vars;
        }

        void add_local(const symbol_info& v)
        {
            _local_vars.push_back(v);
        }

        const std::vector<symbol_info>& captures() const
        {
            return _captures;
        }

        const std::vector<symbol_info>& capture_sources() const
        {
            return _capture_sources;
        }

        void add_capture(const symbol_info& v)
        {
            _captures.push_back(v);
        }

        void add_capture_source(const symbol_info& v)
        {
            _capture_sources.push_back(v);
        }

        function_info to_info() const;

    private:
        std::string _full_name;
        std::vector<symbol_info> _parameters;
        std::vector<symbol_info> _local_vars;
        std::vector<symbol_info> _captures;
        std::vector<symbol_info> _capture_sources;
        value_type _return_type;
        bool _can_fail;
        bool _delegate_invoke;
    };

    class module_builder
    {
    public:
        module_builder() = default;
        ~module_builder() = default;

        const std::vector<symbol_info>& global_vars() const
        {
            return _global_vars;
        }

        void add_global(const symbol_info& sym)
        {
            _global_vars.push_back(sym);
        }

        stdhelp::const_enumerable<function_builder, std::unique_ptr<function_builder>, std::vector<std::unique_ptr<function_builder>>> functions() const
        {
            return _functions;
        }

        function_builder* create_function()
        {
            _functions.push_back(std::make_unique<function_builder>());
            return _functions.back().get();
        }

    private:
        std::vector<symbol_info> _global_vars;
        std::vector<std::unique_ptr<function_builder>> _functions;
    };

    /**
     * Registration of external functions.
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

        const std::map<std::string, double>& constants() const
        {
            return _constants;
        }

    private:
        std::map<std::string, std::unique_ptr<function_info>> _functions;
        std::map<std::string, double> _constants;
    };

    /**
     * Scope used for symbol resolution and function generation.
     */
    class scope
    {
    public:
        scope(module_builder& module)
        : _module(module), _parent(nullptr), _current_function(nullptr), _lib(nullptr)
        {
        }

        scope(scope& parent)
        : _module(parent._module), _parent(&parent), _current_function(nullptr), _lib(parent._lib)
        {
        }

        ~scope() = default;

        void init(const library& lib);

        const symbol_info* find(const std::string& name, const scope*& owning_scope) const;

        bool define(const std::string& name, const symbol_info& sym);

        scope* start_child_scope(
            function_builder* fn = nullptr);

        const scope* parent() const { return _parent; }

        function_builder* function()
        {
            return _current_function;
        }

        module_builder& module()
        {
            return _module;
        }

        const std::string& name_qualifier() const
        {
            return _name_qualifier;
        }

        const library* lib() const { return _lib; }

        bool find_function(const symbol_info& sym, const function_builder*& fnb, const function_info*& finfo) const;

    private:
        scope* _parent;
        module_builder& _module;
        function_builder* _current_function;
        std::string _name_qualifier;
        std::list<std::unique_ptr<scope>> _child_scopes;
        std::map<std::string, symbol_info> _symbols;
        const library* _lib;
    };

    /**
     * @brief base class of all nodes in the AST.
     */
    class parse_node
    {
    public:
        virtual ~parse_node() = default;
        
        inline const token& start() const { return _start; }

    protected:
        parse_node(const token& start)
        : _start(start)
        {
        }

    private:
        token _start;
    };

    /**
     * Represents the type of an expression in the parse tree.
     */
    enum expression_type
    {
        EXPRESSION_NONE = 0,
        EXPRESSION_OR,
        EXPRESSION_AND,
        EXPRESSION_CMP,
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
        EXPRESSION_IF,
        EXPRESSION_BLOCK,
        EXPRESSION_FUNCTION,
        EXPRESSION_RANGE,
    };

    /**
     * @brief Abstract base class for expressions in the parse tree.
     */
    class expression : public parse_node
    {
    public:
        virtual ~expression() = default;

        virtual expression_type type() const = 0;
        virtual void accept(expression_visitor& v) = 0;

        /**
         * @brief Gets the type of the result of the expression. This is used by the code generator.
         */
        constexpr const value_type& result_type() const
        {
            return _result_type;
        }

        /**
         * @brief Sets the type of the result of the expression. This is done by the syntax analyzer.
         */
        inline void result_type(const value_type& v)
        {
            _result_type = v;
        }

        /**
         * @brief Gets whether the expression can fail and code is needed to jump out to an error handling block.
         * This is used by the code generator.
         */
        constexpr bool can_fail() const
        {
            return _can_fail;
        }

        /**
         * @brief Sets whether the expression can fail and code is needed to jump out to an error handling block.
         * This is set by the syntax analyzer.
         */
        void can_fail(bool v)
        {
            _can_fail = v;
        }

    protected:
        expression(const token& start);

    private:
        value_type _result_type;
        bool _can_fail;
    };

    /**
     * @brief Abstract base class of all binary expressions.
     */
    class binary_expression : public expression
    {
    public:
        const expression* left() const { return _left.get(); }
        expression* left() { return _left.get(); }
        const expression* right() const { return _right.get(); }
        expression* right() { return _right.get(); }

    protected:
        binary_expression(
            const token& start,
            std::unique_ptr<expression>&& left,
            std::unique_ptr<expression>&& right)
        : expression(start), _left(std::move(left)), _right(std::move(right))
        {
        }

        virtual ~binary_expression() = default;
        
    private:
        std::unique_ptr<expression> _left;
        std::unique_ptr<expression> _right;
    };

    enum statement_type
    {
        STATEMENT_ASSIGN = 0,
        STATEMENT_FUNCTION,
    };

    class statement_visitor;

    /**
     * @brief base class of all statements.
     */
    class statement : public parse_node
    {
    public:
        virtual ~statement() = default;

        virtual statement_type type() const = 0;
        virtual void accept(statement_visitor& v) = 0;

        /**
         * @brief Gets whether the statement evaluation can fail and the code needs to jump to an error handling block.
         * This is used by the code generator.
         */
        constexpr bool can_fail() const
        {
            return _can_fail;
        }

        /**
         * @brief Sets whether the statement can generate and error and the code needs to jump to an error handling block.
         * This is set by the syntax analyzer.
         */
        void can_fail(bool v)
        {
            _can_fail = v;
        }

    protected:
        statement(const token& start)
        : parse_node(start), _can_fail(false)
        {
        }

    private:
        bool _can_fail;
    };

    /**
     * @brief Assigns a variable to an expression.
     */
    class assign_statement : public statement
    {
    public:
        assign_statement(
            const token& start,
            const std::string& var_name,
            std::unique_ptr<expression>&& value)
        : statement(start), _var_name(var_name), _value(std::move(value))
        {
        }
        
        virtual ~assign_statement() = default;

        virtual statement_type type() const;
        virtual void accept(statement_visitor& v);

        const std::string& var_name() const
        {
            return _var_name;
        }

        expression* value()
        {
            return _value.get();
        }

        const expression* value() const
        {
            return _value.get();
        }

        void symbol(const symbol_info& sym)
        {
            _symbol = sym;
        }

        const symbol_info& symbol() const
        {
            return _symbol;
        }

    private:
        std::string _var_name;
        std::unique_ptr<expression> _value;
        symbol_info _symbol;
    };

    class param_list;

    /**
     * @brief A statement that declares a function. This is the only way to do recursive functions.
     */
    class function_statement : public statement
    {
    public:
        function_statement(
            const token& start,
            const std::string& name,
            std::unique_ptr<param_list>&& params,
            std::unique_ptr<expression>&& body,
            std::list<std::unique_ptr<param_list>>&& function_return_qualifiers,
            bool has_matrix_return_qualifier)
        :
            statement(start),
            _name(name),
            _params(std::move(params)), 
            _body(std::move(body)),
            _function_return_qualifiers(std::move(function_return_qualifiers)),
            _has_matrix_return_qualifier(has_matrix_return_qualifier)
        {
        }

        virtual ~function_statement() = default;

        const std::string& name() const { return _name; }
        const param_list& params() const { return *_params.get(); }
        param_list& params() { return *_params.get(); }
        const expression* body() const { return _body.get(); }
        expression* body() { return _body.get(); }
        bool has_matrix_return_qualifier() const { return _has_matrix_return_qualifier; }
        stdhelp::const_enumerable<param_list> function_return_qualifiers() const { return _function_return_qualifiers; }

        virtual statement_type type() const override;
        virtual void accept(statement_visitor& v) override;

        const function_builder* symbol()
        {
            return _symbol;
        }

        void symbol(const function_builder* sym)
        {
            _symbol = sym;
        }

    private:
        std::string _name;
        std::unique_ptr<param_list> _params;
        std::unique_ptr<expression> _body;
        std::list<std::unique_ptr<param_list>> _function_return_qualifiers;
        bool _has_matrix_return_qualifier;
        const function_builder* _symbol;
    };

    /**
     * @brief Interface for visitor pattern for statements used by syntax analysis and code generation.
     */
    class statement_visitor
    {
    public:
        virtual ~statement_visitor() = default;

        inline void visit(statement& s)
        {
            s.accept(*this);
        }

        virtual void visit_assign(assign_statement& s) = 0;
        virtual void visit_function(function_statement& s) = 0;
    };

    /**
     * @brief The top-level parsed program or the contents within a block expression.
     */
    class block_body
    {
    public:
        block_body(
            std::list<std::unique_ptr<statement>>&& statements,
            std::unique_ptr<expression>&& final);

        ~block_body() = default;

        inline const expression* final() const
        {
            return _final.get();
        }

        inline expression* final()
        {
            return _final.get();
        }

        stdhelp::enumerable<statement> statements()
        {
            return _statements;
        }

        stdhelp::const_enumerable<statement> statements() const
        {
            return _statements;
        }

        constexpr bool can_fail() const
        {
            return _can_fail;
        }

        void can_fail(bool v)
        {
            _can_fail = v;
        }

    private:
        std::list<std::unique_ptr<statement>> _statements;
        std::unique_ptr<expression> _final;
        bool _can_fail;
    };

    /**
     * An expression for a block of statements and a final expression enclosed in '{}'.
     */
    class block_expression : public expression
    {
    public:
        block_expression(
            const token& start,
            std::unique_ptr<block_body>&& body)
        : expression(start), _body(std::move(body))
        {
        }

        virtual ~block_expression() = default;

        virtual expression_type type() const override;
        virtual void accept(expression_visitor& v) override;

        block_body& body()
        {
            return *_body;
        }

        const block_body& body() const
        {
            return *_body;
        }

    private:
        std::unique_ptr<block_body> _body;
    };

    /**
     * Expression that branches based on a condition.
     */
    class if_expression : public expression
    {
    public:
        if_expression(
            const token& start,
            std::unique_ptr<expression>&& condition,
            std::unique_ptr<expression>&& then,
            std::unique_ptr<expression>&& else_branch)
        : 
            expression(start), 
            _condition(std::move(condition)),
            _then(std::move(then)),
            _else(std::move(else_branch))
        {
        }

        virtual ~if_expression() = default;

        virtual expression_type type() const override;
        virtual void accept(expression_visitor& v) override;

        expression* condition()
        {
            return _condition.get();
        }

        const expression* condition() const
        {
            return _condition.get();
        }

        expression* then()
        {
            return _then.get();
        }

        const expression* then() const
        {
            return _then.get();
        }

        expression* else_branch()
        {
            return _else.get();
        }

        const expression* else_branch() const
        {
            return _else.get();
        }

    private:
        std::unique_ptr<expression> _condition;
        std::unique_ptr<expression> _then;
        std::unique_ptr<expression> _else;
    };

    class param_list;

    /**
     * A parameter declaration in a function expression.
     */
    class param_decl : public parse_node
    {
    public:
        param_decl(
            const token& start,
            const std::string& name,
            bool has_matrix_qual,
            std::list<std::unique_ptr<param_list>>&& func_quals)
        :
            parse_node(start), 
            _name(name),
            _has_matrix_qualifier(has_matrix_qual), 
            _function_qualifiers(std::move(func_quals))
        {            
        }
        
        virtual ~param_decl() = default;

        const std::string& name() const
        {
            return _name;
        }

        bool has_matrix_qualifier() const
        {
            return _has_matrix_qualifier;
        }

        stdhelp::const_enumerable<param_list> function_qualifiers() const
        {
            return _function_qualifiers;
        }

        value_type to_value_type() const;

        static value_type to_value_type(
            bool has_matrix_qualifier,
            stdhelp::const_enumerable<param_list> fn_qualifiers);

    private:
        std::string _name;
        bool _has_matrix_qualifier;
        std::list<std::unique_ptr<param_list>> _function_qualifiers;
    };

    /**
     * @brief list of parameter declarations.
     */
    class param_list : public parse_node
    {
    public:
        param_list(
            const token& start,
            std::list<std::unique_ptr<param_decl>>&& params)
        : parse_node(start), _params(std::move(params))
        {
        }

        virtual ~param_list() = default;

        stdhelp::enumerable<param_decl> params()
        {
            return _params;
        }

        stdhelp::const_enumerable<param_decl> params() const
        {
            return _params;
        }

        std::vector<value_type> to_value_types() const;
    
    private:
        std::list<std::unique_ptr<param_decl>> _params;
    };

    /**
     * Expression that defines a function.
     */
    class function_expression : public expression
    {
    public:
        function_expression(
            const token& start,
            std::unique_ptr<param_list>&& params,
            std::unique_ptr<expression>&& body)
        : expression(start), _params(std::move(params)), _body(std::move(body)), _fnb(nullptr)
        {
        }

        virtual ~function_expression() = default;

        virtual expression_type type() const override;
        virtual void accept(expression_visitor& v) override;

        param_list* params()
        {
            return _params.get();
        }

        const param_list* params() const
        {
            return _params.get();
        }

        expression* body()
        {
            return _body.get();
        }

        const expression* body() const
        {
            return _body.get();
        }

        function_builder* fnb()
        {
            return _fnb;
        }

        void fnb(function_builder* v)
        {
            _fnb = v;
        }

    private:
        std::unique_ptr<param_list> _params;
        std::unique_ptr<expression> _body;
        function_builder* _fnb;
    };

    enum add_operator
    {
        ADD_OPERATOR_ADD = 0,
        ADD_OPERATOR_SUB
    };

    /**
     * An expression for addition or subtraction of two terms.
     */
    class add_expression : public binary_expression
    {
    public:
        add_expression(
            const token& start,
            add_operator op,
            std::unique_ptr<expression>&& left,
            std::unique_ptr<expression>&& right)
            : binary_expression(start, std::move(left), std::move(right)), _op(op)
        {
        }

        virtual ~add_expression() = default;

        virtual expression_type type() const override;
        virtual void accept(expression_visitor& v) override;

        add_operator op() const { return _op; }

    private:
        add_operator _op;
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
    class mul_expression : public binary_expression
    {
    public:
        mul_expression(
            const token& start,
            mul_operator op,
            std::unique_ptr<expression>&& left,
            std::unique_ptr<expression>&& right)
            : binary_expression(start, std::move(left), std::move(right)), _op(op)
        {
        }

        virtual expression_type type() const override;
        virtual void accept(expression_visitor& v) override;

        mul_operator op() const { return _op; }

    private:
        mul_operator _op;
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

    /**
     * An expression for a range of scalar values.
     */
    class range_expression : public expression
    {
    public:
        range_expression(
            const token& start,
            std::unique_ptr<expression>&& from,
            std::unique_ptr<expression>&& to)
        : expression(start), _from(std::move(from)), _to(std::move(to))
        {
        }

        virtual ~range_expression() = default;

        virtual expression_type type() const override;
        virtual void accept(expression_visitor& v) override;

        expression* from()
        {
            return _from.get();
        }

        const expression* from() const
        {
            return _from.get();
        }

        expression* to()
        {
            return _to.get();
        }

        const expression* to() const
        {
            return _to.get();
        }

    private:
        std::unique_ptr<expression> _from;
        std::unique_ptr<expression> _to;
    };

    enum unary_operator
    {
        UNARY_OPERATOR_PLUS = 0,
        UNARY_OPERATOR_NEG,
        UNARY_OPERATOR_NOT,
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
            return _info.get();
        }

        void info(const function_info* info)
        {
            if (!info)
            {
                _info.reset();
            }

            _info = std::make_unique<function_info>(*info);
        }

        const symbol_info& sym_ref() const
        {
            return _sym_ref;
        }

        void sym_ref(const symbol_info& sym)
        {
            _sym_ref = sym;
        }

    private:
        std::string _function_name;
        std::list<std::unique_ptr<expression>> _args;
        std::unique_ptr<function_info> _info;
        symbol_info _sym_ref;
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

        const symbol_info& sym_ref() const
        {
            return _sym_ref;
        }

        void sym_ref(const symbol_info& v)
        {
            _sym_ref = v;
        }
    private:
        symbol_info _sym_ref;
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
     * @brief Logical Or (||) binary expression.
     */
    class or_expression : public binary_expression
    {
    public:
        or_expression(
            const token& start, 
            std::unique_ptr<expression>&& left,
            std::unique_ptr<expression>&& right)
        : binary_expression(start, std::move(left), std::move(right))
        {
        }

        virtual ~or_expression() = default;
        virtual expression_type type() const override;
        virtual void accept(expression_visitor& v) override;
    };

    /**
     * @brief Logical And (&&) binary expression.
     */
    class and_expression : public binary_expression
    {
    public:
        and_expression(
            const token& start, 
            std::unique_ptr<expression>&& left,
            std::unique_ptr<expression>&& right)
        : binary_expression(start, std::move(left), std::move(right))
        {
        }

        virtual ~and_expression() = default;
        virtual expression_type type() const override;
        virtual void accept(expression_visitor& v) override;
    };

    enum cmp_operator
    {
        CMP_OPERATOR_EQ = 0, // '=='
        CMP_OPERATOR_NE, // '!='
        CMP_OPERATOR_LT, // '<'
        CMP_OPERATOR_LE, // '<='
        CMP_OPERATOR_GT, // '>'
        CMP_OPERATOR_GE, // '>='
    };

    /**
     * @brief Comparison expression.
     */
    class cmp_expression : public binary_expression
    {
    public:
        cmp_expression(
            const token& start,
            cmp_operator op,
            std::unique_ptr<expression>&& left,
            std::unique_ptr<expression>&& right)
        : binary_expression(start, std::move(left), std::move(right)), _op(op)
        {
        }

        virtual ~cmp_expression() = default;
        virtual expression_type type() const override;
        virtual void accept(expression_visitor& v) override;

        cmp_operator op() const
        {
            return _op;
        }

    private:
        cmp_operator _op;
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

        std::unique_ptr<block_body> parse();

        inline logger& log()
        {
            return _reader.log();
        }

    private:
        token_reader& _reader;

        bool expect(char sym);
        bool expect_keyword(keyword_value keyword);

        std::unique_ptr<expression> parse_expression();

        std::unique_ptr<block_body> parse_block_body();

        std::unique_ptr<expression> parse_or();
        std::unique_ptr<expression> parse_and();
        std::unique_ptr<expression> parse_cmp();
        std::unique_ptr<expression> parse_add();
        std::unique_ptr<expression> parse_mul();
        std::unique_ptr<expression> parse_pow();
        std::unique_ptr<expression> parse_unary();
        std::unique_ptr<expression> parse_call_or_var();
        std::unique_ptr<expression> parse_matrix();
        std::unique_ptr<expression> parse_index(std::unique_ptr<expression>&& m);
        std::unique_ptr<expression> parse_range();
        std::unique_ptr<expression> parse_if();
        std::unique_ptr<expression> parse_function();
        std::unique_ptr<expression> parse_block();

        std::unique_ptr<param_list> parse_param_list();
        std::unique_ptr<param_decl> parse_param_decl();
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

        virtual void visit_or(or_expression& expr) = 0;
        virtual void visit_and(and_expression& expr) = 0;
        virtual void visit_cmp(cmp_expression& expr) = 0;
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
        virtual void visit_range(range_expression& expr) = 0;
        virtual void visit_if(if_expression& expr) = 0;
        virtual void visit_function(function_expression& expr) = 0;
        virtual void visit_block(block_expression& expr) = 0;
    };

    /**
     * Analyzes the results of the parser for errors before code generation.
     */
    class syntax_analyzer : public expression_visitor
    {
    public:
        syntax_analyzer(logger log, scope& scope)
        : _log(log), _has_errors(false), _scope(scope)
        {
        }

        virtual ~syntax_analyzer() = default;

        bool has_errors() const
        {
            return _has_errors;
        }

        void visit_block_body(block_body& program);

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

    private:
        class statement_analyzer : public statement_visitor
        {
        public:
            statement_analyzer(logger log, scope& scope)
            : _log(log), _scope(scope), _has_errors(false)
            {
            }

            virtual void visit_assign(assign_statement& s) override;
            virtual void visit_function(function_statement& s) override;

            bool has_error() const { return _has_errors; }

        private:
            logger _log;
            bool _has_errors;
            scope& _scope;
        };

        logger _log;
        bool _has_errors;
        scope& _scope;

        void visit_logical_operator(binary_expression& expr);
    };
}

#endif /* __CALCLANG_HPP__ */