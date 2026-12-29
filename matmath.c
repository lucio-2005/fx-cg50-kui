/* Matrices: sum, product, transpose, determinant, inverse, linear systems and
   LaTeX. A matrix is a list of rows, with real or complex numbers. */
#include "module.h"
#include "plot/num.h"
#include <string.h>

/* The numbers are in Python's memory, which is freed after an exception. Python
   finds the pointer on the stack while the function runs. */
typedef struct {
    int rows, cols;
    int vector;                 /* it was a list of numbers */
    double *re, *im;            /* im is NULL if all numbers are real */
} mat_t;

static mp_obj_t type_complex, exec, code_dict, module;

static void *memory(size_t size)
{
    void *p = m_malloc(size ? size : 1);
    if(!p)
        mp_raise_msg((mp_obj_type_t *)mp_load_global(MP_QSTR_MemoryError), NULL);
    return p;
}

static void mat_new(mat_t *a, int rows, int cols, int complex)
{
    int n = rows * cols;
    a->rows = rows;
    a->cols = cols;
    a->vector = 0;
    a->re = memory(n * sizeof(double));
    a->im = complex ? memory(n * sizeof(double)) : NULL;
    memset(a->re, 0, n * sizeof(double));
    if(complex)
        memset(a->im, 0, n * sizeof(double));
}

static void wrong(void)
{
    mp_raise_ValueError(MP_ERROR_TEXT("not a matrix"));
}

/* Read a list of rows or, if [vector] is 1, also a list of numbers */
static void mat_read(mat_t *a, mp_obj_t obj, int vector)
{
    size_t rows, cols, n;
    mp_obj_t *items, *row, first;

    mp_obj_get_array(obj, &rows, &items);
    if(!rows)
        wrong();
    first = items[0];
    int is_vector = vector && (mp_obj_is_int(first) || is_type(first, type_float)
        || is_type(first, type_complex));
    if(is_vector)
        cols = 1;
    else
        mp_obj_get_array(first, &cols, &row);
    if(!cols || rows * cols > 100000)
        wrong();
    mat_new(a, rows, cols, 0);
    a->vector = is_vector;
    for(size_t i = 0; i < rows; i++) {
        if(is_vector)
            row = &items[i];
        else {
            mp_obj_get_array(items[i], &n, &row);
            if(n != cols)
                mp_raise_ValueError(MP_ERROR_TEXT("rows with different lengths"));
        }
        for(size_t j = 0; j < cols; j++) {
            size_t at = i * cols + j;
            if(!is_type(row[j], type_complex)) {
                a->re[at] = mp_obj_get_float_to_d(row[j]);
                continue;
            }
            if(!a->im) {
                a->im = memory(rows * cols * sizeof(double));
                memset(a->im, 0, rows * cols * sizeof(double));
            }
            a->re[at] = mp_obj_get_float_to_d(mp_load_attr(row[j], MP_QSTR_real));
            a->im[at] = mp_obj_get_float_to_d(mp_load_attr(row[j], MP_QSTR_imag));
        }
    }
}

static mp_obj_t new_number(double re, double im, int complex)
{
    mp_obj_t parts[2] = { mp_obj_new_float_from_d(re), 0 };
    if(!complex)
        return parts[0];
    parts[1] = mp_obj_new_float_from_d(im);
    return mp_call_function_n_kw(type_complex, 2, 0, parts);
}

static mp_obj_t mat_write(mat_t const *a, int vector)
{
    mp_obj_t all = mp_obj_new_list(0, NULL);
    for(int i = 0; i < a->rows; i++) {
        mp_obj_t row = vector ? all : mp_obj_new_list(0, NULL);
        for(int j = 0; j < a->cols; j++) {
            int at = i * a->cols + j;
            mp_obj_list_append(row, new_number(a->re[at], a->im ? a->im[at] : 0,
                a->im != NULL));
        }
        if(!vector)
            mp_obj_list_append(all, row);
    }
    return all;
}

static void different(void)
{
    mp_raise_ValueError(MP_ERROR_TEXT("the sizes don't match"));
}

/*** Sum, product and transpose ***/

static mp_obj_t sum(mp_obj_t x, mp_obj_t y, int sign)
{
    mat_t a, b, c;
    mat_read(&a, x, 1);
    mat_read(&b, y, 1);
    if(a.rows != b.rows || a.cols != b.cols || a.vector != b.vector)
        different();
    mat_new(&c, a.rows, a.cols, a.im || b.im);
    for(int i = 0; i < a.rows * a.cols; i++) {
        c.re[i] = a.re[i] + sign * b.re[i];
        if(c.im)
            c.im[i] = (a.im ? a.im[i] : 0) + sign * (b.im ? b.im[i] : 0);
    }
    return mat_write(&c, a.vector);
}

