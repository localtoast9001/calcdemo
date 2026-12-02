# CALCDEMO
An LLVM front-end that does calculator functions with matrices.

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

# Syntax

Input text is UTF-8. Whitespace is `\r`, `\n`, ` `, `\t`. Identifiers are sequences of [_A-Za-z][_A-Za-z0-9]*.  
Numbers are 64-bit real numbers expressed as a sequence of `0`-`9` followed by a `.`, an optional sequence of `0`-`9`, and an optional exponent. A numeric literal also can start with `.` followed immediately by a sequence of `0`-`9` and an optional exponent. 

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

# Functions
Functions return either a new scalar number or a new matrix. The same function may be implemented to return a matrix or a scalar depending on the types of the given arguments.  

## Functions Returning a Scalar Value
_sin(x)_ - Computes the sine of scalar x.  
_cos(x)_ - Computes the cosine of scalar x.  
_tan(x)_ - Computes the tangent of scalar x.  
_sqrt(x)_ - Computes the square root of scalar x.  
_ln(x)_ - Computes the natural log of scalar x.  
_log(x)_ - Computes log base 10 of scalar x.  
_floor(x)_ - Computes the floor of scalar x.  
_ceil(x)_ - Computes the ceiling of scalar x.  
_round(x)_ - Rounds the scalar x to the nearest whole number.  
_sq(x)_ - Computes the square of the scalar x.
_abs(x)_ - Computes the absolute value of the scalar x.  
_exp(x)_ - Computes the Euler number _e_ raised to the power x.  
_rad(x)_ - Converts degrees to radians.  
_deg(x)_ - Converts radians to degrees.  
_pow(x, y)_ - Raises x to the y power.  
_logn(x, y)_ - Computes the log of y using base x.  
_det(m)_ - Computes the determinant of matrix m.  

## Functions Returning a matrix
_inv(m)_ - Computes the inverse of matrix m.  
_transpose(m)_ - Transposes the matrix m.  
_id(x)_ - Creates an identity matrix of x by x dimensions.  
_row(m, x)_ - Gets the row x, starting at row 0, of matrix m.  
_col(m, x)_ - Gets the column x, starting at column 0, of matrix m.  
_zero(r, c)_ - Creates a matrix with zeros for all values with r rows and c columns.  
_rows(m)_ - Gets the number of rows in matrix m.  
_cols(m)_ - Gets the number of columns in matrix m.  
_augment(m1, m2)_ - Combines two matrices horizontally.

# Constants
_pi_ - PI.  
_e_ - Euler's number.  
_i_ - Imaginary Unit. **Reserved for future use**  
_tau_ - Tau (2 * PI).  
_phi_ - Golden Ratio ((1 + sqrt(5)) / 2).  

# Error Handling
Various functions and operators can produce errors that stop evaluation. After evaluation of a failable operation or function, the generated code calls `CALC_failed()` and jumps to a generated error block.  