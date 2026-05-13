#include "parser.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *skip_spaces(const char *p) {
    while (isspace((unsigned char)*p)) {
        ++p;
    }
    return p;
}

static int parse_reference_operand(const Table *table, const char *p, Operand *operand, const char **end_out) {
    size_t best_col = 0;
    size_t best_length = 0;
    long row_number;
    char *end;

    for (size_t i = 0; i < table->column_count; ++i) {
        size_t length = strlen(table->columns[i]);
        if (length > best_length &&
            strncmp(p, table->columns[i], length) == 0 &&
            isdigit((unsigned char)p[length])) {
            best_col = i;
            best_length = length;
        }
    }

    if (best_length == 0) {
        return 0;
    }

    errno = 0;
    row_number = strtol(p + best_length, &end, 10);
    if (errno == ERANGE || end == p + best_length || row_number <= 0) {
        return 0;
    }

    operand->is_reference = 1;
    operand->value = 0;
    operand->col = best_col;
    if (!table_find_row(table, row_number, &operand->row)) {
        fprintf(stderr, "Formula references missing row %ld\n", row_number);
        return 0;
    }

    *end_out = end;
    return 1;
}

static int parse_operand(const Table *table, const char *p, Operand *operand, const char **end_out) {
    char *end;
    long value;

    p = skip_spaces(p);
    if (((*p == '-' || *p == '+') && isdigit((unsigned char)*(p + 1))) ||
        isdigit((unsigned char)*p)) {
        errno = 0;
        value = strtol(p, &end, 10);
        if (errno == ERANGE || end == p) {
            return 0;
        }
        operand->is_reference = 0;
        operand->value = value;
        operand->row = 0;
        operand->col = 0;
        *end_out = end;
        return 1;
    }

    return parse_reference_operand(table, p, operand, end_out);
}

static int parse_formula(Table *table, Cell *cell, size_t row, size_t col) {
    const char *p = cell->source + 1;
    const char *end;

    p = skip_spaces(p);
    if (!parse_operand(table, p, &cell->formula.left, &end)) {
        fprintf(stderr,
                "Invalid formula in row %ld, column '%s': bad first argument '%s'\n",
                table->rows[row],
                table->columns[col],
                cell->source);
        return 0;
    }

    p = skip_spaces(end);
    if (*p != '+' && *p != '-' && *p != '*' && *p != '/') {
        fprintf(stderr,
                "Invalid formula in row %ld, column '%s': bad operator '%s'\n",
                table->rows[row],
                table->columns[col],
                cell->source);
        return 0;
    }
    cell->formula.op = *p;
    ++p;

    if (!parse_operand(table, p, &cell->formula.right, &end)) {
        fprintf(stderr,
                "Invalid formula in row %ld, column '%s': bad second argument '%s'\n",
                table->rows[row],
                table->columns[col],
                cell->source);
        return 0;
    }

    p = skip_spaces(end);
    if (*p != '\0') {
        fprintf(stderr,
                "Invalid formula in row %ld, column '%s': unexpected tail '%s'\n",
                table->rows[row],
                table->columns[col],
                p);
        return 0;
    }

    return 1;
}

int parser_parse_all_formulas(Table *table) {
    for (size_t r = 0; r < table->row_count; ++r) {
        for (size_t c = 0; c < table->column_count; ++c) {
            Cell *cell = table_cell(table, r, c);
            if (cell->kind == CELL_FORMULA && !parse_formula(table, cell, r, c)) {
                return 0;
            }
        }
    }
    return 1;
}