/* mat_add(a, b) and mat_sub(a, b) */
static mp_obj_t mat_add(mp_obj_t a, mp_obj_t b) { return sum(a, b, 1); }
static MP_DEFINE_CONST_FUN_OBJ_2(mat_add_obj, mat_add);
static mp_obj_t mat_sub(mp_obj_t a, mp_obj_t b) { return sum(a, b, -1); }
static MP_DEFINE_CONST_FUN_OBJ_2(mat_sub_obj, mat_sub);

/* A sum that's smaller than the rounding of its parts is 0 */
static double clean(double value, double size, int n)
{
    return num_abs(value) < size * n * 2.3e-16 ? 0 : value;
}

/* mat_mul(a, b): product of two matrices, a matrix and a vector, or a matrix and
   a number */
static mp_obj_t mat_mul(mp_obj_t x, mp_obj_t y)
{
    mat_t a, b, c;
    if(mp_obj_is_int(x) || is_type(x, type_float) || is_type(x, type_complex)) {
        mp_obj_t swap = x;
        x = y;
        y = swap;
    }
    mat_read(&a, x, 1);
    if(mp_obj_is_int(y) || is_type(y, type_float) || is_type(y, type_complex)) {
        mp_obj_t one = mp_obj_new_list(1, &y);
        mat_read(&b, one, 1);
        mat_new(&c, a.rows, a.cols, a.im || b.im);
        for(int i = 0; i < a.rows * a.cols; i++) {
            double im = a.im ? a.im[i] : 0, k = b.im ? b.im[0] : 0;
            c.re[i] = a.re[i] * b.re[0] - im * k;
            if(c.im)
                c.im[i] = a.re[i] * k + im * b.re[0];
        }
        return mat_write(&c, a.vector);
    }
    mat_read(&b, y, 1);
    if(a.cols != b.rows)
        different();
    mat_new(&c, a.rows, b.cols, a.im || b.im);
    for(int i = 0; i < a.rows; i++) for(int j = 0; j < b.cols; j++) {
        double re = 0, im = 0, size = 0;
        double *p = a.re + i * a.cols, *q = b.re + j;
        double *u = a.im ? a.im + i * a.cols : NULL, *v = b.im ? b.im + j : NULL;
        for(int k = 0; k < a.cols; k++) {
            int at = k * b.cols;
            double t = p[k] * q[at];
            re += t;
            size += num_abs(t);
            if(!c.im)
                continue;
            double d = u ? u[k] : 0, e = v ? v[at] : 0;
            re -= d * e;
            im += p[k] * e + d * q[at];
            size += num_abs(d * e) + num_abs(p[k] * e) + num_abs(d * q[at]);
        }
        c.re[i * c.cols + j] = clean(re, size, a.cols);
        if(c.im)
            c.im[i * c.cols + j] = clean(im, size, a.cols);
    }
    return mat_write(&c, b.vector);
}
static MP_DEFINE_CONST_FUN_OBJ_2(mat_mul_obj, mat_mul);

/* mat_transpose(a) */
static mp_obj_t mat_transpose(mp_obj_t x)
{
    mat_t a, c;
    mat_read(&a, x, 0);
    mat_new(&c, a.cols, a.rows, a.im != NULL);
    for(int i = 0; i < a.rows; i++) for(int j = 0; j < a.cols; j++) {
        c.re[j * a.rows + i] = a.re[i * a.cols + j];
        if(a.im)
            c.im[j * a.rows + i] = a.im[i * a.cols + j];
    }
    return mat_write(&c, 0);
}
static MP_DEFINE_CONST_FUN_OBJ_1(mat_transpose_obj, mat_transpose);

/*** Elimination ***/

static double size_of(mat_t const *a, int at)
{
    return num_abs(a->re[at]) + (a->im ? num_abs(a->im[at]) : 0);
}

static void make_complex(mat_t *a)
{
    int n = a->rows * a->cols;
    if(a->im)
        return;
    a->im = memory(n * sizeof(double));
    memset(a->im, 0, n * sizeof(double));
}

static void swap_rows(mat_t *a, int i, int j)
{
    for(int k = 0; k < a->cols; k++)
        for(int part = 0; part < (a->im ? 2 : 1); part++) {
            double *p = part ? a->im : a->re, t = p[i * a->cols + k];
            p[i * a->cols + k] = p[j * a->cols + k];
            p[j * a->cols + k] = t;
        }
}

