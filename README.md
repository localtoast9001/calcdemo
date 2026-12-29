# CALCDEMO
An LLVM front-end that does calculator functions with matrices. This was meant as a learning exercise to get familiar with the LLVM SDK and how to write an LLVM front-end.

# Building with Clang

On Debian or Ubuntu, install Clang and the LLVM development tools:

```sh
sudo apt update
sudo apt install clang llvm-dev
llvm-config --version
```

If your distribution installs a versioned command such as `llvm-config-21`, use
its full path when configuring, for example:

```sh
cmake --preset clang -DLLVM_CONFIG_EXECUTABLE="$(command -v llvm-config-21)"
```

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

> **Platform requirement:** This project requires LLVM 21 development files (`llvm-21-dev`) and Ubuntu 26.04 LTS or a compatible distribution with LLVM 21 packages. LLVM 18 and the unversioned `llvm-dev` package on Ubuntu 24.04 do not provide the required API/layout.

## Debugging LLVM

In VS Code, select **Debug calcdemo with LLVM** and start debugging. The
configuration builds the Clang preset and uses GDB and Ubuntu's debuginfod
server to find matching library symbols. It sends requested build IDs and
source paths to that server; symbol downloads are cached. The C/C++ and CMake
Tools extensions are required. If the symbol download fails, install the
matching `libllvm21-dbgsym` package from Ubuntu's debug-symbol repository.

For Ubuntu's LLVM 21 package, the launch configuration also maps LLVM source to
`~/.cache/calcdemo/llvm-source/llvm`. Place the `llvm` directory from the
matching, patched Ubuntu source package there. For example, with source
repositories enabled, `apt source llvm-toolchain-21` downloads and unpacks the
package; make sure its version matches `dpkg-query -W libllvm21`. Other LLVM
builds may need a different source mapping. Distribution LLVM builds are
optimized, so some variables and stepping behavior may be unavailable.

# Usage
Launch the main executable with no arguments. The console app is interactive. Enter an expression to calculate on a line and hit _enter_. It will parse, generate LLVM IR, JIT, and evaluate the expression using exported functions. Exit the app by typing `q` and hitting _enter_.  

## Examples

### Basic arithmatic  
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

### Matrix arithmatic
multiply a 1x3 matrix with a 3x2 matrix.  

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

### Calling Functions  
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

# Programming Guide
This gives an overview of the system and how to perform various programming tasks.  

## Program Structure
A program is a series of assignment statements followed by a single expression. The result of the final expression is the result of the program. Each assignment statement defines a new variable that is available to all other assignment statements and expression. A variable may not be redefined or set again in the same scope. Variable types may be a single scalar value, a matrix, or a function.  The function type includes the types of its arguments and its return type.

Block expressions, enclosed in `{` `}` can further be used to organize the program by allowing local variables to be defined within that scope.  

## Functions
Functions are declared using expressions starting with the `function` keyword followed by a parameter list, a comma-delimited list of identifiers for parameter names. Scalar parameters are unqualified names. Matrix parameters are followed by `[]`. Function parameters are qualified with a parameter list followed by an optional `[]` if that function is expected to return a matrix instead of a scalar value. Functions of functions can be specified as a series of parameter lists. Only when function types appear in a parameter list does the return type of the function need to be specified; otherwise, it is implied by the body of the expression and its arguments given.  

_Example_ - A function foo returning a scalar value with two scalar parameters:  
    `foo = function (x, y) x * x + y * y;`  
_Example_ - A function foo returning a matrix with a matrix and scalar parameters:  
    `foo = function (m[], s) m * [s, 0, 0; 0, s, 0; 0, 0, 1];`  
_Example_ - A function foo returning a matrix that takes a function bar. bar itself takes a scalar and returns a matrix.  
    `foo = function (bar[](x)) augment(bar(1), bar(2));`  
_Example_ - A function that takes a function of a function as a parameter.  
> ```
> foo = function (f(x)()) {
>     g = f();
>     [ g(1), g(2), g(3) ] 
> };
> ```  

The body of a function is either a single expression or a block expression used to define local variables within the function. The body of a function is its own scope for variable name resolution. Functions have variables in scope that are declared before the function. Attempts to redefine these will create a new variable within the function scope.  

_Example_ - Referencing a variable outside the function:  
> ```
> mm_per_in = 25.4;  
> mm_to_in = function (x) x / mm_per_in;  
> in_to_mm = function (x) x * mm_per_in;  
> in_to_mm(0.1)  
> = 2.54  
> ```

Functions can also be defined using a function statement, similar to Javascript. This is the only way a function can reference itself to do recursion. The function body must be a block expression.  

