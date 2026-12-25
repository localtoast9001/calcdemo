/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file code_printer.cpp
 * Utility to print the AST for the calc language to the console.
 */
#include "program.hpp"
#include "tree_printer.hpp"
#include <iostream>

using namespace std;
using namespace calc;

class statement_printer : public statement_visitor
{
public:
    statement_printer(tree_printer& tp)
    : _tp(tp)
    {
    }

    virtual void visit_assign(assign_statement& s) override;

    virtual void visit_function(function_statement& s) override;

private:
    tree_printer& _tp;
};

class expression_printer : public expression_visitor
{
public:
    expression_printer(tree_printer& tp)
    : expression_visitor(), _tp(tp)
    {
    }

    void visit_block_body(block_body& body);

    virtual void visit_or(or_expression& expr) override
    {
        visit_binary(expr, "or");
    }

    virtual void visit_and(and_expression& expr) override
    {
        visit_binary(expr, "and");
    }

    virtual void visit_cmp(cmp_expression& expr) override
    {
        string op;
        switch (expr.op())
        {
            case cmp_operator::CMP_OPERATOR_EQ:
                op = "==";
                break;
            case cmp_operator::CMP_OPERATOR_GE:
                op = ">=";
                break;
            case cmp_operator::CMP_OPERATOR_GT:
                op = ">";
                break;
            case cmp_operator::CMP_OPERATOR_LE:
                op = "<=";
                break;
            case cmp_operator::CMP_OPERATOR_LT:
                op = "<";
                break;
            case cmp_operator::CMP_OPERATOR_NE:
                op = "!=";
                break;
        }

        visit_binary(expr, op);
    }

    virtual void visit_add(add_expression& expr) override
    {
        string op = expr.op() == add_operator::ADD_OPERATOR_ADD ? "+" : "-";
        visit_binary(expr, op);
    }

    virtual void visit_mul(mul_expression& expr) override
    {
        char op_char = '?';
        switch(expr.op())
        {
            case mul_operator::MUL_OPERATOR_DIV:
                op_char = '/';
                break;
            case mul_operator::MUL_OPERATOR_MOD:
                op_char = '%';
                break;
            case mul_operator::MUL_OPERATOR_MUL:
                op_char = '*';
                break;
        }

        visit_binary(expr, string(1, op_char));
   }

    virtual void visit_unary(unary_expression& expr) override
    {
        char op_char = '?';
        switch (expr.op())
        {
            case unary_operator::UNARY_OPERATOR_PLUS:
                op_char = '+';
                break;
            case unary_operator::UNARY_OPERATOR_NEG:
                op_char = '-';
                break;
            case unary_operator::UNARY_OPERATOR_NOT:
                op_char = '!';
                break;
        }

        visit_unary(string(1, op_char), *expr.operand());
    }

    virtual void visit_call(call_expression& expr) override
    {
        _tp.print_node(expr.function_name());
        _tp.begin_child_nodes();
        int i = 0;
        for (auto& arg : expr.args())
        {
            if (i == expr.args().size() - 1)
            {
                _tp.set_last_child_node();
            }

            visit(*arg);
            i++;
        }

        _tp.end_child_nodes();
    }

    virtual void visit_literal(literal_expression& expr) override
    {
        stringstream ss;
        ss << expr.value();
        _tp.print_node(ss.str());
    }
    
    virtual void visit_index(index_expression& expr) override
    {
        _tp.print_node("index");
        _tp.begin_child_nodes();
        _tp.print_node("matrix");
        _tp.begin_child_nodes();
        _tp.set_last_child_node();
        visit(*expr.matrix());
        _tp.end_child_nodes();
        _tp.set_last_child_node();
        _tp.print_node("indices");
        _tp.begin_child_nodes();
        int i = 0;
        for (auto& index : expr.indices())
        {
            if (i == expr.indices().size() - 1)
            {
                _tp.set_last_child_node();
            }

            visit(*index);
            i++;
        }

        _tp.end_child_nodes();
        _tp.end_child_nodes();
    }

