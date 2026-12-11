#include "include/klapi.h"
#include "include/common/klconfig.h"
#include "include/misc/klutils.h"
#include "include/value/klarray.h"
#include "include/value/klcfunc.h"
#include "include/value/klmap.h"
#include "include/value/klstate.h"
#include "include/value/klvalue.h"
#include "include/vm/klexception.h"
#include "include/vm/klexec.h"
#include <stdlib.h>
#include <string.h>

static KlException callable_next(KlState* state);
static KlException callable_iter(KlState* state);

static KlException map_weak(KlState* state);
static KlException map_customhash(KlState* state);
static KlException map_getslot(KlState* state);
static KlException map_index(KlState* state);
static KlException map_indexas(KlState* state);

static KlException array_push(KlState* state);
static KlException array_pop(KlState* state);
static KlException array_resize(KlState* state);
static KlException array_sort(KlState* state);
static KlException array_reverse(KlState* state);
static KlException array_contains(KlState* state);

static KlException type(KlState* state);
static KlException loadlib(KlState* state);

static KlException init_globalvar(KlState* state);
static KlException init_iter(KlState* state);
static KlException init_map(KlState* state);
static KlException init_array(KlState* state);

KlException KLCONFIG_LIBRARY_BASIC_ENTRYFUNCNAME(KlState* state) {
  KLAPI_PROTECT(init_globalvar(state));
  KLAPI_PROTECT(init_iter(state));
  KLAPI_PROTECT(init_map(state));
  KLAPI_PROTECT(init_array(state));
  return klapi_return(state, 0);
}

static KlException init_globalvar(KlState* state) {
  KLAPI_PROTECT(klapi_checkstack(state, 2));
  KLAPI_PROTECT(klapi_pushstring(state, "string"));
  klapi_pushobj(state, state->common->klclass.phony[KL_STRING], KL_CLASS);
  KLAPI_PROTECT(klapi_storeglobal(state, klapi_getstring(state, -2), -1));
  KLAPI_PROTECT(klapi_setstring(state, -2, "integer"));
  klapi_setobj(state, -1, state->common->klclass.phony[KL_INT], KL_CLASS);
  KLAPI_PROTECT(klapi_storeglobal(state, klapi_getstring(state, -2), -1));
  KLAPI_PROTECT(klapi_setstring(state, -2, "float"));
  klapi_setobj(state, -1, state->common->klclass.phony[KL_FLOAT], KL_CLASS);
  KLAPI_PROTECT(klapi_storeglobal(state, klapi_getstring(state, -2), -1));
  KLAPI_PROTECT(klapi_setstring(state, -2, "coroutine"));
  klapi_setobj(state, -1, state->common->klclass.phony[KL_COROUTINE], KL_CLASS);
  KLAPI_PROTECT(klapi_storeglobal(state, klapi_getstring(state, -2), -1));
  KLAPI_PROTECT(klapi_setstring(state, -2, "boolean"));
  klapi_setobj(state, -1, state->common->klclass.phony[KL_BOOL], KL_CLASS);
  KLAPI_PROTECT(klapi_storeglobal(state, klapi_getstring(state, -2), -1));
  KLAPI_PROTECT(klapi_setstring(state, -2, "closure"));
  klapi_setobj(state, -1, state->common->klclass.phony[KL_KCLOSURE], KL_CLASS);
  KLAPI_PROTECT(klapi_storeglobal(state, klapi_getstring(state, -2), -1));
  KLAPI_PROTECT(klapi_setstring(state, -2, "map"));
  klapi_setobj(state, -1, state->common->klclass.phony[KL_MAP], KL_CLASS);
  KLAPI_PROTECT(klapi_storeglobal(state, klapi_getstring(state, -2), -1));
  KLAPI_PROTECT(klapi_setstring(state, -2, "array"));
  klapi_setobj(state, -1, state->common->klclass.phony[KL_ARRAY], KL_CLASS);
  KLAPI_PROTECT(klapi_storeglobal(state, klapi_getstring(state, -2), -1));

  KLAPI_PROTECT(klapi_setstring(state, -2, "type"));
  klapi_setcfunc(state, -1, type);
  KLAPI_PROTECT(klapi_storeglobal(state, klapi_getstring(state, -2), -1));
  KLAPI_PROTECT(klapi_setstring(state, -2, "loadlib"));
  klapi_setcfunc(state, -1, loadlib);
  KLAPI_PROTECT(klapi_storeglobal(state, klapi_getstring(state, -2), -1));
  KLAPI_PROTECT(klapi_setstring(state, -2, "global"));
  klapi_setobj(state, -1, klstate_global(state), KL_MAP);
  KLAPI_PROTECT(klapi_storeglobal(state, klapi_getstring(state, -2), -1));

  klapi_pop(state, 2);
  return KL_E_NONE;
}

