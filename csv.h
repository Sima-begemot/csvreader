#ifndef CSV_H
#define CSV_H

#include "table.h"

int csv_load_table(const char *path, Table *table);
void csv_print_table(const Table *table);

#endif
