/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file tree_printer.cpp
 * Implementation of the tree_printer class.
 */
#include "tree_printer.hpp"

using namespace std;

void tree_printer::print_node(const std::string_view& text)
{
    print_indent();
    _os << text << endl;
}

void tree_printer::begin_child_nodes()
{
    _indent_bars.push_back(true);
}

void tree_printer::end_child_nodes()
{
    if (!_indent_bars.empty())
    {
        _indent_bars.pop_back();
    }
}

void tree_printer::set_last_child_node()
{
    if (!_indent_bars.empty())
    {
        _indent_bars.back() = false;
    }
}

void tree_printer::print_indent()
{
    if (_indent_bars.size() == 0)
    {
        return;
    }

    string result;
    auto it = _indent_bars.begin();
    for (int i = 0; i < _indent_bars.size() - 1; i++)
    {
        result += *it ? "│" : " ";
        ++it;
    }

    result += _indent_bars.back() ? "├" : "└";

    _os << result;    
}