/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file parser.cpp
 * Implementation of the parser class.
 */
#include "calclang.hpp"
#include <list>

using namespace std;
using namespace calc;

parser::parser(token_reader& reader)
: _reader(reader)
{
}

unique_ptr<block_body> parser::parse()
{
    auto result = parse_block_body();
    if (!result)
    {
        return nullptr;
    }

    // expect the end.
    auto tok = _reader.peek();
    if (tok)
    {
        log()(tok->location(), "Expected end of file.");
        return nullptr;
    }

    return result;
}

unique_ptr<expression> parser::parse_expression()
{
    auto tok = _reader.peek();
    if (!tok)
    {
        log()(_reader.loc(), "Unexpected end of file.");
        return nullptr;
    }

    if (tok->type() == token_type::TOKEN_KEYWORD)
    {
        switch (tok->keyword())
        {
            case keyword_value::KEYWORD_FUNCTION:
                return parse_function();
            case keyword_value::KEYWORD_IF:
                return parse_if();
            default:
                log()(tok->location(), "unexpected keyword " + tok->text());
                return nullptr;
        }
    }
    else if (tok->is_symbol('{'))
    {
        return parse_block();
    }

    return parse_or();
}

unique_ptr<expression> parser::parse_or()
{
    auto left = parse_and();
    if (!left)
    {
        return nullptr;
    }

    auto tok = _reader.peek();
    while (tok && tok->is_symbol("||"))
    {
        _reader.read();

        auto right = parse_and();
        if (!right)
        {
            return nullptr;
        }

        auto or_node = make_unique<or_expression>(
            left->start(),
            std::move(left),
            std::move(right));
        left = unique_ptr<expression>(or_node.release(), or_node.get_deleter());
        tok = _reader.peek();
    }

    return left;
}

unique_ptr<expression> parser::parse_and()
{
    auto left = parse_cmp();
    if (!left)
    {
        return nullptr;
    }

    auto tok = _reader.peek();
    while (tok && tok->is_symbol("&&"))
    {
        _reader.read();
        auto right = parse_cmp();
        if (!right)
        {
            return nullptr;
        }

        auto and_node = make_unique<and_expression>(
            left->start(),
            std::move(left),
            std::move(right));
        left = unique_ptr<expression>(and_node.release(), and_node.get_deleter());
        tok = _reader.peek();
    }

    return left;
}

bool is_cmp(const token& tok, cmp_operator& out)
{
    if (tok.is_symbol("=="))
    {
        out = cmp_operator::CMP_OPERATOR_EQ;
        return true;
    }

    if (tok.is_symbol("!="))
    {
        out = cmp_operator::CMP_OPERATOR_NE;
        return true;
    }

    if (tok.is_symbol('<'))
    {
        out = cmp_operator::CMP_OPERATOR_LT;
        return true;
    }

    if (tok.is_symbol("<="))
    {
        out = cmp_operator::CMP_OPERATOR_LE;
        return true;
    }

    if (tok.is_symbol('>'))
    {
        out = cmp_operator::CMP_OPERATOR_GT;
        return true;
    }

    if (tok.is_symbol(">="))
    {
        out = cmp_operator::CMP_OPERATOR_GE;
        return true;
    }

    return false;
}

unique_ptr<expression> parser::parse_cmp()
{
    auto left = parse_add();
    if (!left)
    {
        return nullptr;
    }

    auto tok = _reader.peek();
    cmp_operator op = cmp_operator::CMP_OPERATOR_EQ;
    while (tok && is_cmp(*tok, op))
    {
        _reader.read();

        auto right = parse_add();
        if (!right)
        {
            return nullptr;
        }

        auto cmp_node = make_unique<cmp_expression>(
            left->start(),
            op,
            std::move(left),
            std::move(right));
        left = unique_ptr<expression>(cmp_node.release(), cmp_node.get_deleter());
        tok = _reader.peek();
    }

    return left;
}

