/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file runtime.cpp
 * Runtime support for the calculator.
 */
#include "calcdemo.hpp"
#include <cmath>

double ln(double x)
{
    return ::log(x) / ::log(M_E);
}

double sq(double x)
{
    return x * x;
}