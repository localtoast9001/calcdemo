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

double rad(double x)
{
    return x * M_PI / 180.0;
}

double deg(double x)
{
    return x * 180.0 / M_PI;
}

double logn(double x, double y)
{
    return log(y) / log(x);
}