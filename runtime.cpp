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
#include <iostream>
#include <vector>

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

/**
 * @brief allocates a new delegate.
 * @param vtbl pointer to the state vtbl.
 * @param field_count the number of captured fields.
 * @return A delegate with a single ref count and default values for the fields.
 */
DELEGATE* DELEGATE_alloc(DELEGATE_VTBL* vtbl, size_t field_count)
{
    size_t fields_cb = sizeof(VARIANT) * field_count;
    size_t cb = sizeof(DELEGATE) + fields_cb;
    DELEGATE* result = (DELEGATE*)malloc(cb);
    result->ref = 1;
    result->vtbl = vtbl;
    if (fields_cb > 0)
    {
        memset(result->fields, 0, fields_cb);
    }

    return result;
}

/**
 * @brief Adds a reference to an existing delegate.
 * @param d pointer to the delegate.
 * @return The same delegate pointer with incremented ref count.
 */
DELEGATE* DELEGATE_copy(DELEGATE* d)
{
    if (!d)
    {
        return nullptr;
    }

    d->ref++;
    return d;
}

/**
 * @brief Releases a reference to an existing delegate. On the last reference, invokes the destructor and frees the memory associated with the delegate.
 * @param d the delegate to release.
 */
void DELEGATE_free(DELEGATE* d)
{
    if (!d)
    {
        return;
    }

    if (--d->ref == 0)
    {
        d->vtbl->dtor(d);
        free(d);
    }
}

/**
 * @brief Gets a reference to the storage for a field with the given index.
 * @param d the delegate.
 * @param index the index of the field.
 * @return a pointer to the variant used for storage of the field.
 * @note This is not called directly by generated code. 
 */
VARIANT* DELEGATE_ref(DELEGATE* d, size_t index)
{
    return d->fields + index;
}

/**
 * @brief Gets a reference to the storage for a scalar field.
 * @param d the delegate.
 * @param index the index of the field.
 * @return a pointer to the storage of the field.
 */
double* DELEGATE_ref_scalar(DELEGATE* d, size_t index)
{
    return &DELEGATE_ref(d, index)->s;
}

/**
 * @brief Gets a reference to the storage for a matrix field.
 * @param d the delegate.
 * @param index the index of the field.
 * @return a pointer to the storage for the matrix pointer.
 */
MATRIX** DELEGATE_ref_matrix(DELEGATE* d, size_t index)
{
    return &DELEGATE_ref(d, index)->m;
}

/**
 * @brief Gets a reference to the storage for a delegate field.
 * @param d the delegate.
 * @param index the index of the field.
 * @return a pointer to the storage for the delegate pointer.
 */
DELEGATE** DELEGATE_ref_delegate(DELEGATE* d, size_t index)
{
    return &DELEGATE_ref(d, index)->d;
}

int range_check(
    MATRIX* range, 
    /* OUT */ double* start,
    /* OUT */ double* end,
    /* OUT */ double* inc)
{
    if (!range || range->cols != 2 || range->rows != 1)
    {
        CALC_fail("Expected a 1x2 matrix for a range.");
        return 0;
    }

    *start = MATRIX_get(range, 0, 0);
    *end = MATRIX_get(range, 0, 1);
    *inc = *end >= *start ? 1.0 : -1.0;
    return 1;
}

/**
 * @brief Sums values over a given range.
 * @param range a 1x2 matrix specifying the bounds of the range.
 * @param func a function(i) returning the value to add to the sum given the index in the range.
 * @return the sum of the values.
 * @note this function can fail if the range is invalid or the delegate call fails.
 */
double sum(MATRIX* range, DELEGATE* func)
{
    double result = 0.0;
    double start = 0;
    double end = 0;
    double inc = 0;
    if (!range_check(range, &start, &end, &inc))
    {
        return 0;
    }

    for (double i = start; inc < 0 ? i >= end : i <= end; i += inc)
    {
        double v = func->vtbl->invoke.s(func, i);
        result += v;
    }

    return result;
}

/**
 * @brief Computes the product of values returned by the given function over the given range.
 * @param range a 1x2 matrix specifying the bounds of the range.
 * @param func a function(i) returning the value to multiply to the product given the index in the range.
 * @return the product of the values.
 * @note this function can fail if the range is invalid or the delegate call fails.
 */
double product(MATRIX* range, DELEGATE* func)
{
    double result = 1.0;
    double start = 0;
    double end = 0;
    double inc = 0;
    if (!range_check(range, &start, &end, &inc))
    {
        return 0;
    }

    for (double i = start; inc < 0 ? i >= end : i <= end; i += inc)
    {
        double v = func->vtbl->invoke.s(func, i);
        result *= v;
    }

    return result;    
}

/**
 * @brief Computes a scalar reduction of all elements in matrix m by calling f(a,b) with the accumulated value a and the element b, starting with default value def.
 * @param m source matrix.
 * @param f A function of params a and b where a is the accumulated value and be is the element value from matrix m.
 * @param def the default first value passed to f for param a.
 * @return The reduced value.
 */
double reduce(MATRIX* m, DELEGATE* f, double def)
{
    double result = def;
    SCALAR_INVOKE fn = f->vtbl->invoke.s;
    for (int i = 0; i < m->rows; i++)
    {
        for (int j = 0; j < m->cols; j++)
        {
            double b = MATRIX_get(m, i, j);
            result = fn(f, result, b);
        }
    }

    return result;
}

/**
 * @brief Reduce each row of matrix _m_ by calling _f_ with the accumulated row _a_ and the row _b_, starting with the default row _def_.  
 * @param m source matrix.
 * @param f the function to accumulate a row.
 * @param def the default row passed to f for the accumulated row for the 1st row.
 * @returns A single row result of the reduction.
 */
