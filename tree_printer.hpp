/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file tree_printer.hpp
 * A utility to print a tree structure to the console.
 */
#pragma once

#ifndef __TREE_PRINTER_HPP__
#define __TREE_PRINTER_HPP__

#include <ostream>
#include <list>

/**
 * @brief helper to print a tree of information to the console or text file.
 */
class tree_printer
{
public:
    tree_printer(std::ostream& os)
    : _os(os)
    {
    }

    ~tree_printer() = default;

    void print_node(const std::string_view& text);
    void begin_child_nodes();
    void set_last_child_node();
    void end_child_nodes();

private:
    std::ostream& _os;
    std::list<bool> _indent_bars;

    void print_indent();
};

#endif /* __TREE_PRINTER_HPP__ */