_Example_ - Recursive function call:  
> ```
> funcion fib (n) {  
>     if (n == 0)   
>         0  
>     else if (n == 1)  
>         1  
>     else  
>         fib(n - 2) + fib(n - 1)  
> }
> ```  

Function statements must also be qualified to declare the return type following the function name before the parameter list. This is similar to how parameters are decorated.  

_Example_ - A function returning a matrix:  
> ```
> function rot2d[] (t) {
>     [
>         cos(t), -sin(t), 0;
>         sin(t), cos(t), 0;
>         0, 0, 1
>     ]
> }
> ```

_Example_ - A function that returns a function:  
> ```
> function trig(x) (op) {
>     if (op == 0)
>         cos
>     else if (op == 1)
>         sin
>     else
>         tan
> }
> ```

## Lambdas
Functions passed as parameters can be either declared or anonymous. Syntax is equivalent in the following examples:

```
foo = function(x) x + 1;
foreach([1, 2, 3], foo)
```

is the same as:  

```
foreach([1, 2, 3], function(x) x + 1)
```

Functions capture referenced variables when they are defined.  
For example:   
```
a = function(x, y[]) {
    tmp = [x, x+1];
    foreach(y, function(v) v + tmp)
}
```

The result of `a(1, [0, 10])` is `[1, 2; 11, 12]` while `a(2, [0, 10])` is `[2, 3; 12, 13]`.  

## Boolean Logic
Comparisons are done with `==`, `!=`, `>`, `<`, `>=`. and `<=` operators. These will produce a scalar value of either 1.0 if true or 0.0 if false.  Logic operators will treat any non-zero scalar term as true. There is one unary operator for _not_ (`!`) and binary operators `||` and `&&` for logical _or_ and logical _and_ respectivly. `&&` has operator precedent over `||` but lower operator precedent than comparison operators.  

Logic operators only support scalar values.  

### Examples
`x < 3 || x > 5` - returns 0.0 if _x_ is 4; otherwise 1.0.  
`5 && x` - returns 1.0 if _x_ is non-zero.  
`5 && !x` - returns 1.0 if _x_ is 0.0.  

### If Expression
The if expression is used to branch to true (then) and false (else) paths based on a condition. The true path is taken if the condition is a non-zero scalar; otherwise, the else path is evaluated.

_Example:_ A function for absolute value.  
> ```
> abs = function(x) {
>     if (x < 0)
>         -x
>     else
>         x
> }
> ```

### Short-Cicuiting
Boolean logic operators support short-circuiting which means only the minimum left terms are evaluated to satisfy the operator.  This allows the program to avoid evaluating terms that could lead to a runtime error, like indexing out of bounds or dividing by zero.  

The expression `a || b` is equivalent to `if (a) 1.0 else b`.  
Similarly `a && b` is equivalent to `if (a) b else 0.0`.  

_Example:_ Avoid dividing by zero -  
> ```
> w != 0 && m[0, 0] / w != 0
> ```

# Runtime
The calculator runs on functions implemented in C and dynamically exported to the LLVM JIT code generated from the program. Some runtime functions are not exposed directly.  
Functions returning scalar values use the LLVM's convention for returning double real values from functions and passing that type by copy as an argument value.  
Functions and operators that return a matrix use a pointer to a MATRIX struct that is dynamically allocated. Following the C ABI, callers are responsible for cleanup of arguments to functions. The matrix returned will be passed along outside the caller or deleted after it has been used as an argument. If is is saved as a variable, it will be deleted when the function leaves scope.  

The MATRIX_alloc function is used to allocate a matrix and MATRIX_free is used to delete it. MATRIX_get is used to get values inside a matrix through the index expression. MATRIX_set is used to initialize values in a matrix as done by the matrix expression for literal matrices.

Functions are either pure or have captures. The syntax analysis pass determines this. Pure functions use the equivalent C declaraion and ABI for calling them. This allows the calculator to use functions like sin and cos from the C library.  
Functions with only captures at the outermost scope are modelled normally, because the captured variables are modelled as global variables.  
If a function references a stack-based variable, i.e. a local variable in any of its parents' function scope, the code generator creates a structure with copies of all the captures the function needs, then generates a function where the 1st argument is a reference to that structure. The variable representing the function is a pointer to a DELEGATE structure which includes a pointer to a static vtbl used for memory management and containing a pointer to the function followed by the captures record. The reason the captures record contains copies is because the DELEGATE may be returned from the function in which case the original values would have gone out of scope. Because the captures record can include pointers to MATRIX and DELEGATE fields, it must have its own specific method to free these in the vtbl, aka a destructor. To avoid a specific method to copy a DELEGATE, instead it includes a ref count.  

