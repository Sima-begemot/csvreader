#include "evaluator.h"

#include <limits.h>
#include <stdio.h>

static int checked_add(long a, long b, long *result) {
    if ((b > 0 && a > LONG_MAX - b) || (b < 0 && a < LONG_MIN - b)) {
        return 0;
    }
    *result = a + b;
    return 1;
}

static int checked_subtract(long a, long b, long *result) {
    if ((b < 0 && a > LONG_MAX + b) || (b > 0 && a < LONG_MIN + b)) {
        return 0;
    }
    *result = a - b;
    return 1;
}

static int checked_multiply(long a, long b, long *result) {
    if (a > 0) {
        if ((b > 0 && a > LONG_MAX / b) || (b < 0 && b < LONG_MIN / a)) {
            return 0;
        }
    } else if (a < 0) {
        if ((b > 0 && a < LONG_MIN / b) || (b < 0 && b < LONG_MAX / a)) {
            return 0;
        }
    }
    *result = a * b;
    return 1;
}

static int evaluate_cell(Table *table, size_t row, size_t col, long *result);

static int evaluate_operand(Table *table, const Operand *operand, long *result) {
    if (!operand->is_reference) {
        *result = operand->value;
        return 1;
    }
    return evaluate_cell(table, operand->row, operand->col, result);
}

static int evaluate_formula(Table *table, const Formula *formula, long *result) {
    long left;
    long right;

    if (!evaluate_operand(table, &formula->left, &left) ||
        !evaluate_operand(table, &formula->right, &right)) {
        return 0;
    }

    switch (formula->op) {
        case '+':
            if (!checked_add(left, right, result)) {
                fprintf(stderr, "Integer overflow while adding %ld and %ld\n", left, right);
                return 0;
            }
            return 1;
        case '-':
            if (!checked_subtract(left, right, result)) {
                fprintf(stderr, "Integer overflow while subtracting %ld and %ld\n", left, right);
                return 0;
            }
            return 1;
        case '*':
            if (!checked_multiply(left, right, result)) {
                fprintf(stderr, "Integer overflow while multiplying %ld and %ld\n", left, right);
                return 0;
            }
            return 1;
        case '/':
            if (right == 0) {
                fprintf(stderr, "Division by zero\n");
                return 0;
            }
            /// Проверить на границах!!!!


            if (left == LONG_MIN && right == -1) {
                fprintf(stderr, "Integer overflow while dividing %ld by %ld\n", left, right);
                return 0;
            }


            *result = left / right;
            return 1;

        default:
            fprintf(stderr, "Unknown operator '%c'\n", formula->op);
            return 0;
    }
}

static int evaluate_cell(Table *table, size_t row, size_t col, long *result) {
    Cell *cell = table_cell(table, row, col);

    if (cell->state == EVAL_DONE) {
        *result = cell->evaluated_value;
        return 1;
    }
    if (cell->state == EVAL_IN_PROGRESS) {
        fprintf(stderr,
                "Cycle detected row %ld, column '%s'\n",
                table->rows[row],
                table->columns[col]);
        return 0;
    }

    cell->state = EVAL_IN_PROGRESS;
    if (cell->kind == CELL_INTEGER) {
        cell->evaluated_value = cell->integer_value;
    } else if (!evaluate_formula(table, &cell->formula, &cell->evaluated_value)) {
        return 0;
    }

    cell->state = EVAL_DONE;
    *result = cell->evaluated_value;
    return 1;
}

int evaluator_evaluate_table(Table *table) {
    long trash;

    for (size_t r = 0; r < table->row_count; ++r) {
        for (size_t c = 0; c < table->column_count; ++c) {
            if (!evaluate_cell(table, r, c, &trash)) {
                fprintf(stderr,
                        "Cannot evaluate row %ld, column '%s'\n",
                        table->rows[r],
                        table->columns[c]);
                return 0;
            }
        }
    }
    return 1;
}
