/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file runtime.cpp
 * Runtime support for the calculator.
 */
#include "runtime.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <memory>
#include <string>


std::string ErrorMessage;

int CALC_failed()
{
    return !ErrorMessage.empty();
}

void CALC_fail(const char* message)
{
    CALC_clear_failure();
    ErrorMessage = message;
}
void CALC_clear_failure()
{
    ErrorMessage.clear();
}

const char* CALC_get_failure()
{
    return ErrorMessage.c_str();
}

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

MATRIX* MATRIX_alloc(uint32_t rows, uint32_t cols)
{
    if (rows == 0 || cols == 0)
    {
        return nullptr;
    }

    size_t cell_count = rows * cols;
    size_t cell_bytes = cell_count * sizeof(double);
    size_t cb = sizeof(MATRIX) + cell_bytes;
    MATRIX* m = (MATRIX*)::malloc(cb);
    m->cols = cols;
    m->rows = rows;
    memset(m->data, 0, cell_bytes);
    return m;
}

void MATRIX_free(MATRIX* m)
{
    free(m);
}

double* MATRIX_index(MATRIX* m, uint32_t row, uint32_t col)
{
    if (!m)
    {
        return nullptr;
    }

    if (row >= m->rows || col >= m->cols)
    {
        return nullptr;
    }

    return m->data + row * m->cols + col;
}

double MATRIX_get(MATRIX* m, uint32_t row, uint32_t col)
{
    auto index = MATRIX_index(m, row, col);
    if (!index)
    {
        CALC_fail("Index out of range.");
        return 0;
    }

    return *index;
}

void MATRIX_set(MATRIX* m, uint32_t row, uint32_t col, double value)
{
    auto index = MATRIX_index(m, row, col);
    if (!index)
    {
        CALC_fail("Index our of range.");
        return;
    }

    *index = value;
}

MATRIX* MATRIX_copy(MATRIX* m)
{
    MATRIX* result = MATRIX_alloc(m->rows, m->cols);
    size_t n = m->rows * m->cols;
    memcpy(result->data, m->data, n * sizeof(double));
    return result;
}

double MATRIX_det(MATRIX* m)
{
    // BEGIN:VIBES
    if (!m || m->rows == 0 || m->cols == 0)
    {
        CALC_fail("Determinant requires a non-empty matrix.");
        return 0;
    }

    if (m->rows != m->cols)
    {
        CALC_fail("Determinant can only be calculated on a square matrix.");
        return 0;
    }

    if (m->rows == 1)
    {
        return *MATRIX_index(m, 0, 0);
    }

    const size_t n = m->rows;
    if (n > std::numeric_limits<size_t>::max() / sizeof(double) / n)
    {
        CALC_fail("Matrix is too large to calculate its determinant.");
        return 0;
    }

    const size_t cell_count = n * n;
    std::unique_ptr<double, decltype(&std::free)> data(
        static_cast<double*>(std::malloc(cell_count * sizeof(double))), &std::free);
    if (!data)
    {
        CALC_fail("Unable to allocate memory for determinant.");
        return 0;
    }

    double* values = data.get();
    std::copy_n(m->data, cell_count, values);
    double determinant = 1.0;
    for (size_t col = 0; col < n; ++col)
    {
        size_t pivot = col;
        for (size_t row = col + 1; row < n; ++row)
        {
            if (std::abs(values[row * n + col]) >
                std::abs(values[pivot * n + col]))
            {
                pivot = row;
            }
        }

        if (values[pivot * n + col] == 0.0)
        {
            return 0.0;
        }

        if (pivot != col)
        {
            for (size_t c = col; c < n; ++c)
            {
                std::swap(values[col * n + c], values[pivot * n + c]);
            }
            determinant = -determinant;
        }

        const double pivot_value = values[col * n + col];
        determinant *= pivot_value;
        for (size_t row = col + 1; row < n; ++row)
        {
            const double factor = values[row * n + col] / pivot_value;
            for (size_t c = col + 1; c < n; ++c)
            {
                values[row * n + c] -= factor * values[col * n + c];
            }
        }
    }

    return determinant;
    // END:VIBES
}

