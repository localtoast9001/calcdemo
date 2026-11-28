/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file parser.cpp
 * Implementation of the parser class.
 */
#include "calcdemo.hpp"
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
    auto left = parse_unary();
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
        auto right = parse_unary();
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

unique_ptr<expression> parser::parse_unary()
{
    auto start = _reader.peek();
    if (!start)
    {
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

        tok = _reader.read();
        if (!tok || !tok->is_symbol(')'))
        {
            // TODO: error.
            return nullptr;
        }
    }
    else if (start->is_symbol('['))
    {
        value = parse_matrix();
    }
    else if (start->type() == token_type::TOKEN_IDENTIFIER)
    {
        value = parse_call();
    }
    else if (start->type() == token_type::TOKEN_NUMBER)
    {
        auto lit_node = make_unique<literal_expression>(*start, start->value());
        _reader.read();
        value = unique_ptr<expression>(lit_node.release(), lit_node.get_deleter());
    }
    else
    {
        // TODO: error.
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

unique_ptr<expression> parser::parse_call()
{
    auto start = _reader.read();
    
    auto tok = _reader.read();
    if (!tok || !tok->is_symbol('('))
    {
        // TODO: expect '(' error.
        return nullptr;
    }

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

    if (!tok || !tok->is_symbol(')'))
    {
        // TODO: expect ')'.
        return nullptr;
    }

    _reader.read();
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

    tok = _reader.read();
    if (!tok || !tok->is_symbol(']'))
    {
        // TODO: error.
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

    tok = _reader.read();
    if (!tok || !tok->is_symbol(']'))
    {
        return nullptr;
    }

    return make_unique<index_expression>(
        m->start(), 
        std::move(m),
        std::move(indices));
}