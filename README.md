# CALCDEMO
An LLVM front-end that does calculator functions with matrices. This was meant as a learning exercise to get familiar with the LLVM SDK and how to write an LLVM front-end.

# Building with Clang

Configure and build with the Clang preset:

```sh
cmake --preset clang
cmake --build --preset clang
```

This builds the Debug configuration with debug symbols. It requires CMake 3.21
or newer, Clang (`clang++`), and LLVM development tools including `llvm-config`
on `PATH`. To use a specific LLVM installation, set `LLVM_CONFIG_EXECUTABLE`
when configuring. Direct single-configuration CMake builds also default to
Debug; set `CMAKE_BUILD_TYPE` to select another build type.

# Usage
Launch the main executable with no arguments. The console app is interactive. Enter an expression to calculate on a line and hit _enter_. It will parse, generate LLVM IR, JIT, and evaluate the expression using exported functions. Exit the app by typing `q` and hitting _enter_.  

## Examples

**Basic arithmatic** -  
    Input:  
    ```
    (1 + 3) * 5 - (-pi/4 * 8 + 0.5)
    ```

    Output:  
    ```
    Parsed!
    -
    ├*
    │├+
    ││├1
    ││├3
    │├5
    ├+
    │├*
    ││├/
    │││├-
    ││││├pi
    │││├4
    ││├8
    │├0.5
    ; ModuleID = 'calc demo'
    source_filename = "calc demo"
    target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
    target triple = "x86_64-pc-linux-gnu"

    define double @calc_main() {
    entry:
        ret double 0x4039C87ED5110B46

    fail:                                             ; No predecessors!
        ret double 0.000000e+00
    }
    = 25.7832
    ```

**Matrix arithmatic - multiply a 1x3 matrix with a 3x2 matrix**  
    Input:  
    ```
    [1,2,3]*[4, 5; 6, 7; 8, 9]
    ```

    Output:  
    ```
    Parsed!
    *
    ├1x3
    │├0
    ││├1
    ││├2
    ││├3
    ├3x2
    │├0
    ││├4
    ││├5
    │├1
    ││├6
    ││├7
    │├2
    ││├8
    ││├9
    ; ModuleID = 'calc demo'
    source_filename = "calc demo"
    target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
    target triple = "x86_64-pc-linux-gnu"

    define ptr @calc_main() {
    entry:
    %newtmp = call ptr @MATRIX_alloc(i32 1, i32 3)
    call void @MATRIX_set(ptr %newtmp, i32 0, i32 0, double 1.000000e+00)
    call void @MATRIX_set(ptr %newtmp, i32 0, i32 1, double 2.000000e+00)
    call void @MATRIX_set(ptr %newtmp, i32 0, i32 2, double 3.000000e+00)
    %newtmp1 = call ptr @MATRIX_alloc(i32 3, i32 2)
    call void @MATRIX_set(ptr %newtmp1, i32 0, i32 0, double 4.000000e+00)
    call void @MATRIX_set(ptr %newtmp1, i32 0, i32 1, double 5.000000e+00)
    call void @MATRIX_set(ptr %newtmp1, i32 1, i32 0, double 6.000000e+00)
    call void @MATRIX_set(ptr %newtmp1, i32 1, i32 1, double 7.000000e+00)
    call void @MATRIX_set(ptr %newtmp1, i32 2, i32 0, double 8.000000e+00)
    call void @MATRIX_set(ptr %newtmp1, i32 2, i32 1, double 9.000000e+00)
    %multmp = call ptr @MATRIX_mul(ptr %newtmp, ptr %newtmp1)
    call void @MATRIX_free(ptr %newtmp)
    call void @MATRIX_free(ptr %newtmp1)
    %failedtmp = call i32 @CALC_failed()
    %failedcmp = icmp ne i32 %failedtmp, 0
    br i1 %failedcmp, label %fail, label %next

    next:                                             ; preds = %entry
    ret ptr %multmp

    fail:                                             ; preds = %entry
    ret ptr null
    }

    = 1x2 [
    40      46
    ]
    ```

**Calling Functions** -  
    Input:  
    ```
    sq(cos(pi/6)) + sq(sin(pi/6))
    ```

    Output:  
    ```
    Parsed!
    +
    ├sq
    │├cos
    ││├/
    │││├pi
    │││├6
    ├sq
    │├sin
    ││├/
    │││├pi
    │││├6
    ; ModuleID = 'calc demo'
    source_filename = "calc demo"
    target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
    target triple = "x86_64-pc-linux-gnu"

    define double @calc_main() {
    entry:
    %calltmp = call double @cos(double 0x3FE0C152382D7365)
    %calltmp1 = call double @sq(double %calltmp)
    %calltmp2 = call double @sin(double 0x3FE0C152382D7365)
    %calltmp3 = call double @sq(double %calltmp2)
    %addtmp = fadd double %calltmp1, %calltmp3
    ret double %addtmp

    fail:                                             ; No predecessors!
    ret double 0.000000e+00
    }

    = 1
    ```

# Syntax Reference

