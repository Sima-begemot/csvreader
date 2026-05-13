#include "table.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int parse_row_number(const char *text, long *row_number) {
    long parsed;

    if (!table_parse_long(text, &parsed) || parsed <= 0) {
        return 0;
    }

    *row_number = parsed;
    return 1;
}

static void cleanup_uncommitted_row(Table *table, size_t first_cell, size_t cell_count) {
    for (size_t i = 0; i < cell_count; ++i) {
        free(table->cells[first_cell + i].source);
        table->cells[first_cell + i].source = NULL;
    }
}

void table_init(Table *table) {
    table->columns = NULL;
    table->rows = NULL;
    table->cells = NULL;
    table->column_count = 0;
    table->row_count = 0;
}

void table_free(Table *table) {
    size_t total_cells;

    if (table->columns != NULL) {
        for (size_t i = 0; i < table->column_count; ++i) {
            free(table->columns[i]);
        }
    }
    free(table->columns);
    free(table->rows);

    total_cells = table->row_count * table->column_count;
    if (table->cells != NULL) {
        for (size_t i = 0; i < total_cells; ++i) {
            free(table->cells[i].source);
        }
    }
    free(table->cells);

    table_init(table);
}

size_t table_cell_index(const Table *table, size_t row, size_t col) {
    return row * table->column_count + col;
}

Cell *table_cell(Table *table, size_t row, size_t col) {
    return &table->cells[table_cell_index(table, row, col)];
}
///нужна константая еще

const Cell *table_const_cell(const Table *table, size_t row, size_t col) {
    return &table->cells[table_cell_index(table, row, col)];
}


int table_find_row(const Table *table, long row_number, size_t *index_out) {
    for (size_t i = 0; i < table->row_count; ++i) {
        if (table->rows[i] == row_number) {
            *index_out = i;
            return 1;
        }
    }
    return 0;
}

int table_parse_long(const char *text, long *value) {
    char *end;
    long parsed;

    if (text == NULL || *text == '\0') {
        return 0;
    }

    errno = 0;
    parsed = strtol(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0') {
        return 0;
    }

    *value = parsed;
    return 1;
}

char *table_duplicate_trimmed(const char *begin, const char *end) {
    size_t length;
    char *copy;

    while (begin < end && isspace((unsigned char)*begin)) {
        ++begin;
    }
    while (end > begin && isspace((unsigned char)*(end - 1))) {
        --end;
    }

    length = (size_t)(end - begin);
    copy = malloc(length + 1);
    if (copy == NULL) {
        return NULL;
    }
    memcpy(copy, begin, length);
    copy[length] = '\0';
    return copy;
}

int table_parse_header(Table *table, char **fields, size_t field_count) {
    size_t i;

    if (field_count < 2 || fields[0][0] != '\0') {
        fprintf(stderr, "Invalid header: first cell must be empty and at least one column is required\n");
        return 0;
    }

    table->column_count = field_count - 1;
    table->columns = calloc(table->column_count, sizeof(*table->columns));
    if (table->columns == NULL) {
        fprintf(stderr, "Out of memory\n");
        return 0;
    }

    for (i = 0; i < table->column_count; ++i) {
        if (fields[i + 1][0] == '\0') {
            fprintf(stderr, "Invalid header: empty column name\n");
            return 0;
        }
        for (size_t existing = 0; existing < i; ++existing) {
            if (strcmp(table->columns[existing], fields[i + 1]) == 0) {
                fprintf(stderr, "Invalid header: duplicate column name '%s'\n", fields[i + 1]);
                return 0;
            }
        }

        table->columns[i] = table_duplicate_trimmed(fields[i + 1],fields[i + 1] + strlen(fields[i + 1]));
        if (table->columns[i] == NULL) {
            fprintf(stderr, "Out of memory\n");
            return 0;
        }
    }

    return 1;
}

int table_append_row(Table *table, char **fields, size_t field_count, size_t line_number) {
    long row_number;
    size_t duplicate_row;
    long *new_rows;
    Cell *new_cells;

    if (field_count != table->column_count + 1) {
        fprintf(stderr,
                "Invalid table at line %lu: expected %lu fields, got %lu\n",
                (unsigned long)line_number,
                (unsigned long)(table->column_count + 1),
                (unsigned long)field_count);
        return 0;
    }

    if (!parse_row_number(fields[0], &row_number)) {
        fprintf(stderr, "Invalid row number at line %lu: '%s'\n", (unsigned long)line_number, fields[0]);
        return 0;
    }
    if (table_find_row(table, row_number, &duplicate_row)) {
        fprintf(stderr, "Invalid table at line %lu: duplicate row number %ld\n", (unsigned long)line_number, row_number);
        return 0;
    }

    size_t old_total = table->row_count * table->column_count;
    size_t new_total = old_total + table->column_count;

    new_rows = realloc(table->rows, (table->row_count + 1) * sizeof(*new_rows));
    if (new_rows == NULL) {
        fprintf(stderr, "Out of memory\n");
        return 0;
    }
    table->rows = new_rows;

    new_cells = realloc(table->cells, new_total * sizeof(*new_cells));
    if (new_cells == NULL) {
        fprintf(stderr, "Out of memory\n");
        return 0;
    }
    table->cells = new_cells;

    table->rows[table->row_count] = row_number;
    for (size_t c = 0; c < table->column_count; ++c) {
        Cell *cell = &table->cells[old_total + c];
        const char *text = fields[c + 1];

        memset(cell, 0, sizeof(*cell));
        cell->state = EVAL_NOT_STARTED;

        if (text[0] == '\0') {
            fprintf(stderr,
                    "Invalid table at line %lu, column '%s': empty cell\n",
                    (unsigned long)line_number,
                    table->columns[c]);
            cleanup_uncommitted_row(table, old_total, c + 1);
            return 0;
        }

        cell->source = table_duplicate_trimmed(text, text + strlen(text));
        if (cell->source == NULL) {
            fprintf(stderr, "Out of memory\n");
            cleanup_uncommitted_row(table, old_total, c + 1);
            return 0;
        }

        if (cell->source[0] == '=') {
            cell->kind = CELL_FORMULA;
        } else {
            cell->kind = CELL_INTEGER;
            if (!table_parse_long(cell->source, &cell->integer_value)) {
                fprintf(stderr,
                        "Invalid integer at line %lu, column '%s': '%s'\n",
                        (unsigned long)line_number,
                        table->columns[c],
                        cell->source);
                cleanup_uncommitted_row(table, old_total, c + 1);
                return 0;
            }
            cell->evaluated_value = cell->integer_value;
        }
    }

    ++table->row_count;
    return 1;
}