unique_ptr<expression> parser::parse_add()
{
    auto left = parse_mul();
    if (!left)
    {
        return nullptr;
    }

    auto tok = _reader.peek();
    while (tok && (tok->is_symbol('-') || tok->is_symbol('+')))
    {
        add_operator op = tok->is_symbol('-') ?
            add_operator::ADD_OPERATOR_SUB :
            add_operator::ADD_OPERATOR_ADD;
        
        _reader.read();
        auto right = parse_mul();
        if (!right)
        {
            return nullptr;
        }

        auto add_node = make_unique<add_expression>(
            left->start(),
            op,
            std::move(left),
            std::move(right));
        left = unique_ptr<expression>(add_node.release(), add_node.get_deleter());

        tok = _reader.peek();
    }

    return left;
}

unique_ptr<expression> parser::parse_mul()
{
    auto left = parse_range();
    if (!left)
    {
        return nullptr;
    }

    auto tok = _reader.peek();
    while (tok && (tok->is_symbol('*') || tok->is_symbol('/') || tok->is_symbol('%')))
    {
        mul_operator op = mul_operator::MUL_OPERATOR_MUL;
        char sym = *tok->text().begin();
        switch (sym)
        {
            case '/':
                op = mul_operator::MUL_OPERATOR_DIV;
                break;
            case '%':
                op = mul_operator::MUL_OPERATOR_MOD;
                break;
        }
        
        _reader.read();
        auto right = parse_range();
        if (!right)
        {
            return nullptr;
        }

        auto mul_node = make_unique<mul_expression>(
            left->start(),
            op,
            std::move(left),
            std::move(right));
        left = unique_ptr<expression>(mul_node.release(), mul_node.get_deleter());

        tok = _reader.peek();
    }

    return left;
}

unique_ptr<expression> parser::parse_pow()
{
    auto base = parse_unary();
    if (!base)
    {
        return nullptr;
    }

    auto tok = _reader.peek();
    if (!tok || !tok->is_symbol('^'))
    {
        return base;
    }

    _reader.read(); // read '^'
    auto exponent = parse_unary();
    if (!exponent)
    {
        return nullptr;
    }

    // look for ...^T and represent it as a transpose expression.
    if (exponent->type() == expression_type::EXPRESSION_VAR)
    {
        const var_expression* exp_var = static_cast<const var_expression*>(exponent.get());
        if (exp_var->identifier() == "T")
        {
            return make_unique<transpose_expression>(base->start(), std::move(base));
        }
    }

    // look for ...^-1 and represent it as an inverse expression.
    if (exponent->type() == expression_type::EXPRESSION_UNARY)
    {
        // look for neg unary operator.
        const unary_expression* exp_unary = static_cast<const unary_expression*>(exponent.get());
        if (exp_unary->op() == unary_operator::UNARY_OPERATOR_NEG)
        {
            if (exp_unary->operand()->type() == expression_type::EXPRESSION_LITERAL)
            {
                const literal_expression* exp_value = static_cast<const literal_expression*>(exp_unary->operand());
                // look for 1 by itself instead of comparing floating point values or allowing 1.0 01.00 etc...
                if (exp_value->start().text() == "1")
                {
                    return make_unique<inv_expression>(base->start(), std::move(base));
                }
            }
        }
    }

    // Anything else was parsed as a power expression.
    return make_unique<pow_expression>(
        base->start(),
        std::move(base),
        std::move(exponent));
}