Input text is UTF-8. Whitespace is `\r`, `\n`, ` `, `\t`. Identifiers are sequences of [_A-Za-z][_A-Za-z0-9]*.  
Numbers are 64-bit real numbers expressed as a sequence of `0`-`9` followed by a `.`, an optional sequence of `0`-`9`, and an optional exponent. 

The exponent starts with `e` or `E` then an optional sign `-` or `+`, then one or more digits `0`-`9`.

*expression* ::= *add_expression*  
*add_expression* ::= [ *add_expression* ( `+` | `-` ) ] *mul_expression*  
*mul_expression* ::= [ *mul_expression* ( `*` | `/` | `%` ) ] ( *pow_expression* | *inv_expression* | *transpose_expression* )    
*pow_expression* ::= *unary_expression* [ `^` *unary_expression* ]  
*inv_expression* ::= *unary_expression* `^` `-1`  
*transpose_expression* ::= *unary_expression* `^` `T`  
*unary_expression* ::= ( ( `+` | `-` ) *unary_expression* ) | *paren_expression* | *matrix_expression* | *literal_expression* | *call_expression* | *var_expression* | *index_expression*   
*paren_expression* ::= `(` *expression* `)`  
*matrix_expression* ::= `[` _e_ | ( *array_row* [ `;` *array_row* ]* ) `]`  
*array_row* ::= _e_ | ( _expression_ [ `,` _expression_ ]* )  
*literal_expression* ::= _number_  
*call_expression* ::= _identifier_ `(` _e_ | _expression_ [ `,` _expression_ ]* `)`  
*var_expression* ::= _identifier_  
*index_expression* ::= *unary_expression* `[` *expression* [ `,` _expression_ ]* `]`

# Functions Reference
Functions return either a new scalar number or a new matrix. The same function may be implemented to return a matrix or a scalar depending on the types of the given arguments.  

## Functions Returning a Scalar Value
_sin(x)_ - Computes the sine of scalar _x_.  
_cos(x)_ - Computes the cosine of scalar _x_.  
_tan(x)_ - Computes the tangent of scalar _x_.  
_sqrt(x)_ - Computes the square root of scalar _x_.  
_ln(x)_ - Computes the natural log of scalar _x_.  
_log(x)_ - Computes log base 10 of scalar _x_.  
_floor(x)_ - Computes the floor of scalar _x_.  
_ceil(x)_ - Computes the ceiling of scalar _x_.  
_round(x)_ - Rounds the scalar _x_ to the nearest whole number.  
_sq(x)_ - Computes the square of the scalar _x_.  
_abs(x)_ - Computes the absolute value of the scalar _x_.  
_exp(x)_ - Computes the Euler number _e_ raised to the power _x_.  
_rad(x)_ - Converts _x_ degrees to radians.  
_deg(x)_ - Converts _x_ radians to degrees.  
_pow(x, y)_ - Raises _x_ to the _y_ power.  
_logn(x, y)_ - Computes the log of _y_ using base _x_.  
_det(m)_ - Computes the determinant of matrix _m_.  
_rows(m)_ - Gets the number of rows in matrix _m_.  
_cols(m)_ - Gets the number of columns in matrix _m_.  

## Functions Returning a Matrix
_inv(m)_ - Computes the inverse of matrix _m_.  
_transpose(m)_ - Transposes the matrix _m_.  
_id(x)_ - Creates an identity matrix of _x_ by _x_ dimensions.  
_row(m, x)_ - Gets the row _x_, numbered starting at 0, of matrix _m_.  
_col(m, x)_ - Gets the column _x_, numbered starting at 0, of matrix _m_.  
_zero(r, c)_ - Creates a matrix with zeros for all values with _r_ rows and _c_ columns.  
_augment(m1, m2)_ - Combines two matrices horizontally.  
_ref(m)_ - Computes row echelon form of matrix _m_ using partial pivoting; pivots are not normalized.  
_rref(m)_ - Computes reduced row echelon form of matrix _m_.  
_rswap(m, r1, r2)_ - Swaps row _r1_, numbered starting at 0, with row _r2_ in matrix _m_.  
_multr(m, r, x)_ - Multiply row _r_, numbered starting at 0, of matrix _m_ with a scalar _x_.  
_mradd(m, x, r1, r2)_ - Multiply row _r1_, numbered starting at 0, of matrix _m_ by scalar _x_ and add to row _r2_.   

# Constants Reference
_pi_ - π.
_e_ - Euler's number.  
_i_ - Imaginary Unit. **Reserved for future use**  
_tau_ - τ (2 * π).
_phi_ - φ Golden Ratio ((1 + sqrt(5)) / 2).  

# Error Handling
Various functions and operators can produce errors that stop evaluation. After evaluation of a failable operation or function, the generated code calls `CALC_failed()` and jumps to a generated error block.  

# AI Disclaimer

AI was used to help develop this project. AI-created code blocks are marked in
the source with `// BEGIN:VIBES` and `// END:VIBES` comments. The CMake project
files were also produced with help from AI. AI-generated code may contain
errors and should be reviewed and tested before use.