/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file runtime.cpp
 * Runtime support for the calculator.
 */
#include "calcdemo.hpp"
#include <cmath>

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

double MATRIX_det(MATRIX* m)
{
    CALC_fail("Not implemented.");
    return 0;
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
    CALC_fail("Not implemented.");
    return 0;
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
