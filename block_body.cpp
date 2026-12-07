/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file block_body.cpp
 * Implementation of the block_body class.
 */
#include "calclang.hpp"

using namespace std;
using namespace calc;

block_body::block_body(
    std::list<std::unique_ptr<statement>>&& statements,
    std::unique_ptr<expression>&& final)
:
    _statements(std::move(statements)),
    _final(std::move(final))
{
}
