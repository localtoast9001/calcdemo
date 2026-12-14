/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file arguments.cpp
 * Implementation of the arguments class.
 */
#include "program.hpp"
#include <iostream>
#include <string>

using namespace std;

bool arguments::parse(int argc, const char* argv[])
{
    if (argc == 1)
    {
        _interactive = true;
        _path.clear();
        return true;
    }
    
    if (argc == 2)
    {
        _interactive = false;
        string arg = argv[1];
        if (arg == "-?" || arg == "--help")
        {
            print_usage();
            return false;
        }

        _path = arg;
        return true;
    }

    print_usage();
    return false;
}

void arguments::print_usage()
{
    cerr << "calcdemo - demo calculator using LLVM." << endl;
    cerr << "Usage:" << endl;
    cerr << "calcdemo [path | --]" << endl;
    cerr << "  path: path to the input source file. Specify -- to use stdin." << endl;
    cerr << "If the path is not specified, the program will run interactively." << endl;
}