/* Row i += (re, im) * row j, from column [from] */
static void add_row(mat_t *a, int i, int j, double re, double im, int from)
{
    double *p = a->re + i * a->cols, *q = a->re + j * a->cols;
    if(!a->im) {
        for(int k = from; k < a->cols; k++)
            p[k] += re * q[k];
        return;
    }
    double *u = a->im + i * a->cols, *v = a->im + j * a->cols;
    for(int k = from; k < a->cols; k++) {
        p[k] += re * q[k] - im * v[k];
        u[k] += re * v[k] + im * q[k];
    }
}

/* 1 / (re, im), without squares that are too large */
static void invert(double *re, double *im)
{
    double a = *re, b = *im;
    if(!b) {
        *re = 1 / a;
        return;
    }
    if(num_abs(a) >= num_abs(b)) {
        double r = b / a, d = a + b * r;
        *re = 1 / d;
        *im = -r / d;
    }
    else {
        double r = a / b, d = a * r + b;
        *re = r / d;
        *im = -1 / d;
    }
}

/* Solve a * x = b by changing both. Without b, only leave the pivots in the
   diagonal. Returns the sign of the exchanges, or 0 if a has no inverse. */
static int eliminate(mat_t *a, mat_t *b)
{
    int n = a->rows, sign = 1;
    double *largest = memory(2 * n * sizeof(double)), *columns = largest + n;

    /* The largest number of each row, and then of each column without the rows'
       size, to tell a small pivot from one that's only the error of rounding */
    for(int i = 0; i < n; i++) {
        largest[i] = columns[i] = 0;
        for(int j = 0; j < n; j++) {
            double v = size_of(a, i * n + j);
            if(!num_finite(v))
                mp_raise_ValueError(MP_ERROR_TEXT("a number is infinite"));
            if(v > largest[i]) largest[i] = v;
        }
        if(!largest[i])
            return 0;
    }
    for(int i = 0; i < n; i++) for(int j = 0; j < n; j++) {
        double v = size_of(a, i * n + j) / largest[i];
        if(v > columns[j]) columns[j] = v;
    }

    for(int k = 0; k < n; k++) {
        int best = k;
        double most = -1;
        for(int i = k; i < n; i++) {
            double v = size_of(a, i * n + k) / largest[i];
            if(v > most) most = v, best = i;
        }
        if(!(most > columns[k] * n * 4.5e-16))
            return 0;
        if(best != k) {
            swap_rows(a, best, k);
            if(b) swap_rows(b, best, k);
            double t = largest[best];
            largest[best] = largest[k];
            largest[k] = t;
            sign = -sign;
        }
        double re = a->re[k * n + k], im = a->im ? a->im[k * n + k] : 0;
        invert(&re, &im);
        for(int i = k + 1; i < n; i++) {
            double p = a->re[i * n + k], q = a->im ? a->im[i * n + k] : 0;
            if(!p && !q)
                continue;
            double x = -(p * re - q * im), y = -(p * im + q * re);
            add_row(a, i, k, x, y, k + 1);
            if(b) add_row(b, i, k, x, y, 0);
        }
    }
    for(int k = n - 1; b && k >= 0; k--) {
        for(int i = k + 1; i < n; i++)
            add_row(b, k, i, -a->re[k * n + i], a->im ? -a->im[k * n + i] : 0, 0);
        double re = a->re[k * n + k], im = a->im ? a->im[k * n + k] : 0;
        invert(&re, &im);
        for(int j = 0; j < b->cols; j++) {
            int at = k * b->cols + j;
            double p = b->re[at], q = b->im ? b->im[at] : 0;
            b->re[at] = p * re - q * im;
            if(b->im) b->im[at] = p * im + q * re;
        }
    }
    return sign;
}

static void read_square(mat_t *a, mp_obj_t obj)
{
    mat_read(a, obj, 0);
    if(a->rows != a->cols)
        mp_raise_ValueError(MP_ERROR_TEXT("the matrix must be square"));
}

/* mat_det(a) */
static mp_obj_t mat_det(mp_obj_t obj)
{
    mat_t a;
    read_square(&a, obj);
    double re = eliminate(&a, NULL), im = 0;
    for(int k = 0; re != 0 || im != 0; k++) {
        if(k == a.rows)
            break;
        int at = k * a.rows + k;
        double p = a.re[at], q = a.im ? a.im[at] : 0, t = re * p - im * q;
        im = re * q + im * p;
        re = t;
    }
    return new_number(re, im, a.im != NULL);
}
static MP_DEFINE_CONST_FUN_OBJ_1(mat_det_obj, mat_det);

