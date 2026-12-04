/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 */

#include "calclang.hpp"

using namespace calc;
using namespace std;

const source_location source_location::Default("--", 1, 1);

std::string source_location::to_string() const
{
    return _file + ":" + std::to_string(_line) + ":" + std::to_string(_column);
}
