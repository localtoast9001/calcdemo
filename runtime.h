/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file runtime.h
 * Runtime support for the calculator.
 */
#pragma once
#ifndef __CALC_RUNTIME_H__
#define __CALC_RUNTIME_H__

#include <stdint.h>

#ifdef _WIN32
#define DLLEXPORT __declspec(dllexport)
#else
#define DLLEXPORT
#endif

/**
 * Internal representation of a matrix.
 */
typedef struct __matrix
{
    uint32_t rows;
    uint32_t cols;
    double data[0];
} MATRIX;

/**
 * A Function reference with captured context.
 */
typedef struct __delegate
{
    void* (*fn)();
    void* context;
} DELEGATE;

#ifdef __cplusplus
extern "C" 
{
#endif

    // Error tracking.
    DLLEXPORT int CALC_failed();
    DLLEXPORT void CALC_fail(const char* message);
    DLLEXPORT void CALC_clear_failure();
    DLLEXPORT const char* CALC_get_failure();

    // Supplemental scalar functions not available in the C runtime.

    DLLEXPORT double ln(double x);
    DLLEXPORT double sq(double x);
    DLLEXPORT double rad(double x);
    DLLEXPORT double deg(double x);
    DLLEXPORT double logn(double x, double y);

    // Matrix functions used internally by the generated code.

    DLLEXPORT MATRIX* MATRIX_alloc(uint32_t rows, uint32_t cols);
    DLLEXPORT void MATRIX_free(MATRIX* m);
    DLLEXPORT double MATRIX_get(MATRIX* m, uint32_t row, uint32_t col);
    DLLEXPORT void MATRIX_set(MATRIX* m, uint32_t row, uint32_t col, double value);
    DLLEXPORT MATRIX* MATRIX_copy(MATRIX* m);

    DLLEXPORT MATRIX* MATRIX_add(MATRIX* left, MATRIX* right);
    DLLEXPORT MATRIX* MATRIX_adds(MATRIX* left, double right);
    DLLEXPORT MATRIX* MATRIX_sub(MATRIX* left, MATRIX* right);
    DLLEXPORT MATRIX* MATRIX_subs(MATRIX* left, double right);
    DLLEXPORT MATRIX* MATRIX_ssub(double left, MATRIX* right);
    DLLEXPORT MATRIX* MATRIX_neg(MATRIX* m);
    DLLEXPORT MATRIX* MATRIX_mul(MATRIX* left, MATRIX* right);
    DLLEXPORT MATRIX* MATRIX_muls(MATRIX* left, double right);
    DLLEXPORT MATRIX* MATRIX_divs(MATRIX* left, double right);

    // Matrix functions exposed to the calculator language.
    DLLEXPORT double MATRIX_det(MATRIX* m);
    DLLEXPORT MATRIX* MATRIX_transpose(MATRIX* m);
    DLLEXPORT MATRIX* MATRIX_inv(MATRIX* m);
    DLLEXPORT MATRIX* MATRIX_id(double x);
    DLLEXPORT MATRIX* MATRIX_row(MATRIX* m, double index);
    DLLEXPORT MATRIX* MATRIX_col(MATRIX* m, double index);
    DLLEXPORT MATRIX* MATRIX_zero(MATRIX* m, double r, double c);
    DLLEXPORT double MATRIX_rows(MATRIX* m);
    DLLEXPORT double MATRIX_cols(MATRIX* m);
    DLLEXPORT MATRIX* MATRIX_augment(MATRIX* m1, MATRIX* m2);
    DLLEXPORT MATRIX* MATRIX_ref(MATRIX* m);
    DLLEXPORT MATRIX* MATRIX_rref(MATRIX* m);
    DLLEXPORT MATRIX* MATRIX_rswap(MATRIX* m, double r1, double r2);
    DLLEXPORT MATRIX* MATRIX_multr(MATRIX* m, double r, double x);
    DLLEXPORT MATRIX* MATRIX_mradd(MATRIX* m, double x, double r1, double r2);


#ifdef __cplusplus
} // extern "C"
#endif

#endif /* __CALC_RUNTIME_H__ */