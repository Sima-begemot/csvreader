#include "csv.h"

#include "parser.h"

#include <stdio.h>
#include <stdlib.h>

static void free_fields(char **fields, size_t count) {
    if (fields == NULL) {
        return;
    }
    for (size_t i = 0; i < count; ++i) {
        free(fields[i]);
    }
    free(fields);
}

static int read_line(FILE *file, char **out) {
    size_t capacity = 128;
    size_t length = 0;
    int ch;
    char *buffer = malloc(capacity);

    if (buffer == NULL) {
        return -1;
    }

    while ((ch = fgetc(file)) != EOF) {
        if (ch == '\n') {
            break;
        }

        if (length + 1 >= capacity) {
            char *grown;
            capacity *= 2;
            grown = realloc(buffer, capacity);
            if (grown == NULL) {
                free(buffer);
                return -1;
            }
            buffer = grown;
        }
        buffer[length] = (char)ch;
        length++;
    }

    if (ch == EOF && length == 0) {
        free(buffer);
        return 0;
    }

    ///проверить как в винде!!!
    if (length > 0 && buffer[length - 1] == '\r') {
        --length;
    }


    buffer[length] = '\0';
    *out = buffer;
    return 1;
}

static int split_csv_line(const char *line, char ***fields_out, size_t *count_out) {
    size_t count = 1;
    size_t index = 0;
    const char *p;
    const char *field_begin;
    char **fields;

    for (p = line; *p != '\0'; ++p) {
        if (*p == ',') {
            ++count;
        }
    }

    fields = calloc(count, sizeof(*fields));
    if (fields == NULL) {
        return 0;
    }

    field_begin = line;
    for (p = line;; ++p) {
        if (*p == ',' || *p == '\0') {
            fields[index] = table_duplicate_trimmed(field_begin, p);
            if (fields[index] == NULL) {
                free_fields(fields, index);
                return 0;
            }
            ++index;
            if (*p == '\0') {
                break;
            }
            field_begin = p + 1;
        }
    }

    *fields_out = fields;
    *count_out = count;
    return 1;
}

int csv_load_table(const char *path, Table *table) {
    FILE *file;
    char *line = NULL;
    int read_status;
    size_t line_number = 0;
    int ok = 1;

    file = fopen(path, "r");
    if (file == NULL) {
        fprintf(stderr, "Cannot open '%s'\n", path);
        return 0;
    }

    read_status = read_line(file, &line);
    if (read_status == -1) {
        fprintf(stderr, "Out of memory\n");
        fclose(file);
        return 0;
    }
    if (read_status == 0) {
        fprintf(stderr, "Invalid table: empty file\n");
        fclose(file);
        return 0;
    }

    ++line_number;
    {
        char **fields = NULL;
        size_t field_count = 0;

        if (!split_csv_line(line, &fields, &field_count)) {
            fprintf(stderr, "Out of memory\n");
            free(line);
            fclose(file);
            return 0;
        }
        ok = table_parse_header(table, fields, field_count);
        free_fields(fields, field_count);
    }
    free(line);
    line = NULL;

    while (ok && (read_status = read_line(file, &line)) == 1) {
        char **fields = NULL;
        size_t field_count = 0;

        ++line_number;
        if (!split_csv_line(line, &fields, &field_count)) {
            fprintf(stderr, "Out of memory\n");
            ok = 0;
        } else {
            ok = table_append_row(table, fields, field_count, line_number);
            free_fields(fields, field_count);
        }
        free(line);
        line = NULL;
    }
    if (read_status == -1) {
        fprintf(stderr, "Out of memory\n");
        ok = 0;
    }
    fclose(file);
    if (ok && table->row_count == 0) {
        fprintf(stderr, "Invalid table: no row\n");
        ok = 0;
    }

    if (ok) {
        ok = parser_parse_all_formulas(table);
    }

    return ok;
}

void csv_print_table(const Table *table) {
    for (size_t c = 0; c < table->column_count; ++c) {
        printf(",%s", table->columns[c]);
    }
    putchar('\n');

    for (size_t r = 0; r < table->row_count; ++r) {
        printf("%ld", table->rows[r]);
        for (size_t c = 0; c < table->column_count; ++c) {
            const Cell *cell = table_const_cell(table, r, c);
            printf(",%ld", cell->evaluated_value);
        }
        putchar('\n');
    }
}
