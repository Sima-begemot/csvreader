#include "csv.h"
#include "evaluator.h"
#include "table.h"

#include <stdio.h>

int main(int argc, char **argv) {
    Table table;
    int exit_code = 0;

    if (argc != 2) {
        fprintf(stderr, "Use : %s file.csv\n", argc > 0 ? argv[0] : "csvreader");
        return 1;
    }

    table_init(&table);
    if (!csv_load_table(argv[1], &table) || !evaluator_evaluate_table(&table)) {
        exit_code = 1;
    } else {
        csv_print_table(&table);
    }

    table_free(&table);
    return exit_code;
}