/* mat_solve(a, b): x for a * x = b, where b is a vector or a matrix */
static mp_obj_t mat_solve(mp_obj_t x, mp_obj_t y)
{
    mat_t a, b;
    read_square(&a, x);
    mat_read(&b, y, 1);
    if(b.rows != a.rows)
        different();
    if(a.im) make_complex(&b);
    if(b.im) make_complex(&a);
    if(!eliminate(&a, &b))
        mp_raise_ValueError(MP_ERROR_TEXT("there isn't only one solution"));
    return mat_write(&b, b.vector);
}
static MP_DEFINE_CONST_FUN_OBJ_2(mat_solve_obj, mat_solve);

/* mat_inv(a) */
static mp_obj_t mat_inv(mp_obj_t obj)
{
    mat_t a, b;
    read_square(&a, obj);
    mat_new(&b, a.rows, a.rows, a.im != NULL);
    for(int i = 0; i < a.rows; i++)
        b.re[i * a.rows + i] = 1;
    if(!eliminate(&a, &b))
        mp_raise_ValueError(MP_ERROR_TEXT("the matrix has no inverse"));
    return mat_write(&b, 0);
}
static MP_DEFINE_CONST_FUN_OBJ_1(mat_inv_obj, mat_inv);

/*** LaTeX ***/

/* mat_latex(a, digits=4) -> str: for formula() */
static mp_obj_t mat_latex(size_t n_args, mp_obj_t const *args, mp_map_t *kw_args)
{
    static char const code[] =
        "def number(v,d):\n"
        " if isinstance(v,complex):\n"
        "  r,x=v.real,v.imag\n"
        "  if not x:return number(r,d)\n"
        "  t='j' if abs(x)==1 else 'j'+number(abs(x),d)\n"
        "  if x<0:t='-'+t\n"
        "  return number(r,d)+('+' if x>0 else '')+t if r else t\n"
        " if not isinstance(v,(int,float)):return str(v)\n"
        " t=('%.'+str(d)+'g')%v\n"
        " if 'e' not in t:return t\n"
        " m,e=t.split('e')\n"
        " return m+r'\\cdot 10^{'+str(int(e))+'}'\n"
        "def mat_latex(a,digits=4):\n"
        " if not isinstance(a[0],(list,tuple)):a=[[v]for v in a]\n"
        " return r'\\begin{bmatrix}'+r'\\\\'.join(['&'.join([number(v,digits)for v in r])"
            "for r in a])+r'\\end{bmatrix}'\n";
    if(!code_dict) {
        mp_obj_t dict = mp_obj_new_dict(2);
        mp_obj_t arg[2] = { mp_obj_new_str(code, sizeof code - 1), dict };
        mp_call_function_n_kw(exec, 2, 0, arg);
        /* Python must not free it */
        mp_obj_dict_store(module, MP_OBJ_NEW_QSTR(MP_QSTR__matmath), dict);
        code_dict = dict;
    }
    return forward(code_dict, MP_QSTR_mat_latex, n_args, args, kw_args);
}
static MP_DEFINE_CONST_FUN_OBJ_KW(mat_latex_obj, 1, mat_latex);

mp_obj_t matrix_latex(mp_obj_t matrix)
{
    return call1(MP_OBJ_FROM_PTR(&mat_latex_obj), matrix);
}

void matmath_init(void)
{
    mp_obj_t none = mp_const_none;
    module = mp_call_function_n_kw(mp_load_global(MP_QSTR_globals), 0, 0, &none);
    exec = mp_load_global(MP_QSTR_exec);
    type_complex = mp_load_global(MP_QSTR_complex);
    mp_store_global(MP_QSTR_mat_add, MP_OBJ_FROM_PTR(&mat_add_obj));
    mp_store_global(MP_QSTR_mat_sub, MP_OBJ_FROM_PTR(&mat_sub_obj));
    mp_store_global(MP_QSTR_mat_mul, MP_OBJ_FROM_PTR(&mat_mul_obj));
    mp_store_global(MP_QSTR_mat_transpose, MP_OBJ_FROM_PTR(&mat_transpose_obj));
    mp_store_global(MP_QSTR_mat_det, MP_OBJ_FROM_PTR(&mat_det_obj));
    mp_store_global(MP_QSTR_mat_solve, MP_OBJ_FROM_PTR(&mat_solve_obj));
    mp_store_global(MP_QSTR_mat_inv, MP_OBJ_FROM_PTR(&mat_inv_obj));
    mp_store_global(MP_QSTR_mat_latex, MP_OBJ_FROM_PTR(&mat_latex_obj));
}