static KlException init_iter(KlState* state) {
  KLAPI_PROTECT(klapi_checkstack(state, 1));
  klapi_pushcfunc(state, callable_iter);
  KLAPI_PROTECT(klapi_class_newshared_method(state, state->common->klclass.phony[KL_COROUTINE], state->common->string.iter));
  klapi_pop(state, 1);
  return KL_E_NONE;
}

static KlException init_map(KlState* state) {
  KLAPI_PROTECT(klapi_checkstack(state, 2));
  KLAPI_PROTECT(klapi_pushstring(state, "weak"));
  klapi_pushcfunc(state, map_weak);
  KLAPI_PROTECT(klapi_class_newshared_method(state, state->common->klclass.phony[KL_MAP], klapi_getstring(state, -2)));

  KLAPI_PROTECT(klapi_setstring(state, -1, "customhash"));
  klapi_pushcfunc(state, map_customhash);
  KLAPI_PROTECT(klapi_class_newshared_method(state, state->common->klclass.phony[KL_MAP], klapi_getstring(state, -2)));

  KLAPI_PROTECT(klapi_setstring(state, -1, "=[]"));
  klapi_pushcfunc(state, map_index);
  KLAPI_PROTECT(klapi_class_newshared_method(state, state->common->klclass.phony[KL_MAP], klapi_getstring(state, -2)));

  KLAPI_PROTECT(klapi_setstring(state, -1, "[]="));
  klapi_pushcfunc(state, map_indexas);
  KLAPI_PROTECT(klapi_class_newshared_method(state, state->common->klclass.phony[KL_MAP], klapi_getstring(state, -2)));

  klapi_pop(state, 1);
  return KL_E_NONE;
}

static KlException array_push(KlState* state) {
  if (klapi_narg(state) < 2)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected at least two argmument");
  if (!klapi_checktypeb(state, 0, KL_ARRAY))
    return klapi_throw_internal(state, KL_E_TYPE, "expected array");
  KlArray* array = klapi_getarrayb(state, 0);
  if (kl_unlikely(!klarray_push_back(array, klstate_getmm(state),
                                     klapi_pointerb(state, 1),
                                     klapi_narg(state) - 1))) {
    return klapi_throw_internal(state, KL_E_OOM, "out of memory");
  }
  return klapi_return(state, 0);
}

static KlException array_pop(KlState* state) {
  if (klapi_narg(state) < 1)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected at least one argmument");
  if (!klapi_checktypeb(state, 0, KL_ARRAY))
    return klapi_throw_internal(state, KL_E_TYPE, "expected array");
  KlArray* array = klapi_getarrayb(state, 0);
  KlInt popcount = 0;
  if (klapi_narg(state) > 1) {
    if (!klapi_checktypeb(state, 1, KL_INT))
      return klapi_throw_internal(state, KL_E_TYPE, "expected integer as second parameter");
    popcount = klapi_getintb(state, 1);
    if (popcount < 0)
      return klapi_throw_internal(state, KL_E_INVLD, "expected a non-negative integer");
  }

  if (kl_unlikely((size_t)popcount > klarray_size(array)))
    return klapi_throw_internal(state, KL_E_INVLD,
                                "pop too many values. pop: %zu, size: %zu",
                                (size_t)popcount, klarray_size(array));
  klarray_multipop(array, popcount);
  return klapi_return(state, 0);
}

