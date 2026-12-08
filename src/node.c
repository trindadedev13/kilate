#include "kilate/node.h"

#include <kilate/string.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "kilate/bool.h"
#include "kilate/debug.h"
#include "kilate/environment.h"
#include "kilate/interpreter.h"
#include "kilate/util.h"
#include "kilate/vector.h"

void
node_delete (node_t *n)
{
        if (n == NULL)
                return;

        if (n->type == NODE_FUNCTION)
        {
                if (n->function_n.name)
                        sfree ((void **)&n->function_n.name);

                if (n->function_n.return_type != NULL)
                        sfree ((void **)&n->function_n.return_type);

                if (n->function_n.body)
                {
                        for (size_t j = 0; j < n->function_n.body->size; ++j)
                        {
                                node_t *body_node = (node_t *)vector_get (
                                    n->function_n.body, j);

                                if (body_node != NULL)
                                {
                                        node_delete (body_node);
                                }
                        }
                        vector_delete (n->function_n.body);
                }

                if (n->function_n.params)
                {
                        for (size_t i = 0; i < n->function_n.params->size; ++i)
                        {
                                param_node_t *param
                                    = (param_node_t *)vector_get (
                                        n->function_n.params, i);
                                node_delete (param);
                        }

                        vector_delete (n->function_n.params);
                }
        }
        else if (n->type == NODE_IMPORT)
        {
                if (n->import_n.path)
                        sfree ((void **)&n->import_n.path);
        }
        else if (n->type == NODE_CALL)
        {
                if (n->call_n.name)
                        sfree ((void **)&n->call_n.name);

                if (n->call_n.args)
                {
                        for (size_t i = 0; i < n->call_n.args->size; ++i)
                        {
                                arg_node_t *arg = (arg_node_t *)vector_get (
                                    n->call_n.args, i);
                                node_delete (arg);
                        }
                        vector_delete (n->call_n.args);
                }
        }
        else if (n->type == NODE_VARDECL)
        {
                if (n->vardecl_n.name)
                        sfree ((void **)&n->vardecl_n.name);
                if (n->vardecl_n.type)
                        sfree ((void **)&n->vardecl_n.type);
        }
        memset (n, 0, sizeof *n);
}