    virtual void visit_matrix(matrix_expression& expr) override
    {
        int row_count = expr.rows().size();
        int col_count = row_count > 0 ? expr.rows().begin()->size() : 0;
        stringstream ss;
        ss << row_count << 'x' << col_count;
        _tp.print_node(ss.str());
        _tp.begin_child_nodes();
        int row_index = 0;
        for (auto& row : expr.rows())
        {
            stringstream rss;
            rss << row_index++;
            if (row_index == expr.rows().size())
            {
                _tp.set_last_child_node();
            }

            _tp.print_node(rss.str());
            _tp.begin_child_nodes();
            int col = 0;
            for (auto& element : row)
            {
                if (col == row.size() - 1)
                {
                    _tp.set_last_child_node();
                }

                visit(*element);
                col++;
            }

            _tp.end_child_nodes();
        }

        _tp.end_child_nodes();
    }

    virtual void visit_var(var_expression& expr) override
    {
        _tp.print_node(expr.identifier());
    }

    virtual void visit_pow(pow_expression& expr) override
    {
        _tp.print_node("pow");
        _tp.begin_child_nodes();
        visit(*expr.base());
        _tp.set_last_child_node();
        visit(*expr.exponent());
        _tp.end_child_nodes();
    }

    virtual void visit_inv(inv_expression& expr) override
    {
        visit_unary("inv", *expr.operand());
    }

    virtual void visit_transpose(transpose_expression& expr) override
    {
        visit_unary("transpose", *expr.operand());
    }

    virtual void visit_range(range_expression& expr) override
    {
        visit_binary(":", *expr.from(), *expr.to());
    }

    virtual void visit_if(if_expression& expr) override
    {
        _tp.print_node("if");
        _tp.begin_child_nodes();
        visit(*expr.condition());
        visit(*expr.then());
        _tp.set_last_child_node();
        visit(*expr.else_branch());
        _tp.end_child_nodes();
    }

    virtual void visit_function(function_expression& expr) override
    {
        _tp.print_node("function");
        _tp.begin_child_nodes();

        _tp.print_node("params");
        _tp.begin_child_nodes();
        int i = 0;
        for (auto p : expr.params()->params())
        {
            if (i == expr.params()->params().size() - 1)
            {
                _tp.set_last_child_node();
            }

            _tp.print_node(p->name());
            i++;
        }

        _tp.end_child_nodes();

        _tp.set_last_child_node();
        visit(*expr.body());
        _tp.end_child_nodes();
    }

    virtual void visit_block(block_expression& expr) override
    {
        _tp.print_node("{}");
        _tp.begin_child_nodes();
        visit_block_body(expr.body());
        _tp.end_child_nodes();
    }

private:
    tree_printer& _tp;

    void visit_binary(binary_expression& expr, const string& op)
    {
        visit_binary(op, *expr.left(), *expr.right());
    }

    void visit_binary(const string_view& text, expression& a, expression& b)
    {
        _tp.print_node(text);
        _tp.begin_child_nodes();
        visit(a);
        _tp.set_last_child_node();
        visit(b);
        _tp.end_child_nodes();        
    }

    void visit_unary(const string_view& text, expression& a)
    {
        _tp.print_node(text);
        _tp.begin_child_nodes();
        _tp.set_last_child_node();
        visit(a);
        _tp.end_child_nodes();           
    }
};

void expression_printer::visit_block_body(block_body& body)
{
    statement_printer st_print(_tp);
    for (auto s : body.statements())
    {
        st_print.visit(*s);
    }

    _tp.set_last_child_node();
    visit(*body.final());
}

void statement_printer::visit_assign(assign_statement& s)
{
    stringstream ss;
    ss << s.var_name() << "=";
    _tp.print_node(ss.str());
    _tp.begin_child_nodes();
    _tp.set_last_child_node();
    expression_printer exp(_tp);
    exp.visit(*s.value());
    _tp.end_child_nodes();
}

void statement_printer::visit_function(function_statement& s)
{
    stringstream ss;
    ss << "function " << s.name();
    _tp.print_node(ss.str());
    _tp.begin_child_nodes();

    _tp.print_node("params");
    _tp.begin_child_nodes();
    int i = 0;
    for (auto p : s.params().params())
    {
        if (i == s.params().params().size() - 1)
        {
            _tp.set_last_child_node();
        }

        _tp.print_node(p->name());
    }

    _tp.end_child_nodes();

    _tp.set_last_child_node();
    expression_printer exp(_tp);
    exp.visit(*s.body());

    _tp.end_child_nodes();
}

void print_parsed(block_body& root)
{
    tree_printer tp(cout);
    expression_printer printer(tp);


    printer.visit_block_body(root);    
}