static KlException array_resize(KlState* state) {
  if (klapi_narg(state) != 2)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected exactly two argmuments");
  if (!klapi_checktypeb(state, 0, KL_ARRAY))
    return klapi_throw_internal(state, KL_E_TYPE, "expected array");
  if (!klapi_checktypeb(state, 1, KL_INT))
    return klapi_throw_internal(state, KL_E_TYPE, "expected integer as second parameter");
  KlInt newsize =  klapi_getintb(state, 1);
  if (newsize < 0)
    return klapi_throw_internal(state, KL_E_INVLD, "expected a non-negative integer");
  KlArray* array = klapi_getarrayb(state, 0);
  if (!klarray_resize(array, klstate_getmm(state), newsize))
    return klapi_throw_internal(state, KL_E_OOM, "out of memory");
  return klapi_return(state, 0);
}

static int array_sort_cmp(const void* a, const void* b) {
  const KlValue* va = klcast(const KlValue*, a);
  const KlValue* vb = klcast(const KlValue*, b);
  if (klvalue_isnumber(va) && klvalue_isnumber(vb)) {
    KlFloat x = klvalue_getnumber(va);
    KlFloat y = klvalue_getnumber(vb);
    return x < y ? -1 : x > y ? 1 : 0;
  }
  if (klvalue_isstring(va) && klvalue_isstring(vb)) {
    return strcmp(klstring_content(klvalue_getobj(va, KlString*)),
                  klstring_content(klvalue_getobj(vb, KlString*)));
  }
  return 0;
}

static KlException array_sort(KlState* state) {
  if (klapi_narg(state) != 1)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected exactly no argument");
  if (!klapi_checktypeb(state, 0, KL_ARRAY))
    return klapi_throw_internal(state, KL_E_TYPE, "expected array");
  KlArray* array = klapi_getarrayb(state, 0);
  qsort(klarray_raw(array), klarray_size(array), sizeof (KlValue), array_sort_cmp);
  return klapi_return(state, 0);
}

static KlException array_reverse(KlState* state) {
  if (klapi_narg(state) != 1)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected exactly no argument");
  if (!klapi_checktypeb(state, 0, KL_ARRAY))
    return klapi_throw_internal(state, KL_E_TYPE, "expected array");
  KlArray* array = klapi_getarrayb(state, 0);
  size_t n = klarray_size(array);
  KlValue* vals = klarray_raw(array);
  for (size_t i = 0; i < n / 2; ++i) {
    KlValue tmp = vals[i];
    vals[i] = vals[n - 1 - i];
    vals[n - 1 - i] = tmp;
  }
  return klapi_return(state, 0);
}

static KlException array_contains(KlState* state) {
  if (klapi_narg(state) != 2)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected exactly one argument");
  if (!klapi_checktypeb(state, 0, KL_ARRAY))
    return klapi_throw_internal(state, KL_E_TYPE, "expected array");
  KlArray* array = klapi_getarrayb(state, 0);
  KlValue* target = klapi_accessb(state, 1);
  size_t n = klarray_size(array);
  for (size_t i = 0; i < n; ++i) {
    KlValue* val = klarray_access(array, i);
    if (klvalue_sametype(val, target) && klvalue_sameinstance(val, target)) {
      klapi_setbool(state, -1, KL_TRUE);
      return klapi_return(state, 1);
    }
  }
  klapi_setbool(state, -1, KL_FALSE);
  return klapi_return(state, 1);
}

