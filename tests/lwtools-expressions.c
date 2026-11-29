/* Focused LWTOOLS expression regressions for compiler-sized address sums.
   Built against lwlib by flake.nix (checkPhase); no emulator or target answers. */
#include <assert.h>
#include <stdio.h>
#include <limits.h>
#include <string.h>
#include "lw_expr.h"

static int resolve;
static int values[128];
static lw_expr_t expansion;

static lw_expr_t special(int kind, void *pointer, void *priv)
{
    (void)priv;
    if (kind == 99) return lw_expr_copy(expansion);
    if (!resolve) return NULL;
    return lw_expr_build(lw_expr_type_int, *(int *)pointer + kind);
}

static lw_expr_t variable(char *name, void *priv)
{
    (void)priv;
    if (!strcmp(name, "expansion")) return lw_expr_copy(expansion);
    if (!resolve) return NULL;
    if (!strcmp(name, "pending")) return lw_expr_build(lw_expr_type_int, 19);
    assert(!strcmp(name, "other"));
    return lw_expr_build(lw_expr_type_int, 23);
}

static void append(lw_expr_t sum, lw_expr_t term)
{
    lw_expr_add_operand(sum, term);
    lw_expr_destroy(term);
}

static void check(int mode, int n)
{
    int i, expected = 0;
    lw_expr_t sum = lw_expr_build(lw_expr_type_int, 0);
    lw_expr_t copy;
    sum->type = lw_expr_type_oper;
    sum->value = lw_expr_oper_plus;
    for (i = 0; i < n; i++) {
        values[i] = i % 7;
        append(sum, lw_expr_build(lw_expr_type_special, 1, &values[i]));
        expected += values[i] + 1;
    }
    if (mode == 1) { /* Same identity must combine. */
        append(sum, lw_expr_build(lw_expr_type_special, 1, &values[0]));
        expected += values[0] + 1;
    } else if (mode == 2) { /* Pointer alone is not a special's identity. */
        append(sum, lw_expr_build(lw_expr_type_special, 2, &values[0]));
        expected += values[0] + 2;
    } else if (mode == 3) {
        lw_expr_t coefficient = lw_expr_build(lw_expr_type_int, -2);
        lw_expr_t term = lw_expr_build(lw_expr_type_special, 1, &values[0]);
        append(sum, lw_expr_build(lw_expr_type_oper, lw_expr_oper_times,
                                 coefficient, term));
        lw_expr_destroy(coefficient); lw_expr_destroy(term);
        expected -= 2 * (values[0] + 1);
    } else if (mode == 4) {
        append(sum, lw_expr_build(lw_expr_type_var, "pending"));
        expected += 19;
    } else if (mode == 5) { /* Nonaffine product uses the general path. */
        lw_expr_t x = lw_expr_build(lw_expr_type_special, 1, &values[0]);
        lw_expr_t y = lw_expr_build(lw_expr_type_special, 1, &values[1]);
        append(sum, lw_expr_build(lw_expr_type_oper, lw_expr_oper_times, x, y));
        expected += (values[0] + 1) * (values[1] + 1);
        lw_expr_destroy(x); lw_expr_destroy(y);
    }
    append(sum, lw_expr_build(lw_expr_type_int, 7));
    append(sum, lw_expr_build(lw_expr_type_int, -3));
    expected += 4;
    copy = lw_expr_copy(sum);
    assert(lw_expr_compare(sum, copy));
    lw_expr_destroy(copy);
    resolve = 0;
    lw_expr_simplify(sum, NULL);
    resolve = 1;
    lw_expr_simplify(sum, NULL);
    assert(lw_expr_istype(sum, lw_expr_type_int));
    assert(lw_expr_intval(sum) == expected);
    lw_expr_destroy(sum);
}

