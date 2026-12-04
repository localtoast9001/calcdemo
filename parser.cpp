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

unique_ptr<expression> parser::parse()
{
    return parse_add();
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
    auto left = parse_pow();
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
        auto right = parse_pow();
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

    if (start->is_symbol('+') || start->is_symbol('-'))
    {
        unary_operator op = start->is_symbol('-') ?
            unary_operator::UNARY_OPERATOR_NEG :
            unary_operator::UNARY_OPERATOR_PLUS;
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

        value = parse();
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
        auto arg = parse();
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
            auto element = parse();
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
        auto index = parse();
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