int
node_copy (node_t *dst, node_t *n)
{
        if (!n)
                return false;

        if (!dst)
                return false;

        memset (dst, 0, sizeof *dst);
        dst->type = n->type;

        if (n->type == NODE_FUNCTION || n->type == NODE_NATIVE_FUNCTION)
        {
                dst->function_n.name
                    = n->function_n.name ? strdup (n->function_n.name) : NULL;

                dst->function_n.return_type
                    = n->function_n.return_type
                          ? strdup (n->function_n.return_type)
                          : NULL;

                if (n->function_n.body)
                {
                        dst->function_n.body = vector_make (sizeof (node_t));
                        vector_reserve (dst->function_n.body,
                                        n->function_n.body->size);
                        for (size_t i = 0; i < n->function_n.body->size; ++i)
                        {
                                node_t *child = (node_t *)vector_get (
                                    n->function_n.body, i);

                                node_t copy;
                                if (!node_copy (&copy, child))
                                        return false;

                                vector_push_back (dst->function_n.body, &copy);
                        }
                }

                if (n->function_n.params)
                {
                        dst->function_n.params
                            = vector_make (sizeof (param_node_t));
                        vector_reserve (dst->function_n.params,
                                        n->function_n.params->size);
                        for (size_t i = 0; i < n->function_n.params->size; ++i)
                        {
                                param_node_t *param
                                    = (param_node_t *)vector_get (
                                        n->function_n.params, i);

                                param_node_t copy;
                                if (!node_copy (&copy, param))
                                        return false;

                                vector_push_back (dst->function_n.params,
                                                  &copy);
                        }
                }

                dst->function_n.native = n->function_n.native;
                if (n->type == NODE_NATIVE_FUNCTION)
                {
                        dst->function_n.native_fn = n->function_n.native_fn;
                }
        }
        else if (n->type == NODE_CALL)
        {
                dst->call_n.name
                    = n->call_n.name ? strdup (n->call_n.name) : NULL;

                if (n->call_n.args)
                {
                        dst->call_n.args = vector_make (sizeof (arg_node_t));
                        vector_reserve (dst->call_n.args,
                                        n->call_n.args->size);
                        for (size_t i = 0; i < n->call_n.args->size; ++i)
                        {
                                arg_node_t *arg = (arg_node_t *)vector_get (
                                    n->call_n.args, i);

                                arg_node_t arg_copy;
                                if (!node_copy (&arg_copy, arg))
                                        return false;

                                vector_push_back (dst->call_n.args, &arg_copy);
                        }
                }
        }
        else if (n->type == NODE_RETURN)
        {
                value_copy (&dst->return_n, &n->return_n);
        }
        else if (n->type == NODE_VARDECL)
        {
                dst->vardecl_n.name
                    = n->vardecl_n.name ? strdup (n->vardecl_n.name) : NULL;

                dst->vardecl_n.type
                    = n->vardecl_n.type ? strdup (n->vardecl_n.type) : NULL;

                dst->vardecl_n.value.type = n->vardecl_n.value.type;
                value_copy (&dst->vardecl_n.value, &n->vardecl_n.value);
        }
        else if (n->type == NODE_IMPORT)
        {
                dst->import_n.path = strdup (n->import_n.path);
        }
        else if (n->type == NODE_ARG)
        {
                value_copy (&dst->arg_n, &n->arg_n);
        }
        else if (n->type == NODE_PARAM)
        {
                dst->param_n.kind = n->param_n.kind;
                dst->param_n.name
                    = (n->param_n.name) ? strdup (n->param_n.name) : NULL;
        }
        else if (n->type == NODE_NATIVEDECL)
        {
                dst->nativedecl_n.name = n->nativedecl_n.name
                                             ? strdup (n->nativedecl_n.name)
                                             : NULL;

                dst->nativedecl_n.return_type
                    = n->nativedecl_n.return_type
                          ? strdup (n->nativedecl_n.return_type)
                          : NULL;

                if (n->nativedecl_n.body)
                {
                        dst->nativedecl_n.body = vector_make (sizeof (node_t));
                        vector_reserve (dst->nativedecl_n.body,
                                        n->nativedecl_n.body->size);
                        for (size_t i = 0; i < n->nativedecl_n.body->size; ++i)
                        {
                                node_t *child = (node_t *)vector_get (
                                    n->nativedecl_n.body, i);

                                node_t copy;
                                if (!node_copy (&copy, child))
                                        return false;

                                vector_push_back (dst->nativedecl_n.body,
                                                  &copy);
                        }
                }

                if (n->nativedecl_n.params)
                {
                        dst->nativedecl_n.params
                            = vector_make (sizeof (param_node_t));
                        vector_reserve (dst->nativedecl_n.params,
                                        n->nativedecl_n.params->size);
                        for (size_t i = 0; i < n->nativedecl_n.params->size;
                             ++i)
                        {
                                param_node_t *param
                                    = (param_node_t *)vector_get (
                                        n->nativedecl_n.params, i);

                                node_t copy;
                                if (!node_copy (&copy, param))
                                        return false;

                                vector_push_back (dst->nativedecl_n.params,
                                                  &copy);
                        }
                }
        }
        return true;
}

const char *
node_kind_tostr (node_kind_t k)
{
        switch (k)
        {
        case NODE_INVALID:
                return "Invalid";
        case NODE_FUNCTION:
                return "Function";
        case NODE_NATIVE_FUNCTION:
                return "NativeFunction";
        case NODE_CALL:
                return "Call";
        case NODE_RETURN:
                return "Return";
        case NODE_IMPORT:
                return "Import";
        case NODE_ARG:
                return "Arg";
        case NODE_PARAM:
                return "Param";
        case NODE_VARDECL:
                return "VarDecl";
        case NODE_NATIVEDECL:
                return "NativeDecl";
        default:
                return "-1";
        };
}

const char *
node_value_kind_to_str (node_value_kind_t type)
{
        switch (type)
        {
        case NODE_VALUE_TYPE_INT:
                return "Int";
        case NODE_VALUE_TYPE_UINT:
                return "UInt";
        case NODE_VALUE_TYPE_FLOAT:
                return "Float";
        case NODE_VALUE_TYPE_LONG:
                return "Long";
        case NODE_VALUE_TYPE_STRING:
                return "String";
        case NODE_VALUE_TYPE_BOOL:
                return "Bool";
        case NODE_VALUE_TYPE_VAR:
                return "Var";
        case NODE_VALUE_TYPE_FUNC:
                return "Func";
        case NODE_VALUE_TYPE_FUNC_OR_VAR:
                return "FuncOrVar";
        case NODE_VALUE_TYPE_CALL:
                return "Call";
        case NODE_VALUE_TYPE_ANY:
                return "Any";
        default:
                return str_format ("%d", type);
        }
}