unique_ptr<expression> parser::parse_unary()
{
    auto start = _reader.peek();
    if (!start)
    {
        log()(_reader.loc(), "error: unexpected end of stream.");
        return nullptr;
    }

    unique_ptr<token> tok;

    if (start->is_symbol('+') || start->is_symbol('-') || start->is_symbol('!'))
    {
        unary_operator op;
        char op_char = start->text()[0];
        switch (op_char)
        {
            case '-':
                op = unary_operator::UNARY_OPERATOR_NEG;
                break;
            case '!':
                op = unary_operator::UNARY_OPERATOR_NOT;
                break;
            default:
                op = unary_operator::UNARY_OPERATOR_PLUS;
        }

        _reader.read();
        auto inner = parse_unary();
        if (!inner)
        {
            return nullptr;
        }

        auto unary_node = make_unique<unary_expression>(*start, op, std::move(inner));
        return unique_ptr<expression>(unary_node.release(), unary_node.get_deleter());
    }

    unique_ptr<expression> value = nullptr;
    if (start->is_symbol('('))
    {
        _reader.read();

        value = parse_expression();
        if (!value)
        {
            return nullptr;
        }

        if (!expect(')'))
        {
            return nullptr;
        }
    }
    else if (start->is_symbol('['))
    {
        value = parse_matrix();
    }
    else if (start->type() == token_type::TOKEN_IDENTIFIER)
    {
        value = parse_call_or_var();
    }
    else if (start->type() == token_type::TOKEN_NUMBER)
    {
        auto lit_node = make_unique<literal_expression>(*start, start->value());
        _reader.read();
        value = unique_ptr<expression>(lit_node.release(), lit_node.get_deleter());
    }
    else
    {
        log()(start->location(), "error: unexpected token.");
    }

    if (!value)
    {
        return nullptr;
    }

    tok = _reader.peek();
    while (tok && tok->is_symbol('['))
    {
        auto m = std::move(value);
        value = parse_index(std::move(m));

        tok = _reader.peek();
    }

    return value;
}

unique_ptr<expression> parser::parse_call_or_var()
{
    auto start = _reader.read();
    
    auto tok = _reader.peek();
    if (!tok || !tok->is_symbol('('))
    {
        return make_unique<var_expression>(*start);
    }

    _reader.read(); // read '('

    list<unique_ptr<expression>> args;

    tok = _reader.peek();
    while (tok && !tok->is_symbol(')'))
    {
        auto arg = parse_expression();
        if (!arg)
        {
            return nullptr;
        }

        args.push_back(std::move(arg));

        tok = _reader.peek();
        if (tok && tok->is_symbol(','))
        {
            _reader.read();
            tok = _reader.peek();
        }
        else
        {
            break;
        }
    }

    if (!expect(')'))
    {
        return nullptr;
    }

    return make_unique<call_expression>(
        *start,
        start->text(),
        std::move(args));
}

unique_ptr<expression> parser::parse_matrix()
{
    auto start = _reader.read();
    auto tok = _reader.peek();
    list<matrix_expression::row> rows;
    matrix_expression::row r;
    while(tok && !tok->is_symbol(']'))
    {
        while (tok && !tok->is_symbol(';'))
        {
            auto element = parse_expression();
            if (!element)
            {
                return nullptr;
            }

            r.push_back(std::move(element));

            tok = _reader.peek();
            if (!tok || !tok->is_symbol(','))
            {
                break;
            }
            else
            {
                _reader.read();
                tok = _reader.peek();
            }
        }

        rows.push_back(std::move(r));
        if (!tok || !tok->is_symbol(';'))
        {
            break;
        }
        else
        {
            _reader.read();
            tok = _reader.peek();
        }
    }

    if (!expect(']'))
    {
        return nullptr;
    }

    return make_unique<matrix_expression>(
        *start, 
        std::move(rows));
}

unique_ptr<expression> parser::parse_index(unique_ptr<expression>&& m)
{
    auto tok = _reader.read(); // always '['
    tok = _reader.peek();

    list<unique_ptr<expression>> indices;
    while (tok && !tok->is_symbol(']'))
    {
        auto index = parse_expression();
        if (!index)
        {
            return nullptr;
        }

        indices.push_back(std::move(index));
        tok = _reader.peek();
        if (tok && tok->is_symbol(','))
        {
            _reader.read();
            tok = _reader.peek();
        }
        else
        {
            break;
        }
    }

    if (!expect(']'))
    {
        return nullptr;
    }

    return make_unique<index_expression>(
        m->start(), 
        std::move(m),
        std::move(indices));
}