static KlException init_array(KlState* state) {
  KLAPI_PROTECT(klapi_checkstack(state, 2));
  KLAPI_PROTECT(klapi_pushstring(state, "resize"));
  klapi_pushcfunc(state, array_resize);
  KLAPI_PROTECT(klapi_class_newshared_method(state, state->common->klclass.phony[KL_ARRAY], klapi_getstring(state, -2)));

  KLAPI_PROTECT(klapi_setstring(state, -1, "pop"));
  klapi_pushcfunc(state, array_pop);
  KLAPI_PROTECT(klapi_class_newshared_method(state, state->common->klclass.phony[KL_ARRAY], klapi_getstring(state, -2)));

  KLAPI_PROTECT(klapi_setstring(state, -1, "push"));
  klapi_pushcfunc(state, array_push);
  KLAPI_PROTECT(klapi_class_newshared_method(state, state->common->klclass.phony[KL_ARRAY], klapi_getstring(state, -2)));

  KLAPI_PROTECT(klapi_setstring(state, -2, "sort"));
  klapi_setcfunc(state, -1, array_sort);
  KLAPI_PROTECT(klapi_class_newshared_method(state, state->common->klclass.phony[KL_ARRAY], klapi_getstring(state, -2)));

  KLAPI_PROTECT(klapi_setstring(state, -2, "reverse"));
  klapi_setcfunc(state, -1, array_reverse);
  KLAPI_PROTECT(klapi_class_newshared_method(state, state->common->klclass.phony[KL_ARRAY], klapi_getstring(state, -2)));

  KLAPI_PROTECT(klapi_setstring(state, -2, "contains"));
  klapi_setcfunc(state, -1, array_contains);
  KLAPI_PROTECT(klapi_class_newshared_method(state, state->common->klclass.phony[KL_ARRAY], klapi_getstring(state, -2)));

  klapi_pop(state, 1);
  return KL_E_NONE;
}

static KlException callable_next(KlState* state) {
  if (kl_unlikely(klapi_narg(state) < 2))
    return klapi_throw_internal(state, KL_E_ARGNO, "there should be more than 2 arguments(0 iteration variable in for loop)");
  if (klapi_nres(state) < 3)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected at least 3 returned values");
  if (klapi_nres(state) == KLAPI_VARIABLE_RESULTS)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected fixed number of returned values");
  size_t nval = klapi_nres(state) - 2;
  klapi_setframesize(state, 2);
  KLAPI_PROTECT(klapi_scall(state, klapi_accessb(state, 0), 0, nval));
  if (klapi_checktype(state, -nval, KL_NIL))
    return klapi_return(state, 0);
  return klapi_return(state, klapi_nres(state));
}

static KlException callable_iter(KlState* state) {
  if (klapi_narg(state) != 1)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected exactly one argmument(this method should be automatically called in iterration loop)");
  if (klapi_nres(state) < 4)
    return klapi_throw_internal(state, KL_E_INVLD, "expected at least 4 returned value");
  if (klapi_nres(state) == KLAPI_VARIABLE_RESULTS)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected fixed number of returned values");
  KLAPI_PROTECT(klapi_checkstack(state, 2));
  klapi_pushvalue(state, klapi_access(state, -1));
  klapi_pushvalue(state, klapi_access(state, -1));
  size_t nval = klapi_nres(state) - 3;
  KLAPI_PROTECT(klapi_scall(state, klapi_access(state, -2), 0, nval));
  if (klapi_checktype(state, -nval, KL_NIL))
    return klapi_return(state, 0);
  klapi_setcfunc(state, -klapi_framesize(state), callable_next);
  return klapi_return(state, klapi_nres(state));
}