MATRIX* rreduce(MATRIX* m, DELEGATE* f, MATRIX* def)
{
    if (def->cols != m->cols || def->rows != 1)
    {
        CALC_fail("Default row must be a single row matrix with the same number of columns as matrix m.");
        return nullptr;
    }

    MATRIX_INVOKE fn = f->vtbl->invoke.m;
    MATRIX* result = MATRIX_copy(def);
    for (int i = 0; i < m->rows; i++)
    {
        MATRIX* a = result;
        MATRIX* b = MATRIX_row(m, i);
        result = fn(f, a, b);
        MATRIX_free(a);
        MATRIX_free(b);
    }

    return result;
}

/**
 * @brief Reduce each column of matrix _m_ by calling _f_ with the accumlated column _a_ and the column _b_, starting with the default column _def_.  
 * @param m source matrix.
 * @param f the function to accumulate a column.
 * @param def the default column passed to f for the accumulated column for the 1st column.
 * @return A single column result of the reduction.
 */
MATRIX* creduce(MATRIX* m, DELEGATE* f, MATRIX* def)
{
    if (def->rows != m->rows || def->cols != 1)
    {
        CALC_fail("Default column must be a single column matrix with the same number of rows as matrix m.");
        return nullptr;
    }

    MATRIX_INVOKE fn = f->vtbl->invoke.m;
    MATRIX* result = MATRIX_copy(def);
    for (int j = 0; j < m->cols; j++)
    {
        MATRIX* a = result;
        MATRIX* b = MATRIX_col(m, j);
        result = fn(f, a, b);
        MATRIX_free(a);
        MATRIX_free(b);
    }

    return result;
}

/**
 * @brief Returns a non-zero value if any element in matrix _m_ causes function _f_ to return a non-zero value with the element as input.  
 * @param m source matrix.
 * @param f function of a scalar that satisfies the condition if it returns a value greater than zero given an element from the matrix as input.
 * @returns 1.0 if any element satisfies the condition or 0.0 if none of the elements do.
 */
double any(MATRIX* m, DELEGATE* f)
{
    SCALAR_INVOKE fn = f->vtbl->invoke.s;
    for (int i = 0; i < m->rows; i++)
    {
        for (int j = 0; j < m->cols; j++)
        {
            double x = MATRIX_get(m, i, j);
            double v = fn(f, x);
            if (v > 0.0)
            {
                return 1.0;
            }
        }
    }

    return 0.0;
}

/**
 * @brief Filter elements of single row matrix _m_, including only elements where _f_ returns a value greater than zero for that element.  
 * @note A result matrix with 0 rows or 0 columns is currently invalid, so this will error. It will also error if given a matrix with more than one row.
 * @param m the row matrix to filter.
 * @param f the filter function.
 * @return A row matrix with the filtered values.
 */
MATRIX* filter(MATRIX* m, DELEGATE* f)
{
    if (m->rows != 1)
    {
        CALC_fail("filter only works with a single row matrix.");
        return nullptr;
    }

    std::vector<double> vec;
    SCALAR_INVOKE fn = f->vtbl->invoke.s;
    for (int i = 0; i < m->cols; i++)
    {
        double v = MATRIX_get(m, 0, i);
        if (fn(f, v) != 0.0)
        {
            vec.push_back(v);
        }
    }

    if (vec.empty())
    {
        CALC_fail("No results from filter.");
        return nullptr;
    }

    MATRIX* result = MATRIX_alloc(1, vec.size());
    int col = 0;
    for(auto e : vec)
    {
        MATRIX_set(result, 0, col++, e);
    }

    return result;
}

/**
 * @brief Maps elements from matrix _m_ to new values returned by function _f_. 
 * @param m source matrix.
 * @param f the mapping function.
 * @returns a new matrix with mapped values.
 */
MATRIX* foreach(MATRIX* m, DELEGATE* f)
{
    MATRIX* result = MATRIX_alloc(m->rows, m->cols);
    SCALAR_INVOKE fn = f->vtbl->invoke.s;
    for (int i = 0; i < m->rows; i++)
    {
        for (int j = 0; j < m->cols; j++)
        {
            double src = MATRIX_get(m, i, j);
            double v = fn(f, src);
            MATRIX_set(result, i, j, v);
        }
    }

    return result;
}

/**
 * @brief Create a matrix with _r_ rows and _c_ columns with element values returned by function _f_ given row index _i_ and column index _j_.  
 * @param r the row count.
 * @param c the column count.
 * @param f the function to produce the element in the matrix given row index and column index.
 * @returns a new matrix with values returned by f.
 */
MATRIX* _for(double r, double c, DELEGATE* f)
{
    int rn = r;
    int cn = c;
    if (rn <= 0 || cn <= 0)
    {
        CALC_fail("Row and column counts must be greater than zero.");
        return nullptr;
    }

    MATRIX* result = MATRIX_alloc(rn, cn);
    if (!result)
    {
        return nullptr;
    }

    SCALAR_INVOKE fn = f->vtbl->invoke.s;
    for (int i = 0; i < rn; i++)
    {
        for (int j = 0; j < cn; j++)
        {
            double v = fn(f, (double)i, (double)j);
            MATRIX_set(result, i, j, v);
        }
    }

    return result;
}

/**
 * @brief Code generation debug helper to trace a pointer to stderr.
 * @param p the pointer to trace.
 */
void TRACE_ptr(void *p)
{
    std::cerr << std::hex << p << std::endl;
}