/* Large unresolved prefixes must cancel before their values are available. */
static void cancellation(int n)
{
    int i;
    lw_expr_t prefix = lw_expr_build(lw_expr_type_int, 0), a, b, e, seven;
    prefix->type = lw_expr_type_oper;
    prefix->value = lw_expr_oper_plus;
    resolve = 0;
    for (i = 0; i < n; i++)
        append(prefix, lw_expr_build(lw_expr_type_special, 1, &values[i]));
    append(prefix, lw_expr_build(lw_expr_type_var, "pending"));
    seven = lw_expr_build(lw_expr_type_int, 7);
    a = lw_expr_build(lw_expr_type_oper, lw_expr_oper_plus, prefix, seven);
    e = lw_expr_build(lw_expr_type_oper, lw_expr_oper_minus, a, prefix);
    lw_expr_simplify(e, NULL);
    assert(lw_expr_istype(e, lw_expr_type_int) && lw_expr_intval(e) == 7);
    lw_expr_destroy(e);
    lw_expr_destroy(a);

    /* Signed coefficients cancel too, including separately allocated names. */
    a = lw_expr_build(lw_expr_type_int, -3);
    b = lw_expr_build(lw_expr_type_oper, lw_expr_oper_times, a, prefix);
    lw_expr_destroy(a);
    a = lw_expr_build(lw_expr_type_int, 2);
    e = lw_expr_build(lw_expr_type_oper, lw_expr_oper_times, a, prefix);
    lw_expr_destroy(a);
    a = lw_expr_build(lw_expr_type_oper, lw_expr_oper_plus, b, e);
    lw_expr_destroy(b); lw_expr_destroy(e);
    e = lw_expr_build(lw_expr_type_oper, lw_expr_oper_plus, a, prefix);
    lw_expr_simplify(e, NULL);
    assert(lw_expr_istype(e, lw_expr_type_int) && lw_expr_intval(e) == 0);
    lw_expr_destroy(e); lw_expr_destroy(a);

    /* Handler expansion owns a large sum; test unresolved and resolved output. */
    expansion = prefix;
    b = lw_expr_build(lw_expr_type_special, 99, &values[0]);
    e = lw_expr_build(lw_expr_type_oper, lw_expr_oper_minus, b, prefix);
    lw_expr_simplify(e, NULL);
    assert(lw_expr_istype(e, lw_expr_type_int) && lw_expr_intval(e) == 0);
    lw_expr_destroy(e);
    lw_expr_destroy(b);

    /* The variable handler also transfers an independently owned compound. */
    b = lw_expr_build(lw_expr_type_var, "expansion");
    lw_expr_simplify(b, NULL);
    a = lw_expr_copy(prefix);
    lw_expr_simplify(a, NULL);
    assert(lw_expr_compare(a, b));
    lw_expr_destroy(a);
    e = lw_expr_build(lw_expr_type_oper, lw_expr_oper_minus, b, prefix);
    lw_expr_destroy(b);
    lw_expr_simplify(e, NULL);
    assert(lw_expr_istype(e, lw_expr_type_int) && lw_expr_intval(e) == 0);
    lw_expr_destroy(e);

    /* U - prefix retains signed terms until evaluation becomes possible. */
    a = lw_expr_build(lw_expr_type_var, "other");
    e = lw_expr_build(lw_expr_type_oper, lw_expr_oper_minus, a, prefix);
    lw_expr_simplify(e, NULL);
    resolve = 1;
    lw_expr_simplify(e, NULL);
    i = 23 - 19;
    for (int j = 0; j < n; j++) i -= values[j] + 1;
    assert(lw_expr_istype(e, lw_expr_type_int) && lw_expr_intval(e) == i);
    lw_expr_destroy(e);
    lw_expr_destroy(a);
    lw_expr_destroy(prefix);
    lw_expr_destroy(seven);
    expansion = NULL;
    printf("PASS: affine cancellation/handler/evaluation N=%d\n", n);
}

