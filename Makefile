CC ?= gcc
CFLAGS ?= -std=c11 -Wall -Wextra -pedantic

TARGET = csvreader
OBJS = main.o csv.o parser.o evaluator.o table.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

main.o: main.c csv.h evaluator.h table.h
csv.o: csv.c csv.h parser.h table.h
parser.o: parser.c parser.h table.h
evaluator.o: evaluator.c evaluator.h table.h
table.o: table.c table.h

clean:
	rm -f $(OBJS) $(TARGET) csvreader.exe

.PHONY: all clean