static KlException map_weak(KlState* state) {
  if (klapi_narg(state) != 2)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected exactly two argmument");
  if (!klapi_checktype(state, -2, KL_MAP))
    return klapi_throw_internal(state, KL_E_TYPE, "expected map");
  if (!klapi_checkstring(state, -1))
    return klapi_throw_internal(state, KL_E_TYPE, "expected string(\"k\", \"v\", \"kv\")");
  KlMap* map = klapi_getmap(state, -2);
  KlString* option = klapi_getstring(state, -1);
  if (strcmp(klstring_content(option), "k") == 0) {
    klmap_setoption(map, KLMAP_OPT_WEAKKEY);
  } else if (strcmp(klstring_content(option), "v") == 0) {
    klmap_setoption(map, KLMAP_OPT_WEAKVAL);
  } else if (strcmp(klstring_content(option), "kv") == 0) {
    klmap_setoption(map, KLMAP_OPT_WEAKKEY | KLMAP_OPT_WEAKVAL);
  } else if (strcmp(klstring_content(option), "") == 0) {
    klmap_setoption(map, KLMAP_OPT_NORMAL);
  } else {
    return klapi_throw_internal(state, KL_E_INVLD, "expected string \"\", \"k\", \"v\" or \"kv\", got %s", klstring_content(option));
  }
  klapi_pop(state, 1);
  return klapi_return(state, 1);
}

static KlException map_customhash(KlState* state) {
  if (klapi_narg(state) == 0)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected at least one argument");
  if (!klapi_checktypeb(state, 0, KL_MAP))
    return klapi_throw_internal(state, KL_E_TYPE, "expected map");
  KlBool enable = KL_TRUE;
  if (klapi_narg(state) >= 2)
    enable = klapi_toboolb(state, 1);

  KlMap* map = klapi_getmapb(state, 0);
  enable == KL_TRUE ? klmap_setoption(map, KLMAP_OPT_CUSTOMHASH)
                    : klmap_clroption(map, KLMAP_OPT_CUSTOMHASH);
  klapi_pop(state, klapi_narg(state) - 1);
  return klapi_return(state, 1);
}

/* try get slot, if the slot does not exist, return key's hash */
static KlException map_getslot(KlState* state) {
  KLAPI_PROTECT(klapi_checkstack(state, 3));

  /* call hash method */
  klapi_pushvalue(state, klapi_access(state, -1));
  KlValue hashmethod;
  bool ismethod = klapi_getmethod(state, klapi_access(state, -1), klstate_common(state)->string.hash, &hashmethod);
  if (kl_unlikely(!ismethod))
    return klapi_throw_internal(state, KL_E_INVLD,
                                "no custom hash method for value with type '%s'",
                                klexec_typename_cstr(state, klapi_access(state, -1)));
  KLAPI_PROTECT(klapi_scall(state, &hashmethod, 1, 1));

  /* get hash value */
  if (kl_unlikely(!klapi_checktype(state, -1, KL_INT)))
      return klapi_throw_internal(state, KL_E_TYPE,
                                  "hashmethod should return integer, got '%s'",
                                  klexec_typename_cstr(state, klapi_access(state, -1)));
  size_t hash = klcast(size_t, klapi_getint(state, -1));
  klapi_pop(state, 1);
  /* find slot */
  KlMap* map = klapi_getmap(state, -2);
  KlType keytype = klapi_gettype(state, -1);
  KlValue eqmethod;
  ismethod = klapi_getmethod(state, klapi_access(state, -1), klstate_common(state)->string.eq, &eqmethod);
  if (kl_unlikely(!ismethod))
    return klapi_throw_internal(state, KL_E_INVLD,
                                "no equality comparison method for value with type '%s'",
                                klexec_typename_cstr(state, klapi_access(state, -1)));
  klapi_pushvalue(state, &eqmethod);  /* push it to avoid being garbage collected */

  KlMapSlot* slot = &map->slots[hash & (klmap_mask(map))];
  if (!klmap_masterslot(slot)) {
    klapi_pushint(state, klcast(KlInt, hash));
    return klapi_return(state, 1);
  }
  do {
    if (hash != slot->hash || !klvalue_checktype(&slot->key, keytype)) {
      slot = slot->next;
      continue;
    }
    /* call '==' method */
    klapi_pushvalue(state, klapi_access(state, -2));
    klapi_pushvalue(state, &slot->key);
    KLAPI_PROTECT(klapi_scall(state, &eqmethod, 2, 1));
    KlBool equal = klapi_tobool(state, -1);
    klapi_pop(state, 1);
    if (equal == KL_TRUE) {
      klapi_pushuserdata(state, slot);
      return klapi_return(state, 1);
    }
    slot = slot->next;
  } while (slot);
  klapi_pushint(state, klcast(KlInt, hash));
  return klapi_return(state, 1);
}

