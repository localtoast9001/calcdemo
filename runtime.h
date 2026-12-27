/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file runtime.h
 * Runtime support for the calculator.
 */
#pragma once
#ifndef __CALC_RUNTIME_H__
#define __CALC_RUNTIME_H__

#include <stdint.h>
#include <stddef.h>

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

struct __delegate;

typedef union __variant
{
    double s;
    MATRIX* m;
    struct __delegate* d;
} VARIANT;

typedef double (*SCALAR_INVOKE)(struct __delegate* d, ...);
typedef MATRIX* (*MATRIX_INVOKE)(struct __delegate* d, ...);
typedef struct __delegate* (*DELEGATE_INVOKE)(struct __delegate* d, ...);

typedef union __variant_invoke
{
    SCALAR_INVOKE s;
    MATRIX_INVOKE m;
    DELEGATE_INVOKE d;
} VARIANT_INVOKE;

typedef struct __delegate_vtbl
{
    void (*dtor)(struct __delegate* d);
    VARIANT_INVOKE invoke;
} DELEGATE_VTBL;

/**
 * A Function reference with captured context.
 */
typedef struct __delegate
{
    DELEGATE_VTBL* vtbl;
    size_t ref;
    VARIANT fields[0];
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

    // Debugging support.
    DLLEXPORT void TRACE_ptr(void *p);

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

    // Delegate functions used by the generated code.
    DLLEXPORT DELEGATE* DELEGATE_alloc(DELEGATE_VTBL* vtbl, size_t field_count);
    DLLEXPORT DELEGATE* DELEGATE_copy(DELEGATE* d);
    DLLEXPORT void DELEGATE_free(DELEGATE* d);
    DLLEXPORT double* DELEGATE_ref_scalar(DELEGATE* d, size_t index);
    DLLEXPORT MATRIX** DELEGATE_ref_matrix(DELEGATE* d, size_t index);
    DLLEXPORT DELEGATE** DELEGATE_ref_delegate(DELEGATE* d, size_t index);

    // Series functions.
    DLLEXPORT double sum(MATRIX* range, DELEGATE* func);
    DLLEXPORT double product(MATRIX* range, DELEGATE* func);

    // Functional programming primitives.
    DLLEXPORT double reduce(MATRIX* m, DELEGATE* f, double def);
    DLLEXPORT MATRIX* rreduce(MATRIX* m, DELEGATE* f, MATRIX* def);
    DLLEXPORT MATRIX* creduce(MATRIX* m, DELEGATE* f, MATRIX* def);
    DLLEXPORT double any(MATRIX* m, DELEGATE* f);
    DLLEXPORT MATRIX* filter(MATRIX* m, DELEGATE* f);
    DLLEXPORT MATRIX* foreach(MATRIX* m, DELEGATE* f);
    DLLEXPORT MATRIX* _for(double r, double c, DELEGATE* f);

#ifdef __cplusplus
} // extern "C"
#endif

#endif /* __CALC_RUNTIME_H__ */