MATRIX* MATRIX_transpose(MATRIX* m)
{
    MATRIX* result = MATRIX_alloc(m->cols, m->rows);
    for (unsigned src_row = 0; src_row < m->rows; src_row++)
    {
        for (unsigned src_col = 0; src_col < m->cols; src_col++)
        {
            double* src = MATRIX_index(m, src_row, src_col);
            double* dest = MATRIX_index(result, src_col, src_row);
            *dest = *src;
        }
    }

    return result;
}

MATRIX* MATRIX_inv(MATRIX* m)
{
    // BEGIN:VIBES
    if (!m || m->rows == 0 || m->cols == 0)
    {
        CALC_fail("Matrix inverse requires a non-empty matrix.");
        return nullptr;
    }
    if (m->rows != m->cols)
    {
        CALC_fail("Matrix inverse can only be calculated on a square matrix.");
        return nullptr;
    }

    const uint32_t n = m->rows;
    MATRIX* identity = MATRIX_alloc(n, n);
    for (uint32_t row = 0; row < n; ++row)
    {
        *MATRIX_index(identity, row, row) = 1.0;
    }
    MATRIX* augmented = MATRIX_augment(m, identity);
    MATRIX_free(identity);

    MATRIX* reduced = MATRIX_rref(augmented);
    MATRIX_free(augmented);
    if (!reduced)
    {
        return nullptr;
    }

    for (uint32_t row = 0; row < n; ++row)
    {
        if (*MATRIX_index(reduced, row, row) != 1.0)
        {
            MATRIX_free(reduced);
            CALC_fail("Matrix inverse cannot be calculated. It has a determinant of 0.");
            return nullptr;
        }
    }

    MATRIX* result = MATRIX_alloc(n, n);
    for (uint32_t row = 0; row < n; ++row)
    {
        for (uint32_t col = 0; col < n; ++col)
        {
            *MATRIX_index(result, row, col) = *MATRIX_index(reduced, row, n + col);
        }
    }
    MATRIX_free(reduced);
    return result;
    // END:VIBES
}

DLLEXPORT MATRIX* MATRIX_id(double x)
{
    int n = x;
    if (n <= 0)
    {
        CALC_fail("Dimensions for identity matrix must be greater than 0.");
        return nullptr;
    }

    MATRIX* result = MATRIX_alloc(n, n);
    for (unsigned r = 0; r < result->rows; r++)
    {
        for (unsigned c = 0; c < result->cols; c++)
        {
            double* dest = MATRIX_index(result, r, c);
            *dest = r == c ? 1.0 : 0.0;
        }
    }

    return result;
}

MATRIX* MATRIX_row(MATRIX* m, double index)
{
    int rn = index;
    if (rn < 0 || rn >= m->rows)
    {
        CALC_fail("Row index out of range.");
        return nullptr;
    }

    MATRIX* result = MATRIX_alloc(1, m->cols);
    for (unsigned col = 0; col < m->cols; col++)
    {
        double* src = MATRIX_index(m, rn, col);
        double* dest = MATRIX_index(result, 0, col);
        *dest = *src;
    }

    return result;
}

MATRIX* MATRIX_col(MATRIX* m, double index)
{
    int cn = index;
    if (cn < 0 || cn >= m->cols)
    {
        CALC_fail("Column index out of range.");
        return nullptr;
    }

    MATRIX* result = MATRIX_alloc(m->rows, 1);
    for (unsigned row = 0; row < m->rows; row++)
    {
        double* src = MATRIX_index(m, row, cn);
        double* dest = MATRIX_index(result, row, 0);
        *dest = *src;
    }

    return result;
}

