/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file program.hpp
 * Global declarations for the program.
 */
#pragma once
#ifndef __PROGRAM_HPP__
#define __PROGRAM_HPP__

#include "calcdemo.hpp"

/**
 * @brief Program arguments.
 */
class arguments
{
public:
    arguments()
    : _interactive(false)
    {
    }

    ~arguments() = default;

    bool parse(int argc, const char* argv[]);

    constexpr bool interactive() const { return _interactive; }
    constexpr const std::string& path() const { return _path; }
    constexpr const std::string& ll() const { return _ll; }

private:
    bool _interactive;
    std::string _path;
    std::string _ll;

    void print_usage();
    bool inner_parse(int argc, const char* argv[]);
};

void message_log(const calc::source_location& loc, const std::string& text);
bool run(
    const calc::source_location& loc, 
    std::istream& program,
    const std::string& ll);
bool run_parsed(
    calc::block_body& root, 
    const std::string& ll);
void print_parsed(calc::block_body& root);
llvm::Function* gen_calc_main(
    calc::library& lib,
    calc::block_body& root,
    calc::module_builder& mb,
    llvm::LLVMContext& context,
    llvm::Module& module,
    llvm::IRBuilder<>& builder);


#endif /* __PROGRAM_HPP__ */