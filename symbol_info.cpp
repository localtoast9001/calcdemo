/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file symbol_info.cpp
 * Implementation of the symbol_info class.
 */
#include "calclang.hpp"

using namespace std;
using namespace calc;

symbol_info::symbol_info(const symbol_info& copy)
: _name(copy._name), _type(copy._type), _data_type(copy._data_type), _capture_index(copy._capture_index)
{
}

symbol_info::symbol_info(symbol_info&& move)
: _name(std::move(move._name)), _type(move._type), _data_type(std::move(move._data_type)), _capture_index(move._capture_index)
{
}

symbol_info& symbol_info::operator=(const symbol_info& copy)
{
    _name = copy._name;
    _type = copy._type;
    _data_type = copy._data_type;
    _capture_index = copy._capture_index;
    return *this;
}

symbol_info& symbol_info::operator=(symbol_info&& move)
{
    _name = std::move(move._name);
    _type = move._type;
    _data_type = std::move(move._data_type);
    _capture_index = move._capture_index;
    return *this;
}