static void cancellation_order(void)
{
    int a = 1, b = INT_MAX, c = -INT_MAX;
    lw_expr_t sum = lw_expr_build(lw_expr_type_int, 0);
    lw_expr_t atom = lw_expr_build(lw_expr_type_special, 0, &a);
    lw_expr_t minus = lw_expr_build(lw_expr_type_int, -1);
    struct lw_expr_opers *o;
    sum->type = lw_expr_type_oper;
    sum->value = lw_expr_oper_plus;
    lw_expr_add_operand(sum, atom);
    append(sum, lw_expr_build(lw_expr_type_oper, lw_expr_oper_times, minus, atom));
    append(sum, lw_expr_build(lw_expr_type_special, 0, &b));
    append(sum, lw_expr_build(lw_expr_type_special, 0, &c));
    lw_expr_add_operand(sum, atom);
    lw_expr_destroy(atom); lw_expr_destroy(minus);
    resolve = 0;
    lw_expr_simplify(sum, NULL);
    assert(sum->type == lw_expr_type_oper && sum->value == lw_expr_oper_plus);
    o = sum->operands;
    assert(o && o->p->type == lw_expr_type_special && o->p->value2 == &b);
    o = o->next;
    assert(o && o->p->type == lw_expr_type_special && o->p->value2 == &c);
    o = o->next;
    assert(o && o->p->type == lw_expr_type_special && o->p->value2 == &a);
    assert(!o->next);
    resolve = 1;
    lw_expr_simplify(sum, NULL);
    assert(lw_expr_istype(sum, lw_expr_type_int) && lw_expr_intval(sum) == 1);
    lw_expr_destroy(sum);
    puts("PASS: cancellation/reappearance order B+C+A and safe INT_MAX evaluation");
}

/* Stable leaves, rejected self-containing results and owned compound results. */
static void leaf_handlers(void)
{
    int kind, i;
    resolve = 0;
    for (kind = 0; kind < 2; kind++) {
        lw_expr_t leaf = kind ? lw_expr_build(lw_expr_type_var, "pending")
                             : lw_expr_build(lw_expr_type_special, 1, &values[0]);
        lw_expr_t copy = lw_expr_copy(leaf);
        for (i = 0; i < 128; i++) lw_expr_simplify(leaf, NULL);
        assert(lw_expr_compare(leaf, copy));
        lw_expr_destroy(copy);
        lw_expr_destroy(leaf);

        leaf = kind ? lw_expr_build(lw_expr_type_var, "expansion")
                    : lw_expr_build(lw_expr_type_special, 99, &values[0]);
        copy = lw_expr_copy(leaf);
        /* Equal and nested self references must be rejected, not adopted. */
        expansion = lw_expr_copy(leaf);
        lw_expr_simplify(leaf, NULL);
        assert(lw_expr_compare(leaf, copy));
        lw_expr_destroy(expansion);
        expansion = lw_expr_build(lw_expr_type_oper, lw_expr_oper_plus, leaf, copy);
        lw_expr_simplify(leaf, NULL);
        assert(lw_expr_compare(leaf, copy));
        lw_expr_destroy(expansion);
        lw_expr_destroy(copy);

        /* A compound needing operator normalization still reaches fixed point. */
        copy = lw_expr_build(lw_expr_type_int, 7);
        expansion = lw_expr_build(lw_expr_type_oper, lw_expr_oper_neg, copy);
        lw_expr_simplify(leaf, NULL);
        assert(lw_expr_istype(leaf, lw_expr_type_int) && lw_expr_intval(leaf) == -7);
        lw_expr_destroy(copy);
        lw_expr_destroy(expansion);
        lw_expr_destroy(leaf);
        expansion = NULL;
    }
    puts("PASS: stable leaves, containment rejection, compound fixed point");
}

int main(void)
{
    int mode, n;
    lw_expr_set_special_handler(special);
    lw_expr_set_var_handler(variable);
    for (n = 32; n <= 128; n *= 2) {
        for (mode = 0; mode < 6; mode++) check(mode, n);
        cancellation(n);
    }
    cancellation_order();
    leaf_handlers();
    puts("PASS: distinct/duplicate/kind/composite/variable expression sums");
    return 0;
}
