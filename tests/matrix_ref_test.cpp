#include "calcdemo.hpp"
#include <cmath>
#include <initializer_list>
#include <iostream>

bool check_form(MATRIX* (*transform)(MATRIX*), uint32_t rows, uint32_t cols,
                std::initializer_list<double> input,
                std::initializer_list<double> expected)
{
    // BEGIN:VIBES
    MATRIX* matrix = MATRIX_alloc(rows, cols);
    if (!matrix)
    {
        std::cerr << "Test matrix allocation failed\n";
        return false;
    }

    size_t index = 0;
    for (double value : input)
    {
        matrix->data[index++] = value;
    }

    CALC_clear_failure();
    MATRIX* result = transform(matrix);
    bool ok = result && result != matrix && !CALC_failed() &&
        result->rows == rows && result->cols == cols;
    index = 0;
    for (double value : expected)
    {
        if (result && (!std::isfinite(result->data[index]) ||
            std::abs(result->data[index] - value) > 1e-12))
        {
            ok = false;
        }
        ++index;
    }
    index = 0;
    for (double value : input)
    {
        if (matrix->data[index++] != value)
        {
            ok = false;
        }
    }
    if (!ok)
    {
        std::cerr << "Unexpected matrix form or modified input\n";
    }
    if (result != matrix)
    {
        MATRIX_free(result);
    }
    MATRIX_free(matrix);
    return ok;
    // END:VIBES
}

int main()
{
    // BEGIN:VIBES
    bool ok = true;
    ok = check_form(MATRIX_ref, 2, 3, {0, 2, 4, 3, 6, 9},
                   {3, 6, 9, 0, 2, 4}) && ok;
    ok = check_form(MATRIX_ref, 3, 2, {1, 2, 2, 4, 0, 1},
                   {2, 4, 0, 1, 0, 0}) && ok;
    ok = check_form(MATRIX_ref, 3, 4, {0, 0, 0, 0, 0, 2, 4, 6, 0, 1, 3, 4},
                   {0, 2, 4, 6, 0, 0, 1, 1, 0, 0, 0, 0}) && ok;
    ok = check_form(MATRIX_ref, 2, 2, {0, 0, 0, 0}, {0, 0, 0, 0}) && ok;
    ok = check_form(MATRIX_ref, 2, 2, {1e-20, 1, 0, 2}, {1e-20, 1, 0, 2}) && ok;

    ok = check_form(MATRIX_rref, 2, 3, {0, 2, 4, 3, 6, 9},
                    {1, 0, -1, 0, 1, 2}) && ok;
    ok = check_form(MATRIX_rref, 3, 2, {1, 2, 2, 4, 0, 1},
                    {1, 0, 0, 1, 0, 0}) && ok;
    ok = check_form(MATRIX_rref, 3, 4, {0, 0, 0, 0, 0, 2, 4, 6, 0, 1, 3, 4},
                    {0, 1, 0, 1, 0, 0, 1, 1, 0, 0, 0, 0}) && ok;
    ok = check_form(MATRIX_rref, 2, 2, {0, 0, 0, 0}, {0, 0, 0, 0}) && ok;
    ok = check_form(MATRIX_rref, 1, 2, {1e-20, 2e-20}, {1, 2}) && ok;
    ok = check_form(MATRIX_rref, 2, 3, {1, 2, 3, 2, 4, 6},
                    {1, 2, 3, 0, 0, 0}) && ok;

    CALC_clear_failure();
    MATRIX* result = MATRIX_ref(nullptr);
    if (result || !CALC_failed())
    {
        std::cerr << "Null matrix did not report an error\n";
        ok = false;
    }
    MATRIX_free(result);
    CALC_clear_failure();
    result = MATRIX_rref(nullptr);
    if (result || !CALC_failed())
    {
        std::cerr << "Null matrix did not report an error for rref\n";
        ok = false;
    }
    MATRIX_free(result);
    CALC_clear_failure();
    return ok ? 0 : 1;
    // END:VIBES
}
