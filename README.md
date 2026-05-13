# CSV Reader

Программа читает CSV-файл с заголовком, вычисляет целочисленные значения формул вида
`=ARG1 OP ARG2` и печатает результат в CSV-формате в стандартный вывод.

Поддерживается только простой CSV из задания: поля разделяются запятыми, кавычки и
экранирование внутри полей не используются.

## Структура проекта

```text
csvreader/
├── main.c
├── csv.c
├── csv.h
├── parser.c
├── parser.h
├── evaluator.c
├── evaluator.h
├── table.c
├── table.h
├── README.md
└── tests/
```

## Сборка

Linux/macOS, gcc или clang:

```sh
gcc -std=c11 -Wall -Wextra -pedantic -o csvreader main.c csv.c parser.c evaluator.c table.c
./csvreader tests/example.csv
```

Windows, MinGW:

```sh
gcc -std=c11 -Wall -Wextra -pedantic -o csvreader.exe main.c csv.c parser.c evaluator.c table.c
csvreader.exe tests\example.csv
```

## Поведение при ошибках

При некорректной таблице или ошибке вычисления программа печатает диагностическое
сообщение в `stderr` и завершается с кодом `1`. К таким ошибкам относятся:
неверный заголовок, разное число полей в строках, неположительные или повторяющиеся
номера строк, пустые ячейки, неверные целые числа, неизвестные адреса ячеек,
циклические ссылки, деление на ноль и переполнение `long` при вычислении.

## Тестовые примеры

Корректные:

```sh
./csvreader tests/example.csv
./csvreader tests/chain.csv
./csvreader tests/negative.csv
```

Ошибочные:

```sh
./csvreader tests/error_division_by_zero.csv
./csvreader tests/error_bad_reference.csv
./csvreader tests/error_cycle.csv
./csvreader tests/error_bad_shape.csv
```
