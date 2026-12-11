#include "include/klapi.h"
#include "include/common/klconfig.h"
#include "include/misc/klutils.h"
#include "include/value/klstate.h"
#include "include/value/klvalue.h"
#include "include/vm/klexception.h"

#include <math.h>
#include <stdint.h>

/* math library: constants, mathematical functions and random numbers */

typedef double (*KlUnaryMathFn)(double);
typedef double (*KlBinaryMathFn)(double, double);

/* xorshift64 random number generator (portable, deterministic) */
static uint64_t klmath_rng_state = 0x853c49e6748fea9bULL;

static uint64_t klmath_xorshift64(void) {
  uint64_t x = klmath_rng_state;
  x ^= x << 13;
  x ^= x >> 7;
  x ^= x << 17;
  klmath_rng_state = x;
  return x;
}

/* check the i-th argument is a number, return it as double */
static bool klmath_checknum(KlState* state, unsigned index, double* out) {
  if (klvalue_checktype(klapi_accessb(state, index), KL_INT)) {
    *out = klcast(double, klapi_getintb(state, index));
    return true;
  }
  if (klvalue_checktype(klapi_accessb(state, index), KL_FLOAT)) {
    *out = klapi_getfloatb(state, index);
    return true;
  }
  return false;
}

static KlException klmath_unary(KlState* state, KlUnaryMathFn fn) {
  if (klapi_narg(state) != 1)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected exactly one argument");
  double x;
  if (kl_unlikely(!klmath_checknum(state, 0, &x)))
    return klapi_throw_internal(state, KL_E_TYPE, "expected number, got %s",
                                klstring_content(klapi_typename(state, klapi_accessb(state, 0))));
  klapi_pushfloat(state, fn(x));
  return klapi_return(state, 1);
}

static KlException klmath_binary(KlState* state, KlBinaryMathFn fn) {
  if (klapi_narg(state) != 2)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected exactly two arguments");
  double x, y;
  if (kl_unlikely(!klmath_checknum(state, 0, &x) || !klmath_checknum(state, 1, &y)))
    return klapi_throw_internal(state, KL_E_TYPE, "expected two numbers");
  klapi_pushfloat(state, fn(x, y));
  return klapi_return(state, 1);
}

/* min/max take any number of arguments */
static KlException klmath_min(KlState* state) {
  size_t narg = klapi_narg(state);
  if (narg == 0)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected at least one argument");
  double m;
  if (kl_unlikely(!klmath_checknum(state, 0, &m)))
    return klapi_throw_internal(state, KL_E_TYPE, "expected numbers");
  for (size_t i = 1; i < narg; ++i) {
    double x;
    if (kl_unlikely(!klmath_checknum(state, i, &x)))
      return klapi_throw_internal(state, KL_E_TYPE, "expected numbers");
    if (x < m) m = x;
  }
  klapi_pushfloat(state, m);
  return klapi_return(state, 1);
}

static KlException klmath_max(KlState* state) {
  size_t narg = klapi_narg(state);
  if (narg == 0)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected at least one argument");
  double m;
  if (kl_unlikely(!klmath_checknum(state, 0, &m)))
    return klapi_throw_internal(state, KL_E_TYPE, "expected numbers");
  for (size_t i = 1; i < narg; ++i) {
    double x;
    if (kl_unlikely(!klmath_checknum(state, i, &x)))
      return klapi_throw_internal(state, KL_E_TYPE, "expected numbers");
    if (x > m) m = x;
  }
  klapi_pushfloat(state, m);
  return klapi_return(state, 1);
}

/* round to nearest integer (returns integer) */
static KlException klmath_round(KlState* state) {
  if (klapi_narg(state) != 1)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected exactly one argument");
  double x;
  if (kl_unlikely(!klmath_checknum(state, 0, &x)))
    return klapi_throw_internal(state, KL_E_TYPE, "expected number");
  klapi_pushint(state, klcast(KlInt, (x >= 0 ? x + 0.5 : x - 0.5)));
  return klapi_return(state, 1);
}

/* abs returns integer for integer input, float otherwise */
static KlException klmath_abs(KlState* state) {
  if (klapi_narg(state) != 1)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected exactly one argument");
  if (klvalue_checktype(klapi_accessb(state, 0), KL_INT)) {
    KlInt v = klapi_getintb(state, 0);
    klapi_pushint(state, v < 0 ? -v : v);
  } else if (klvalue_checktype(klapi_accessb(state, 0), KL_FLOAT)) {
    klapi_pushfloat(state, fabs(klapi_getfloatb(state, 0)));
  } else {
    return klapi_throw_internal(state, KL_E_TYPE, "expected number");
  }
  return klapi_return(state, 1);
}

/* random(): float in [0, 1) */
static KlException klmath_random(KlState* state) {
  if (klapi_narg(state) != 0)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected no argument");
  klapi_pushfloat(state, klcast(double, klmath_xorshift64()) / klcast(double, UINT64_MAX));
  return klapi_return(state, 1);
}