std::unique_ptr<expression> parser::parse_range()
{
    auto from = parse_pow();
    if (!from)
    {
        return nullptr;
    }

    auto tok = _reader.peek();
    if (tok && tok->is_symbol(':'))
    {
        _reader.read();
        auto to = parse_pow();
        if (!to)
        {
            return nullptr;
        }

        return make_unique<range_expression>(
            from->start(),
            std::move(from),
            std::move(to));
    }

    return from;
}

std::unique_ptr<expression> parser::parse_if()
{
    auto start = _reader.peek();
    if (!expect_keyword(keyword_value::KEYWORD_IF))
    {
        return nullptr;
    }

    if (!expect('('))
    {
        return nullptr;
    }

    auto condition = parse_expression();
    if (!condition)
    {
        return nullptr;
    }

    if (!expect(')'))
    {
        return nullptr;
    }

    auto then = parse_expression();
    if (!then)
    {
        return nullptr;
    }

    if (!expect_keyword(keyword_value::KEYWORD_ELSE))
    {
        return nullptr;
    }

    auto else_branch = parse_expression();
    if (!else_branch)
    {
        return nullptr;
    }

    return make_unique<if_expression>(
        *start,
        std::move(condition),
        std::move(then),
        std::move(else_branch));
}

std::unique_ptr<expression> parser::parse_function()
{
    auto start = _reader.peek();
    if (!expect_keyword(keyword_value::KEYWORD_FUNCTION))
    {
        return nullptr;
    }

    auto params = parse_param_list();
    if (!params)
    {
        return nullptr;
    }

    auto body = parse_expression();
    if (!body)
    {
        return nullptr;
    }

    return make_unique<function_expression>(
        *start,
        std::move(params),
        std::move(body));
}

unique_ptr<param_list> parser::parse_param_list()
{
    auto start = _reader.peek();
    if (!expect('('))
    {
        return nullptr;
    }

    list<unique_ptr<param_decl>> params;

    auto tok = _reader.peek();
    while (tok && !tok->is_symbol(')'))
    {
        auto decl = parse_param_decl();
        if (!decl)
        {
            return nullptr;
        }

        params.push_back(std::move(decl));

        tok = _reader.peek();
        if (tok && tok->is_symbol(','))
        {
            _reader.read();
            tok = _reader.peek();
        }
        else
        {
            break;
        }
    }

    if (!expect(')'))
    {
        return nullptr;
    }

    return make_unique<param_list>(*start, std::move(params));
}

unique_ptr<param_decl> parser::parse_param_decl()
{
    auto id = _reader.read();
    if (!id || id->type() != token_type::TOKEN_IDENTIFIER)
    {
        log()(id ? id->location() : _reader.loc(), "Identifier expected.");
        return nullptr;
    }

    auto tok = _reader.peek();
    bool is_matrix = false;
    if (tok && tok->is_symbol('['))
    {
        _reader.read();
        is_matrix = true;
        if (!expect(']'))
        {
            return nullptr;
        }

        tok = _reader.peek();
    }

    list<unique_ptr<param_list>> fun_params;
    while (tok && tok->is_symbol('('))
    {
        auto fnp = parse_param_list();
        if (!fnp)
        {
            return nullptr;
        }

        fun_params.push_back(std::move(fnp));
        tok = _reader.peek();
    }

    return make_unique<param_decl>(*id, id->text(), is_matrix, std::move(fun_params));
}

unique_ptr<expression> parser::parse_block()
{
    auto start = _reader.peek();
    if (!expect('{'))
    {
        return nullptr;
    }

    auto body = parse_block_body();

    auto tok = _reader.peek();
    while (tok && tok->is_symbol(';'))
    {
        _reader.read();
        tok = _reader.peek();
    }

    if (!expect('}'))
    {
        return nullptr;
    }

    return make_unique<block_expression>(*start, std::move(body));
}