node_value_kind_t
str_to_node_value_kind (const char *value)
{
#define ct(str) str_equals (value, str)

        if (ct ("String"))
                return NODE_VALUE_TYPE_STRING;
        else if (ct ("Bool"))
                return NODE_VALUE_TYPE_BOOL;
        else if (ct ("Int"))
                return NODE_VALUE_TYPE_INT;
        else if (ct ("UInt"))
                return NODE_VALUE_TYPE_UINT;
        else if (ct ("Float"))
                return NODE_VALUE_TYPE_FLOAT;
        else if (ct ("Long"))
                return NODE_VALUE_TYPE_LONG;
        else if (ct ("Any"))
                return NODE_VALUE_TYPE_ANY;
        else
                return -1;

#undef ct
}

static bool
is_lit (node_value_kind_t kind)
{
        switch (kind)
        {
        case NODE_VALUE_TYPE_BOOL:
        case NODE_VALUE_TYPE_INT:
        case NODE_VALUE_TYPE_UINT:
        case NODE_VALUE_TYPE_FLOAT:
        case NODE_VALUE_TYPE_LONG:
        case NODE_VALUE_TYPE_STRING:
                return true;
        default:
                return false;
        };
}

const char *
value_to_str (value_t value)
{
        safe_value_t v = { .value = value, .type = value.type };
        return safe_to_string (v);
}

static int
value_copy_node (value_t *dst, node_t *src)
{
        if (!src) return true;

        node_t *copy = calloc (1, sizeof *copy);
        if (!copy)
                return false;

        if (!node_copy (copy, src))
        {
                node_delete (copy);
                sfree ((void **)&copy);
                return false;
        }

        dst->n = copy;
        return true;
}

int
value_copy (value_t *dst, value_t *src)
{
        if (!dst || !src)
                return false;

        memset (dst, 0, sizeof *dst);
        dst->type = src->type;

        switch (src->type)
        {
        case NODE_VALUE_TYPE_INT:
                dst->i = src->i;
                return true;
        case NODE_VALUE_TYPE_UINT:
                dst->u = src->u;
                return true;
        case NODE_VALUE_TYPE_BOOL:
                dst->b = src->b;
                return true;
        case NODE_VALUE_TYPE_FLOAT:
                dst->f = src->f;
                return true;
        case NODE_VALUE_TYPE_LONG:
                dst->l = src->l;
                return true;

        case NODE_VALUE_TYPE_STRING:
        case NODE_VALUE_TYPE_VAR:
                if (!src->s)
                        return true; /* NULL string, keep NULL */
                dst->s = strdup (src->s);
                return dst->s != NULL;

        case NODE_VALUE_TYPE_CALL:
        case NODE_VALUE_TYPE_FUNC:
                return value_copy_node (dst, src->n);

        case NODE_VALUE_TYPE_ANY:
                /* Any is treated as void *, shallow on purpose */
                dst->v = src->v;
                return true;

        case NODE_VALUE_TYPE_FUNC_OR_VAR:
                /* see note below */
                dst->s = src->s ? strdup (src->s) : NULL;
                return !src->s || dst->s != NULL;
        default:
                return false;
        }
}
safe_value_t
get_safe_value (interpreter_t *inter, arg_node_t *arg)
{
        return get_safe_value_ex (inter, inter->env, arg);
}

