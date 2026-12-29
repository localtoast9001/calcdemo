/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file scope.cpp
 * Implementation of the scope class.
 */
#include "calclang.hpp"

using namespace std;
using namespace calc;

void scope::init(const library& lib)
{
    _lib = &lib;
    for (auto& p : lib.functions())
    {
        auto fn_info = p.second.get();
        symbol_info info(
            fn_info->extern_symbol(),
            SYMBOL_TYPE_EXTERN, 
            value_type(fn_info->signature(), true));
        _symbols[p.first] = info;
    }

    for (auto& c : lib.constants())
    {
        symbol_info sym(
            c.first,
            SYMBOL_TYPE_CONSTANT,
            value_type_primitive::VALUE_TYPE_SCALAR);
        _symbols[c.first] = sym;
    }
}

const symbol_info* scope::find(const std::string& name, const scope*& owning_scope) const
{
    owning_scope = this;
    while (owning_scope)
    {
        auto it = owning_scope->_symbols.find(name);
        if (it != owning_scope->_symbols.end())
        {
            return &it->second;
        }

        owning_scope = owning_scope->_parent;
    }

    return nullptr;
}

bool scope::define(const std::string& name, const symbol_info& sym)
{
    if (_symbols.find(name) != _symbols.end())
    {
        return false;
    }

    _symbols[name] = sym;
    return true;
}

scope* scope::start_child_scope(function_builder* fn)
{
    auto ptr = make_unique<scope>(*this);
    auto result = ptr.get();
    result->_current_function = fn ? fn : _current_function;
    result->_name_qualifier = fn ? string() :
        _name_qualifier + "$" + to_string(_child_scopes.size());
    _child_scopes.push_back(std::move(ptr));
    return result;
}


bool scope::find_function(
    const symbol_info& sym, 
    const function_builder*& fnb, 
    const function_info*& finfo) const
{
    fnb = nullptr;
    finfo = nullptr;
    switch (sym.type())
    {
        case SYMBOL_TYPE_GLOBAL:
        {
            for (auto fn : _module.functions())
            {
                if (sym.name() == fn->full_name())
                {
                    fnb = fn;
                    return true;
                }
            }
        } break;
        case SYMBOL_TYPE_EXTERN:
        {
            if (_lib)
            {
                for (auto& pair : _lib->functions())
                {
                    if (pair.second->extern_symbol() == sym.name())
                    {
                        finfo = pair.second.get();
                        return true;
                    }
                }
            }
        } break;
        default:
            break;
    }

    return false;
}