MATRIX* MATRIX_zero(MATRIX* m, double r, double c)
{
    int rn = r;
    int cn = c;
    if (rn <= 0)
    {
        CALC_fail("Matrix must have more than 0 rows.");
        return nullptr;
    }

    if (cn <= 0)
    {
        CALC_fail("Matrix must have more than 0 columns.");
        return nullptr;
    }

    MATRIX* result = MATRIX_alloc(rn, cn);
    for (unsigned r = 0; r < result->rows; r++)
    {
        for (unsigned c = 0; c < result->cols; c++)
        {
            double* dest = MATRIX_index(result, r, c);
            *dest = 0.0;
        }
    }

    return result;
}

double MATRIX_rows(MATRIX* m)
{
    return m->rows;
}

double MATRIX_cols(MATRIX* m)
{
    return m->cols;
}

MATRIX* MATRIX_augment(MATRIX* m1, MATRIX* m2)
{
    if (m1->rows != m2->rows)
    {
        CALC_fail("Matrices to augment must have the same number of rows.");
        return nullptr;
    }

    MATRIX* result = MATRIX_alloc(m1->rows, m1->cols + m2->cols);
    for (unsigned r = 0; r < result->rows; r++)
    {
        for (unsigned c1 = 0; c1 < m1->cols; c1++)
        {
            double* s1 = MATRIX_index(m1, r, c1);
            double* d = MATRIX_index(result, r, c1);
            *d = *s1;
        }

        for (unsigned c2 = 0; c2 < m2->cols; c2++)
        {
            double* s2 = MATRIX_index(m2, r, c2);
            double* d = MATRIX_index(result, r, m1->cols + c2);
            *d = *s2;
        }
    }

    return result;
}

MATRIX* MATRIX_add(MATRIX* left, MATRIX* right)
{
    if (left->rows != right->rows ||
        left->cols != right->cols)
    {
        CALC_fail("Matrix dimensions must be the same for addition.");
        return nullptr;
    }

    MATRIX* result = MATRIX_alloc(left->rows, left->cols);
    for (int r = 0; r < result->rows; r++)
    {
        for (int c = 0; c < result->cols; c++)
        {
            double* d = MATRIX_index(result, r, c);
            double* lv = MATRIX_index(left, r, c);
            double* rv = MATRIX_index(right, r, c);
            *d = *lv + *rv;
        }
    }

    return result;
}

MATRIX* MATRIX_adds(MATRIX* left, double right)
{
    MATRIX* result = MATRIX_alloc(left->rows, left->cols);
    for (int r = 0; r < result->rows; r++)
    {
        for (int c = 0; c < result->cols; c++)
        {
            double* d = MATRIX_index(result, r, c);
            double* lv = MATRIX_index(left, r, c);
            *d = *lv + right;
        }
    }

    return result;
}

MATRIX* MATRIX_sub(MATRIX* left, MATRIX* right)
{
    if (left->rows != right->rows ||
        left->cols != right->cols)
    {
        CALC_fail("Matrix dimensions must be the same for subtraction.");
        return nullptr;
    }

    MATRIX* result = MATRIX_alloc(left->rows, left->cols);
    for (int r = 0; r < result->rows; r++)
    {
        for (int c = 0; c < result->cols; c++)
        {
            double* d = MATRIX_index(result, r, c);
            double* lv = MATRIX_index(left, r, c);
            double* rv = MATRIX_index(right, r, c);
            *d = *lv - *rv;
        }
    }

    return result;
}

MATRIX* MATRIX_subs(MATRIX* left, double right)
{
    return MATRIX_adds(left, -right);
}

MATRIX* MATRIX_ssub(double left, MATRIX* right)
{
    MATRIX* result = MATRIX_alloc(right->rows, right->cols);
    for (int r = 0; r < result->rows; r++)
    {
        for (int c = 0; c < result->cols; c++)
        {
            double* d = MATRIX_index(result, r, c);
            double* rv = MATRIX_index(right, r, c);
            *d = left - *rv;
        }
    }

    return result;
}