The fields in the captures record all have the same size. This conveniently works out on 64-bit systems where sizeof(double) == sizeof(void*). However, to avoid porting problems and to make room for complex numbers in the future, each entry is typed as a union of possible value types.  

The runtime exposes the following helper functions for delegates:  
*DELEGATE_alloc* - Allocates a new delegate and initializes the data to default values. It will have a ref count of 1 when returned.     
*DELEGATE_free* - Releases a reference to the delegate. If it is the last reference, it calls the destructor before freeing the memory.  
*DELEGATE_copy* - Adds a reference to a delegate and returns the same pointer.  
*DELEGATE_ref_scalar* - Gets a reference to the storage for a scalar field value from the captures record given an ordinal. Generated code uses this to init, get, and free the field.   
*DELEGATE_ref_matrix* - Gets a reference to the storage for a matrix pointer from the captures record given an ordinal. Generated code uses this to init, get, and free the field.  
*DELEGATE_ref_delegate* - Gets a reference to the storage a delegate pointer from the captures record given an ordinal. Generated code uses this to init, get, and free the field.  


Functions implemented in C and exposed to the calculator that take function pointers as arguments must model these as DELEGATE structs. Inside the implementation, check if the captures pointer is null and invoke the function normally; otherwise, include a void* for the 1st argument and pass the captures pointer.   

## Error Handling
Various functions and operators can produce errors that stop evaluation. After evaluation of a failable operation or function, the generated code calls `CALC_failed()` and jumps to a generated error block.  

# VS Code Syntax Highlighting

The repository includes a VS Code extension that provides syntax highlighting for
`.calc` and `.calcdemo` files. The workspace also associates files in `tests/*.txt`
with CalcDemo syntax.

To try the highlighter, open this repository in VS Code and press `F5`, or select
**Run CalcDemo Extension** in the Run and Debug view.

# Syntax Reference

The language is inspired by Matlab and TI graphing calculators from the mid-'90's. Function syntax is similar to Javascript.  

Input text is UTF-8. Whitespace is `\r`, `\n`, ` `, `\t`. Comments start with `#` and are any character until the end of the line. Identifiers are sequences of [_A-Za-z][_A-Za-z0-9]*.  
Numbers are 64-bit real numbers expressed as a sequence of `0`-`9` followed by a `.`, an optional sequence of `0`-`9`, and an optional exponent. 

The exponent starts with `e` or `E` then an optional sign `-` or `+`, then one or more digits `0`-`9`.

*program* ::= *block_body*  
*expression* ::= *if_expression* | *block_expression* | *function_expression* | *or_expression*  
*if_expression* ::= `if` `(` *expression* `)` *expression* `else` *expression*  
*block_expression* ::= `{` *block_body* [ `;` ]* `}`  
*function_expression* ::= `function` `(` _e_ | *param_list* `)` *expression*  
*param_list* ::= *param_decl* [ `,` *param_decl* ]*  
*param_decl* ::= _identifier_ [ *param_type_qualifier* ]  
*param_type_qualifier* ::= [ `[` `]` ] [ `(` _e_ | *param_list* `)` ]*  
*block_body* ::= [ *assignment_statement* | *function_statement* ]* *expression*  
*assignment_statement* ::= _identifier_ `=` *expression* ( `;` )*
*function_statement* ::= `function` _identifier_  [ `[` `]` ] [ `(` _e_ | *param_list* `)` ]*  `(` _e_ | *param_list* `)` *block_expression*  
*or_expression* ::= [ *or_expression* ( `||` ) ] *and_expression*  
*and_expression* ::= [ *and_expression* ( `&&` ) ] *cmp_expression*  
*cmp_expression* ::= [ *cmp_expression* ( `<` | `>` | `<=` | `>=` | `<>` | `==` ) ] *add_expression*  
*add_expression* ::= [ *add_expression* ( `+` | `-` ) ] *mul_expression*  
*mul_expression* ::= [ *mul_expression* ( `*` | `/` | `%` ) ] *range_expression*    
*range_expression* ::= ( *pow_expression* | *inv_expression* | *transpose_expression* ) [ `:` ( *pow_expression* | *inv_expression* | *transpose_expression* ) ]  
*pow_expression* ::= *unary_expression* [ `^` *unary_expression* ]  
*inv_expression* ::= *unary_expression* `^` `-1`  
*transpose_expression* ::= *unary_expression* `^` `T`  
*unary_expression* ::= ( ( `+` | `-` | `!` ) *unary_expression* ) | *paren_expression* | *matrix_expression* | *literal_expression* | *call_expression* | *var_expression* | *index_expression*   
*paren_expression* ::= `(` *expression* `)`  
*matrix_expression* ::= `[` _e_ | ( *array_row* [ `;` *array_row* ]* ) `]`  
*array_row* ::= _e_ | ( _expression_ [ `,` _expression_ ]* )  
*literal_expression* ::= _number_  
*call_expression* ::= _identifier_ `(` _e_ | _expression_ [ `,` _expression_ ]* `)`  
*var_expression* ::= _identifier_  
*index_expression* ::= *unary_expression* `[` *expression* [ `,` _expression_ ]* `]`

