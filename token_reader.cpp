/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file token_reader.cpp
 * Implementation of the token_reader class.
 */
#include "calcdemo.hpp"
#include <istream>
#include <cmath>

using namespace std;
using namespace calc;

token_reader::token_reader(istream& inner)
: _inner(inner), _loc("--")
{
}

unique_ptr<token> token_reader::peek()
{
    if (_current)
    {
        // return a copy.
        return make_unique<token>(*_current);
    }

    _current = inner_read();
    return _current ? make_unique<token>(*_current) : nullptr;
}

unique_ptr<token> token_reader::read()
{
    auto tok = peek();
    _current.reset();
    return tok;
}

unique_ptr<token> token_reader::inner_read()
{
    skip_whitespace();
    int ch = _inner.peek();
    if (is_identifier_start(ch))
    {
        return read_identifier();
    }

    if (is_digit(ch))
    {
        return read_number();
    }

    if (is_symbol(ch))
    {
        return read_symbol();
    }

    // TODO: Error handling.
    return nullptr;
}

void token_reader::skip_whitespace()
{
    int ch = _inner.peek();
    while (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n')
    {
        _inner.get();
        ch = _inner.peek();
    }
}

unique_ptr<token> token_reader::read_identifier()
{
    int ch = _inner.get();
    string text;
    text.push_back((char)ch);
    ch = _inner.peek();
    while (is_identifier_char(ch))
    {
        text.push_back((char)ch);
        _inner.get();
        ch = _inner.peek();
    }

    return make_unique<token>(token::identifier(_loc, text));
}

unique_ptr<token> token_reader::read_number()
{
    long i = 0;
    int exp = 0;
    long frac = 0;
    long divisor = 1;
    bool neg_exp = false;

    int ch = _inner.get();
    string text;
    text.push_back((char)ch);

    i = ch - '0';
    ch = _inner.peek();
    while(is_digit(ch))
    {
        i *= 10;
        i += ch - '0';
        text.push_back((char)ch);
        _inner.get();
        ch = _inner.peek();
    }

    if (ch == '.')
    {
        text.push_back((char)ch);
        _inner.get();

        ch = _inner.peek();
        while (is_digit(ch))
        {
            text.push_back((char)ch);
            frac *= 10;
            frac += ch - '0';
            divisor *= 10;
            _inner.get();
            ch = _inner.peek();
        }
    }

    if (ch == 'e' || ch == 'E')
    {
        text.push_back((char)ch);
        _inner.get();

        ch = _inner.peek();
        if (ch == '-' || ch == '+')
        {
            neg_exp = ch == '-';
            text.push_back((char)ch);
            _inner.get();
            ch = _inner.peek();
        }

        while (is_digit(ch))
        {
            text.push_back((char)ch);
            exp *= 10;
            exp += ch - '0';
            _inner.get();
            ch = _inner.peek();
        }

        if (neg_exp)
        {
            exp = -exp;
        }
    }

    double value = (double)frac / (double)divisor;
    value += i;
    value *= pow(10, exp);
    return make_unique<token>(token::number(_loc, value, text));
}

unique_ptr<token> token_reader::read_symbol()
{
    int ch = _inner.get();
    string text;
    text.push_back((char)ch);
    return make_unique<token>(token::symbol(_loc, text));
}

bool token_reader::is_identifier_start(int ch)
{
    return ch == '_' || (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
}

bool token_reader::is_identifier_char(int ch)
{
    return is_identifier_start(ch) || is_digit(ch);
}

bool token_reader::is_digit(int ch)
{
    return ch >= '0' && ch <= '9';
}

bool token_reader::is_symbol(int ch)
{
    switch (ch)
    {
        case '/':
        case '+':
        case '-':
        case '^':
        case '%':
        case '*':
        case '(':
        case ')':
        case '[':
        case ']':
        case ',':
        case ';':
            return true;
        default:
            return false;
    }
}