MATRIX* MATRIX_neg(MATRIX* m)
{
    MATRIX* result = MATRIX_alloc(m->rows, m->cols);
    for (int r = 0; r < result->rows; r++)
    {
        for (int c = 0; c < result->cols; c++)
        {
            double* mv = MATRIX_index(m, r, c);
            double* d = MATRIX_index(result, r, c);
            *d = -*mv;
        }
    }

    return result;
}

MATRIX* MATRIX_mul(MATRIX* left, MATRIX* right)
{
    if (left->cols != right->rows)
    {
        CALC_fail("Inner dimensions must match for matrix multiplication.");
        return nullptr;
    }

    MATRIX* result = MATRIX_alloc(left->rows, right->cols);
    for (int r = 0; r < result->rows; r++)
    {
        for (int c = 0; c < result->cols; c++)
        {
            double* d = MATRIX_index(result, r, c);
            double v = 0.0;
            for (int k = 0; k < left->cols; k++)
            {
                double* lv = MATRIX_index(left, r, k);
                double* rv = MATRIX_index(right, k, c);
                v += *lv * *rv;
            }

            *d = v;
        }
    }

    return result;
}

MATRIX* MATRIX_muls(MATRIX* left, double right)
{
    MATRIX* result = MATRIX_alloc(left->rows, left->cols);
    for (int r = 0; r < result->rows; r++)
    {
        for (int c = 0; c < result->cols; c++)
        {
            double* d = MATRIX_index(result, r, c);
            double* lv = MATRIX_index(left, r, c);
            *d = *lv * right;
        }
    }

    return result;
}

MATRIX* MATRIX_divs(MATRIX* left, double right)
{
    if (right == 0.0)
    {
        CALC_fail("Divide by zero.");
        return nullptr;
    }

    MATRIX* result = MATRIX_alloc(left->rows, left->cols);
    for (int r = 0; r < result->rows; r++)
    {
        for (int c = 0; c < result->cols; c++)
        {
            double* d = MATRIX_index(result, r, c);
            double* lv = MATRIX_index(left, r, c);
            *d = *lv / right;
        }
    }

    return result;
}

/**
 * @brief Computes row echelon form of matrix m.
 * @param m input matrix.
 * @return a copy of the input matrix in row echelon form.
 */
MATRIX* MATRIX_ref(MATRIX* m)
{
    // BEGIN:VIBES
    if (!m || m->rows == 0 || m->cols == 0)
    {
        CALC_fail("Row echelon form requires a non-empty matrix.");
        return nullptr;
    }

    MATRIX* result = MATRIX_copy(m);
    const size_t rows = result->rows;
    const size_t cols = result->cols;
    double* values = result->data;
    size_t pivot_row = 0;
    for (size_t col = 0; col < cols && pivot_row < rows; ++col)
    {
        size_t pivot = pivot_row;
        for (size_t row = pivot_row + 1; row < rows; ++row)
        {
            if (std::abs(values[row * cols + col]) >
                std::abs(values[pivot * cols + col]))
            {
                pivot = row;
            }
        }

        if (values[pivot * cols + col] == 0.0)
        {
            continue;
        }

        if (pivot != pivot_row)
        {
            for (size_t c = 0; c < cols; ++c)
            {
                std::swap(values[pivot_row * cols + c], values[pivot * cols + c]);
            }
        }

        const double pivot_value = values[pivot_row * cols + col];
        for (size_t row = pivot_row + 1; row < rows; ++row)
        {
            const double factor = values[row * cols + col] / pivot_value;
            values[row * cols + col] = 0.0;
            for (size_t c = col + 1; c < cols; ++c)
            {
                values[row * cols + c] -= factor * values[pivot_row * cols + c];
            }
        }
        ++pivot_row;
    }

    return result;
    // END:VIBES
}

