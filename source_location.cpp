/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 */

#include "calcdemo.hpp"

using namespace calc;
using namespace std;

std::string source_location::to_string() const
{
    return _file + ":" + std::to_string(_line) + ":" + std::to_string(_column);
}
