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
*mul_expression* ::= [ *mul_expression* ( `*` | `/` | `%` ) ] *unary_expression*  
*unary_expression* ::= ( ( `+` | `-` ) *unary_expression* ) | *paren_expression* | *matrix_expression* | *literal_expression* | *call_expression* | *index_expression*   
*paren_expression* ::= `(` *expression* `)`
*matrix_expression* ::= `[` _e_ | ( *array_row* [ `;` *array_row* ]* ) `]`  
*array_row* ::= _e_ | ( _expression_ [ `,` _expression_ ]* )  
*literal_expression* ::= _number_  
*call_expression* ::= _identifier_ `(` _e_ | _expression_ [ `,` _expression_ ]* `)`  
*index_expression* ::= *unary_expression* `[` *expression* [ `,` _expression_ ]* `]`

# Functions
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
_inv(m)_ - Computes the inverse of matrix m.  
_transpose(m)_ - Transposes the matrix m.  
_det(m)_ - Computes the determinant of matrix m.  