/* randint(a, b): integer in [a, b] (inclusive) */
static KlException klmath_randint(KlState* state) {
  if (klapi_narg(state) != 2)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected exactly two arguments");
  if (kl_unlikely(!klvalue_checktype(klapi_accessb(state, 0), KL_INT) ||
                  !klvalue_checktype(klapi_accessb(state, 1), KL_INT)))
    return klapi_throw_internal(state, KL_E_TYPE, "expected two integers");
  KlInt a = klapi_getintb(state, 0);
  KlInt b = klapi_getintb(state, 1);
  if (kl_unlikely(a > b))
    return klapi_throw_internal(state, KL_E_INVLD, "empty range: [%zd, %zd]", a, b);
  uint64_t span = klcast(uint64_t, b - a) + 1;
  klapi_pushint(state, a + klcast(KlInt, klmath_xorshift64() % span));
  return klapi_return(state, 1);
}

/* seed(n): set random seed */
static KlException klmath_seed(KlState* state) {
  if (klapi_narg(state) != 1)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected exactly one argument");
  if (kl_unlikely(!klvalue_checktype(klapi_accessb(state, 0), KL_INT)))
    return klapi_throw_internal(state, KL_E_TYPE, "expected integer");
  uint64_t s = klcast(uint64_t, klapi_getintb(state, 0));
  klmath_rng_state = s == 0 ? 0x853c49e6748fea9bULL : s;
  return klapi_return(state, 0);
}

#define DEF_UNARY(name, cfn) \
  static KlException math_##name(KlState* state) { return klmath_unary(state, cfn); }

#define DEF_BINARY(name, cfn) \
  static KlException math_##name(KlState* state) { return klmath_binary(state, cfn); }

DEF_UNARY(sqrt, sqrt)
DEF_UNARY(floor, floor)
DEF_UNARY(ceil, ceil)
DEF_UNARY(log, log)
DEF_UNARY(log10, log10)
DEF_UNARY(exp, exp)
DEF_UNARY(sin, sin)
DEF_UNARY(cos, cos)
DEF_UNARY(tan, tan)
DEF_UNARY(asin, asin)
DEF_UNARY(acos, acos)
DEF_UNARY(atan, atan)
DEF_BINARY(pow, pow)
DEF_BINARY(atan2, atan2)

static KlException klmath_createclass(KlState* state) {
  KLAPI_PROTECT(klapi_checkstack(state, 3));
  KlClass* mathclass = klclass_create(klstate_getmm(state), 8, KLOBJECT_DEFAULT_ATTROFF, NULL, NULL);
  if (kl_unlikely(!mathclass))
    return klapi_throw_internal(state, KL_E_OOM, "out of memory while creating math");
  klapi_pushobj(state, mathclass, KL_CLASS);

  /* register constants and functions. each field occupies the same two
   * stack slots (-2: name, -1: value), reusing them to avoid leaking stack. */
#define REG_FIELD(name, setter) {                                            \
  KLAPI_PROTECT(klapi_setstring(state, -2, name));                            \
  setter;                                                                    \
  KLAPI_PROTECT(klapi_class_newshared_normal(state, mathclass, klapi_getstring(state, -2))); \
}

  KLAPI_PROTECT(klapi_pushstring(state, ""));
  klapi_pushnil(state, 1);
  REG_FIELD("pi", klapi_setfloat(state, -1, M_PI));
  REG_FIELD("e", klapi_setfloat(state, -1, M_E));

  REG_FIELD("sqrt", klapi_setcfunc(state, -1, math_sqrt));
  REG_FIELD("floor", klapi_setcfunc(state, -1, math_floor));
  REG_FIELD("ceil", klapi_setcfunc(state, -1, math_ceil));
  REG_FIELD("round", klapi_setcfunc(state, -1, klmath_round));
  REG_FIELD("abs", klapi_setcfunc(state, -1, klmath_abs));
  REG_FIELD("log", klapi_setcfunc(state, -1, math_log));
  REG_FIELD("log10", klapi_setcfunc(state, -1, math_log10));
  REG_FIELD("exp", klapi_setcfunc(state, -1, math_exp));
  REG_FIELD("sin", klapi_setcfunc(state, -1, math_sin));
  REG_FIELD("cos", klapi_setcfunc(state, -1, math_cos));
  REG_FIELD("tan", klapi_setcfunc(state, -1, math_tan));
  REG_FIELD("asin", klapi_setcfunc(state, -1, math_asin));
  REG_FIELD("acos", klapi_setcfunc(state, -1, math_acos));
  REG_FIELD("atan", klapi_setcfunc(state, -1, math_atan));
  REG_FIELD("pow", klapi_setcfunc(state, -1, math_pow));
  REG_FIELD("atan2", klapi_setcfunc(state, -1, math_atan2));
  REG_FIELD("min", klapi_setcfunc(state, -1, klmath_min));
  REG_FIELD("max", klapi_setcfunc(state, -1, klmath_max));

  REG_FIELD("random", klapi_setcfunc(state, -1, klmath_random));
  REG_FIELD("randint", klapi_setcfunc(state, -1, klmath_randint));
  REG_FIELD("seed", klapi_setcfunc(state, -1, klmath_seed));

#undef REG_FIELD

  klapi_pop(state, 2);
  return KL_E_NONE;
}

KlException KLCONFIG_LIBRARY_MATH_ENTRYFUNCNAME(KlState* state) {
  KLAPI_PROTECT(klapi_checkstack(state, 2));
  KLAPI_PROTECT(klapi_pushstring(state, "math"));
  KLAPI_PROTECT(klmath_createclass(state));
  KLAPI_PROTECT(klapi_storeglobal(state, klapi_getstring(state, -2), -1));
  return klapi_return(state, 0);
}
