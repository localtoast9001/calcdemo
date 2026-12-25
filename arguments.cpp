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
    bool result = inner_parse(argc, argv);
    if (!result)
    {
        print_usage();
    }

    return result;
}

bool arguments::inner_parse(int argc, const char* argv[])
{
    if (argc < 2)
    {
        _interactive = true;
        _path.clear();
        return true;
    }

    _interactive = false;
    string help_arg = argv[1];
    if (help_arg == "-?" || help_arg == "--help")
    {
        return false;
    }

    for (int i = 1; i < argc - 1; i++)
    {
        string arg = argv[i];
        if (arg == "-ll")
        {
            i++;
            if (i >= argc - 1)
            {
                return false;
            }

            _ll = argv[i];
        }
        else
        {
            return false;
        }
    }

    _path = argv[argc - 1];
    return true;
}

void arguments::print_usage()
{
    cerr << "calcdemo - demo calculator using LLVM." << endl;
    cerr << "Usage:" << endl;
    cerr << "calcdemo [Options] [path | --]" << endl;
    cerr << "Options:" << endl;
    cerr << "  -ll <path.ll>: emit LLVM IR to a file with the given path." << endl;
    cerr << "  path: path to the input source file. Specify -- to use stdin." << endl;
    cerr << "If the path is not specified, the program will run interactively." << endl;
}