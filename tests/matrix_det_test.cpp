#include "calcdemo.hpp"
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <iostream>

bool check_determinant(uint32_t rows, uint32_t cols,
                       std::initializer_list<double> values, double expected)
{
    // BEGIN:VIBES
    MATRIX* matrix = MATRIX_alloc(rows, cols);
    size_t index = 0;
    for (double value : values)
    {
        matrix->data[index++] = value;
    }

    CALC_clear_failure();
    const double result = MATRIX_det(matrix);
    bool ok = !CALC_failed() &&
        (expected == 0.0 ? result == 0.0 :
         std::abs(result - expected) <= 1e-10 * std::abs(expected));
    index = 0;
    for (double value : values)
    {
        ok = ok && matrix->data[index++] == value;
    }
    MATRIX_free(matrix);
    if (!ok)
    {
        std::cerr << "Unexpected determinant or modified input: " << result
                  << ", expected " << expected << '\n';
    }
    return ok;
    // END:VIBES
}

bool check_inverse(uint32_t n, std::initializer_list<double> values,
                   std::initializer_list<double> expected)
{
    // BEGIN:VIBES
    MATRIX* matrix = MATRIX_alloc(n, n);
    size_t index = 0;
    for (double value : values)
    {
        matrix->data[index++] = value;
    }

    CALC_clear_failure();
    MATRIX* inverse = MATRIX_inv(matrix);
    bool ok = inverse && inverse != matrix && !CALC_failed() &&
        inverse->rows == n && inverse->cols == n;
    index = 0;
    for (double value : expected)
    {
        if (inverse && (!std::isfinite(inverse->data[index]) ||
            std::abs(inverse->data[index] - value) > 1e-10 * std::max(1.0, std::abs(value))))
        {
            ok = false;
        }
        ++index;
    }
    index = 0;
    for (double value : values)
    {
        if (matrix->data[index++] != value)
        {
            ok = false;
        }
    }
    if (!ok)
    {
        std::cerr << "Unexpected inverse or modified input\n";
    }
    if (inverse != matrix)
    {
        MATRIX_free(inverse);
    }
    MATRIX_free(matrix);
    return ok;
    // END:VIBES
}

int main()
{
    // BEGIN:VIBES
    bool ok = true;
    ok = check_determinant(1, 1, {7}, 7) && ok;
    ok = check_determinant(2, 2, {1, 2, 3, 4}, -2) && ok;
    ok = check_determinant(2, 2, {0, 2, 3, 4}, -6) && ok;
    ok = check_determinant(3, 3, {6, 1, 1, 4, -2, 5, 2, 8, 7}, -306) && ok;
    ok = check_determinant(3, 3, {1, 2, 3, 2, 4, 6, 3, 1, 1}, 0) && ok;
    ok = check_determinant(2, 2, {1e-20, 1, 1, 1}, -1) && ok;
    ok = check_determinant(2, 2, {1e-20, 0, 0, 2}, 2e-20) && ok;

    ok = check_inverse(1, {4}, {0.25}) && ok;
    ok = check_inverse(2, {4, 7, 2, 6}, {0.6, -0.7, -0.2, 0.4}) && ok;
    ok = check_inverse(2, {0, 2, 3, 4}, {-2.0 / 3.0, 1.0 / 3.0, 0.5, 0}) && ok;
    ok = check_inverse(3, {1, 2, 3, 0, 1, 4, 5, 6, 0},
                       {-24, 18, 5, 20, -15, -4, -5, 4, 1}) && ok;
    ok = check_inverse(2, {1e-200, 0, 0, 1e-200}, {1e200, 0, 0, 1e200}) && ok;

    MATRIX* singular = MATRIX_alloc(2, 2);
    singular->data[0] = 1;
    singular->data[1] = 2;
    singular->data[2] = 2;
    singular->data[3] = 4;
    CALC_clear_failure();
    MATRIX* inverse = MATRIX_inv(singular);
    if (inverse || !CALC_failed())
    {
        std::cerr << "Singular matrix did not report an error\n";
        ok = false;
    }
    MATRIX_free(inverse);
    MATRIX_free(singular);

    MATRIX* non_square = MATRIX_alloc(2, 3);
    CALC_clear_failure();
    MATRIX_det(non_square);
    if (!CALC_failed())
    {
        std::cerr << "Non-square matrix did not report an error\n";
        ok = false;
    }
    CALC_clear_failure();
    inverse = MATRIX_inv(non_square);
    if (inverse || !CALC_failed())
    {
        std::cerr << "Non-square inverse did not report an error\n";
        ok = false;
    }
    MATRIX_free(inverse);
    MATRIX_free(non_square);
    CALC_clear_failure();
    MATRIX_det(nullptr);
    if (!CALC_failed())
    {
        std::cerr << "Null matrix did not report an error\n";
        ok = false;
    }
    CALC_clear_failure();
    inverse = MATRIX_inv(nullptr);
    if (inverse || !CALC_failed())
    {
        std::cerr << "Null inverse did not report an error\n";
        ok = false;
    }
    MATRIX_free(inverse);
    CALC_clear_failure();
    return ok ? 0 : 1;
    // END:VIBES
}