# Functions Reference
Functions return either a new scalar number or a new matrix. Overloading is not implemented. The same function may not be implemented to return a matrix or a scalar depending on the types of the given arguments.  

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
_det(m[])_ - Computes the determinant of matrix _m_.  
_rows(m[])_ - Gets the number of rows in matrix _m_.  
_cols(m[])_ - Gets the number of columns in matrix _m_.  
_sum(r[], f(i))_ - Computes the sum of the values returned by _f(i)_ for each integer in range _r_.  
_product(r[], f(i))_ - Computes the product of the values returned by _f(i)_ for each integer in range _r_.  
_reduce(m[], f(a,b), def)_ - Computes a scalar reduction of all elements in matrix _m_ by calling _f(a,b)_ with the accumulated value _a_ and the element _b_, starting with default value _def_.  
_any(m[], f(x))_ - Returns a non-zero value if any element in matrix _m_ causes function _f_ to return a non-zero value with the element as input.  

## Functions Returning a Matrix
_inv[](m[])_ - Computes the inverse of matrix _m_.  
_transpose[](m[])_ - Transposes the matrix _m_.  
_id[](x)_ - Creates an identity matrix of _x_ by _x_ dimensions.  
_row[](m[], x)_ - Gets the row _x_, numbered starting at 0, of matrix _m_.  
_col[](m[], x)_ - Gets the column _x_, numbered starting at 0, of matrix _m_.  
_zero[](r, c)_ - Creates a matrix with zeros for all values with _r_ rows and _c_ columns.  
_augment[](m1[], m2[])_ - Augments two matrices horizontally.  
_vaugment[](m1[], m2[])_ - Augments two matrices vertically.  
_ref[](m[])_ - Computes row echelon form of matrix _m_ using partial pivoting; pivots are not normalized.  
_rref[](m[])_ - Computes reduced row echelon form of matrix _m_.  
_rswap[](m[], r1, r2)_ - Swaps row _r1_, numbered starting at 0, with row _r2_ in matrix _m_.  
_multr[](m[], r, x)_ - Multiply row _r_, numbered starting at 0, of matrix _m_ with a scalar _x_.  
_mradd[](m[], x, r1, r2)_ - Multiply row _r1_, numbered starting at 0, of matrix _m_ by scalar _x_ and add to row _r2_.  
_rslice[](m[], r1, r2)_ - Select rows _r1_ through _r2_, numbered starting at 0, from matrix _m_.  
_cslice[](m[], c1, c2)_ - Select columns _c1_ through _c2_, numbered starting at 0, from matrix _m_.  
_rreduce[](m[], f[](a[],b[]), def[])_ - Reduce each row of matrix _m_ by calling _f_ with the accumulated row _a_ and the row _b_, starting with the default row _def_.  
_creduce[](m[], f[](a[],b[]), def[])_ - Reduce each column of matrix _m_ by calling _f_ with the accumlated column _a_ and the column _b_, starting with the default column _def_.  
_filter[](m[], f(x))_ - Filter elements of single row matrix _m_, including only elements where _f_ returns a value greater than zero for that element.  NOTE: A result matrix with 0 rows or 0 columns is currently invalid, so this will error.  
_foreach[](m[], f(x))_ - Maps elements from matrix _m_ to new values returned by function _f_.  
_for[](r, c, f(i, j))_ - Create a matrix with _r_ rows and _c_ columns with element values returned by function _f_ given row index _i_ and column index _j_.  

# Constants Reference
_pi_ - π.  
_e_ - Euler's number.  
_i_ - Imaginary Unit. **Reserved for future use**  
_tau_ - τ (2 * π).  
_phi_ - φ Golden Ratio ((1 + sqrt(5)) / 2).  

# AI Disclaimer

AI was used to help develop this project. AI-created code blocks are marked in
the source with `// BEGIN:VIBES` and `// END:VIBES` comments. The CMake project
files were also produced with help from AI. AI-generated code may contain
errors and should be reviewed and tested before use.