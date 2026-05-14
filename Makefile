CC ?= gcc
CFLAGS ?= -std=c11 -Wall -Wextra -pedantic

TARGET_BASE = csvreader
SOURCES = main.c csv.c parser.c evaluator.c table.c
OBJECTS = $(SOURCES:.c=.o)

ifeq ($(OS),Windows_NT)
TARGET = $(TARGET_BASE).exe
RM = del /Q
else
TARGET = $(TARGET_BASE)
RM = rm -f
endif

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $(OBJECTS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

main.o: main.c csv.h evaluator.h table.h
csv.o: csv.c csv.h parser.h table.h
parser.o: parser.c parser.h table.h
evaluator.o: evaluator.c evaluator.h table.h
table.o: table.c table.h

clean:
ifeq ($(OS),Windows_NT)
	-$(RM) $(OBJECTS) $(TARGET) 2>NUL
else
	$(RM) $(OBJECTS) $(TARGET)
endif

.PHONY: all clean