/**
 * @brief Computes reduced row echelon form of matrix m.
 * @param m input matrix.
 * @return a copy of the input matrix in reduced row echelon form.
 */
MATRIX* MATRIX_rref(MATRIX* m)
{
    // BEGIN:VIBES
    MATRIX* result = MATRIX_ref(m);
    if (!result)
    {
        return nullptr;
    }

    const size_t rows = result->rows;
    const size_t cols = result->cols;
    double* values = result->data;
    for (size_t row = rows; row-- > 0;)
    {
        size_t col = 0;
        while (col < cols && values[row * cols + col] == 0.0)
        {
            ++col;
        }
        if (col == cols)
        {
            continue;
        }

        const double pivot = values[row * cols + col];
        for (size_t c = col + 1; c < cols; ++c)
        {
            values[row * cols + c] /= pivot;
        }
        values[row * cols + col] = 1.0;

        for (size_t upper = 0; upper < row; ++upper)
        {
            const double factor = values[upper * cols + col];
            values[upper * cols + col] = 0.0;
            for (size_t c = col + 1; c < cols; ++c)
            {
                values[upper * cols + c] -= factor * values[row * cols + c];
            }
        }
    }

    return result;
    // END:VIBES
}

MATRIX* MATRIX_rswap(MATRIX* m, double r1, double r2)
{
    int r1n = r1;
    int r2n = r2;

    if (!m || r1n < 0 || r1n >= m->rows || r2n < 0 || r2n >= m->rows)
    {
        CALC_fail("Row index out of range");
        return nullptr;
    }

    MATRIX* result = MATRIX_alloc(m->rows, m->cols);
    for (unsigned r = 0; r < result->rows; r++)
    {
        unsigned dest_r = r;
        if (r == r1n)
        {
            dest_r = r2n;
        } 
        else if (r == r2n)
        {
            dest_r = r1n;
        }

        for (unsigned c = 0; c < result->cols; c++)
        {
            double* d = MATRIX_index(result, dest_r, c);
            double* mv = MATRIX_index(m, r, c);
            *d = *mv;
        }
    }

    return result;
}

/**
 * @brief Multiply row r of matrix m with a scalar x. 
 * @param m input matrix. 
 * @param r row number starting at 0.
 * @param x scalar by which to multiply the row.
 * @return a copy of the input matrix with row r multiplied by x.
 */
MATRIX* MATRIX_multr(MATRIX* m, double r, double x)
{
    int rn = r;
    if (rn < 0 && rn >= m->rows)
    {
        CALC_fail("Row out of range.");
        return nullptr;
    }

    MATRIX* result = MATRIX_copy(m);

    double* dv = MATRIX_index(result, rn, 0);
    double* dv_end = dv + result->cols;
    for (; dv != dv_end; dv++)
    {
        *dv *= x;
    }

    return result;
}

/**
 * @brief Multiply row r1 of matrix m by scalar x and add to row r2.
 * @param m input matrix.
 * @param x the scalar by which to multiply the row.
 * @param r1 0-based index of the row to use as the source of multiplication.
 * @param r2 0-based index of the row to modify by adding the scaled row r1.
 * @return A copy of the input matrix with row r2 added with the scaled row r1.
 */
MATRIX* MATRIX_mradd(MATRIX* m, double x, double r1, double r2)
{
    int r1n = r1;
    int r2n = r2;

    if (r1n < 0 || r1n >= m->rows || r2n < 0 || r2n >= m->cols)
    {
        CALC_fail("Row index out of range.");
        return nullptr;
    }

    MATRIX* result = MATRIX_copy(m);
    double* dv = MATRIX_index(result, r2, 0);
    double* dv_end = dv + result->cols;
    double* sr1v = MATRIX_index(result, r1, 0);
    for(; dv != dv_end; dv++, sr1v++)
    {
        *dv += *sr1v * x;
    }

    return result;
}