static KlException map_index(KlState* state) {
  if (klapi_narg(state) != 2)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected exactly two arguments");
  if (!klapi_checktypeb(state, 0, KL_MAP))
    return klapi_throw_internal(state, KL_E_TYPE, "expected map");

  KLAPI_PROTECT(klapi_checkstack(state, 2));
  klapi_pushvalue(state, klapi_access(state, -2));
  klapi_pushvalue(state, klapi_access(state, -2));
  KLAPI_PROTECT(klapi_scall(state, &klvalue_cfunc(map_getslot), 2, 1));
  if (kl_unlikely(klapi_checktype(state, -1, KL_INT)))
    return klapi_return(state, 0);
  KlMapSlot* slot = klcast(KlMapSlot*, klapi_getuserdata(state, -1));
  klapi_pushvalue(state, &slot->value);
  return klapi_return(state, 1);
}

static KlException map_indexas(KlState* state) {
  if (klapi_narg(state) != 3)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected exactly three arguments");
  if (!klapi_checktypeb(state, 0, KL_MAP))
    return klapi_throw_internal(state, KL_E_TYPE, "expected map");

  KLAPI_PROTECT(klapi_checkstack(state, 2));
  klapi_pushvalue(state, klapi_access(state, -3));
  klapi_pushvalue(state, klapi_access(state, -3));
  KLAPI_PROTECT(klapi_scall(state, &klvalue_cfunc(map_getslot), 2, 1));
  if (kl_unlikely(klapi_checktype(state, -1, KL_INT))) {
    if (kl_unlikely(!klmap_insert_hash(klapi_getmapb(state, 0),
                                       klstate_getmm(state),
                                       klapi_access(state, -3), /* key */
                                       klapi_access(state, -2), /* value */
                                       klcast(size_t, klapi_getint(state, -1) /* hash value */))))
      return klapi_throw_internal(state, KL_E_OOM, "out of memory while doing indexas");
  } else {
    KlMapSlot* slot = klcast(KlMapSlot*, klapi_getuserdata(state, -1));
    klmap_slot_setvalue(slot, klapi_access(state, -2));
  }
  return klapi_return(state, 0);
}

static KlException type(KlState* state) {
  if (klapi_narg(state) != 1)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected exactly one arguments");
  const KlString* name = klexec_typename(state, klapi_access(state, -1));
  klapi_setobj(state, -1, name, klvalue_getstringtype(name));
  return klapi_return(state, 1);
}

static KlException loadlib(KlState* state) {
  if (klapi_narg(state) != 1 && klapi_narg(state) != 2)
    return klapi_throw_internal(state, KL_E_ARGNO, "expected (sopath [, entry function])");
  if (kl_unlikely(!klapi_checkstring(state, -1) || (klapi_narg(state) == 2 && !klapi_checkstring(state, -2))))
    return klapi_throw_internal(state, KL_E_TYPE, "expected string(s)(sopath [, entry function])");
  if (klapi_narg(state) == 2) { /* make sure the sopath is on the top of stack */
    KlString* tmp = klapi_getstring(state, -2);
    klapi_setvalue(state, -2, klapi_access(state, -1));
    klapi_setvalue(state, -1, &klvalue_string(tmp));
  }
  const char* entryname = klapi_narg(state) == 1 ? NULL : klstring_content(klapi_getstring(state, -2)); 
  size_t framesize = klapi_framesize(state);
  KLAPI_PROTECT(klapi_loadlib(state, 0, entryname));
  size_t nret = klapi_framesize(state) - framesize + 1;
  return klapi_return(state, nret);
}