unique_ptr<block_body> parser::parse_block_body()
{
    list<unique_ptr<statement>> statements;

    unique_ptr<expression> expr;

    auto tok = _reader.peek();
    while (tok && !expr)
    {
        if (tok->type() == token_type::TOKEN_KEYWORD && tok->keyword() == keyword_value::KEYWORD_FUNCTION)
        {
            auto fn_start = std::move(tok);
            _reader.read();
            
            auto fn_name = _reader.read();
            if (!fn_name || fn_name->type() != token_type::TOKEN_IDENTIFIER)
            {
                log()(fn_name ? fn_name->location() : _reader.loc(), "error: identifier expected for function name.");
                return nullptr;
            }

            list<unique_ptr<param_list>> fn_return_qualifiers;
            bool has_matrix_return_qualifier = false;

            tok = _reader.peek();
            if (tok && tok->is_symbol('['))
            {
                _reader.read();
                has_matrix_return_qualifier = true;
                if (!expect(']'))
                {
                    return nullptr;
                }

                tok = _reader.peek();
            }

            unique_ptr<param_list> p_list;
            while (tok && tok->is_symbol('('))
            {
                if (p_list)
                {
                    fn_return_qualifiers.push_back(std::move(p_list));
                }

                p_list = parse_param_list();
                if (!p_list)
                {
                    return nullptr;
                }

                tok = _reader.peek();
            }

            if (!p_list)
            {
                log()(tok ? tok->location() : _reader.loc(), "'(' expected.");
                return nullptr;
            }

            auto body = parse_block();
            if (!body)
            {
                return nullptr;
            }

            // TODO: finish parsing for return type qualifiers.
            statements.push_back(make_unique<function_statement>(
                *fn_start,
                fn_name->text(),
                std::move(p_list),
                std::move(body),
                std::move(fn_return_qualifiers),
                has_matrix_return_qualifier));
        }
        else
        {
            expr = parse_expression();
            if (!expr)
            {
                return nullptr;
            }

            tok = _reader.peek();
            if (!tok || !tok->is_symbol('='))
            {
                break;
            }

            if (expr->type() != expression_type::EXPRESSION_VAR)
            {
                log()(tok->location(), "Expected variable name left of assignment operator.");
                return nullptr;
            }

            const var_expression* var_expr = static_cast<var_expression*>(expr.get());
            string var_name = var_expr->identifier();

            _reader.read(); // read '='

            auto value_expr = parse_expression();
            if (!value_expr)
            {
                return nullptr;
            }

            auto assign_st = make_unique<assign_statement>(
                expr->start(),
                var_name,
                std::move(value_expr));
            statements.push_back(std::move(assign_st));
            expr.reset();

            if (!expect(';'))
            {
                return nullptr;
            }
        }

        // allow more than one ';' between statements.
        tok = _reader.peek();
        while (tok && tok->is_symbol(';'))
        {
            _reader.read();
            tok = _reader.peek();
        }
    }

    if (!expr)
    {
        log()(tok ? tok->location() : _reader.loc(), "error: expected expression.");
        return nullptr;
    }

    return make_unique<block_body>(std::move(statements), std::move(expr));
}

bool parser::expect(char sym)
{
    auto tok = _reader.read();
    if (tok && tok->is_symbol(sym))
    {
        return true;
    }

    log()(tok ? tok->location() : _reader.loc(), "error: expected '" + string(1, sym) + "'.");
    return false;
}

bool parser::expect_keyword(keyword_value keyword)
{
    auto tok = _reader.read();
    if (tok && tok->type() == token_type::TOKEN_KEYWORD && tok->keyword() == keyword)
    {
        return true;
    }

    string expected_keyword;
    switch(keyword)
    {
        case keyword_value::KEYWORD_FUNCTION:
            expected_keyword = "function";
            break;
        case keyword_value::KEYWORD_IF:
            expected_keyword = "if";
            break;
        case keyword_value::KEYWORD_ELSE:
            expected_keyword = "else";
            break;
        default:
            log()(tok ? tok->location() : _reader.loc(), "internal error.");
            return false;
    }

    log()(tok ? tok->location() : _reader.loc(), "error: expected '" + expected_keyword + "'.");
    return false;
}