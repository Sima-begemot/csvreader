#ifndef TABLE_H
#define TABLE_H

#include <stddef.h>

typedef enum {
    CELL_INTEGER,
    CELL_FORMULA
} CellKind;

typedef enum {
    EVAL_NOT_STARTED,
    EVAL_IN_PROGRESS,
    EVAL_DONE
} EvalState;

typedef struct {
    int is_reference;
    long value;
    size_t row;
    size_t col;
} Operand;

typedef struct {
    Operand left;
    Operand right;
    char op;
} Formula;

typedef struct {
    CellKind kind;
    EvalState state;
    long integer_value;
    long evaluated_value;
    char *source;
    Formula formula;
} Cell;

typedef struct {
    char **columns;
    long *rows;
    Cell *cells;
    size_t column_count;
    size_t row_count;
} Table;

void table_init(Table *table);
void table_free(Table *table);

size_t table_cell_index(const Table *table, size_t row, size_t col);
Cell *table_cell(Table *table, size_t row, size_t col);
const Cell *table_const_cell(const Table *table, size_t row, size_t col);

int table_find_row(const Table *table, long row_number, size_t *index_out);
int table_parse_long(const char *text, long *value);
char *table_duplicate_trimmed(const char *begin, const char *end);

int table_parse_header(Table *table, char **fields, size_t field_count);
int table_append_row(Table *table, char **fields, size_t field_count, size_t line_number);

#endif
