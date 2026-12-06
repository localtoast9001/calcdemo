/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file token.cpp
 * Implementation of the token class.
 */

#include "calclang.hpp"

using namespace calc;
using namespace std;

token token::identifier(const source_location& location, const std::string& text)
{
    return token(location, token_type::TOKEN_IDENTIFIER, text, 0);
}

token token::number(const source_location& location, double value, const std::string& original_text)
{
    return token(location, token_type::TOKEN_NUMBER, original_text, value);
}

token token::symbol(const source_location& location, const std::string& text)
{
    return token(location, token_type::TOKEN_SYMBOL, text, 0);
}

token token::keyword(const source_location& location, keyword_value value, const std::string& text)
{
    return token(location, token_type::TOKEN_KEYWORD, text, 0, value);
}

bool token::is_symbol(char sym) const
{
    return type() == token_type::TOKEN_SYMBOL && *text().begin() == sym;
}

bool token::is_symbol(const string& sym) const
{
    return type() == token_type::TOKEN_SYMBOL && text() == sym;
}