safe_value_t
get_safe_value_ex (interpreter_t *inter, env_t *env, arg_node_t *arg)
{
        safe_value_t result = { 0 };

        printd ("node::get_safe_value+3: %s\n",
                node_value_kind_to_str (arg->arg_n.type));
        if (arg->arg_n.type == NODE_VALUE_TYPE_VAR)
        {
                printd ("node::get_safe_value+7: %s\n", arg->arg_n.s);
                printd ("env=%p\n", (void *)env);
                printd ("arg=%p\n", (void *)arg);
                printd ("name=%p\n", (void *)arg->arg_n.s);
                printd ("name=%s\n", arg->arg_n.s);

                node_t *var = env_getvar (env, arg->arg_n.s);
                if (var)
                {
                        printd (
                            "node::get_safe_value+7: var(%s) = value(%s)\n",
                            var->vardecl_n.name,
                            node_value_kind_to_str (
                                var->vardecl_n.value.type));
                        if (!is_lit (var->vardecl_n.value.type))
                        {
                                arg_node_t arg
                                    = { .arg_n = var->vardecl_n.value };
                                safe_value_t sv
                                    = get_safe_value_ex (inter, env, &arg);
                                result = sv;
                        }
                        else
                        {
                                result.type = var->vardecl_n.value.type;
                                result.value = var->vardecl_n.value;
                        }
                }
        }
        else if (arg->arg_n.type == NODE_VALUE_TYPE_CALL)
        {
                call_node_t *call = arg->arg_n.n;
                if (call)
                {
                        printd ("node::get_safe_value+23: fn(%s)\n",
                                node_kind_tostr (call->type));
                        interpreter_result_t ret
                            = interpreter_run_node (inter, call);
                        result.type = ret.value.type;
                        result.value = ret.value;
                }
        }
        else
        {
                printd ("node::get_safe_value::342: %s\n",
                        node_value_kind_to_str (arg->arg_n.type));
                result.type = arg->arg_n.type;
                result.value = arg->arg_n;
                if (arg->arg_n.type == NODE_VALUE_TYPE_UINT)
                {
                        printd ("node::get_safe_value::348: %u\n",
                                arg->arg_n.u);
                }
        }

        return result;
}

int32_t
safe_to_int (safe_value_t v)
{
        switch (v.type)
        {
        case NODE_VALUE_TYPE_INT:
                return v.value.i;
        case NODE_VALUE_TYPE_LONG:
                return (int32_t)v.value.l;
        case NODE_VALUE_TYPE_FLOAT:
                return (int32_t)v.value.f;
        case NODE_VALUE_TYPE_BOOL:
                return v.value.b ? 1 : 0;
        case NODE_VALUE_TYPE_STRING:
                return str_to_int (v.value.s);
        default:
                return 0;
        }
}

uint32_t
safe_to_uint (safe_value_t v)
{
        switch (v.type)
        {
        case NODE_VALUE_TYPE_INT:
                return (uint32_t)v.value.i;
        case NODE_VALUE_TYPE_UINT:
                return v.value.u;
        case NODE_VALUE_TYPE_LONG:
                return (uint32_t)v.value.l;
        case NODE_VALUE_TYPE_FLOAT:
                return (uint32_t)v.value.f;
        case NODE_VALUE_TYPE_BOOL:
                return v.value.b ? 1 : 0;
        case NODE_VALUE_TYPE_STRING:
                return str_to_int (v.value.s);
        default:
                return 0;
        }
}

float
safe_to_float (safe_value_t v)
{
        switch (v.type)
        {
        case NODE_VALUE_TYPE_FLOAT:
                return v.value.f;
        case NODE_VALUE_TYPE_INT:
                return (float)v.value.i;
        case NODE_VALUE_TYPE_LONG:
                return (float)v.value.l;
        case NODE_VALUE_TYPE_BOOL:
                return v.value.b ? 1.0f : 0.0f;
        case NODE_VALUE_TYPE_STRING:
                return str_to_float (v.value.s);
        default:
                return 0.0f;
        }
}

char *
safe_to_string (safe_value_t v)
{
        switch (v.type)
        {
        case NODE_VALUE_TYPE_STRING:
                return v.value.s;
        case NODE_VALUE_TYPE_INT:
        {
                static char buf[32];
                snprintf (buf, sizeof (buf), "%d", v.value.i);
                return buf;
        }
        case NODE_VALUE_TYPE_UINT:
        {
                static char buf[32];
                snprintf (buf, sizeof (buf), "%d", v.value.u);
                return buf;
        }
        case NODE_VALUE_TYPE_FLOAT:
        {
                static char buf[32];
                snprintf (buf, sizeof (buf), "%f", v.value.f);
                return buf;
        }
        case NODE_VALUE_TYPE_BOOL:
                return v.value.b ? "true" : "false";
        default:
        {
                static char buf[2];
                snprintf (buf, sizeof (buf), "%d", v.type);
                buf[1] = '\0';
                return buf;
        }
        };
}
