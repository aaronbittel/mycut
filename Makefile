CFLAGS = -Wall -Wextra -pedantic -std=c17 -ggdb
CC = gcc

BIN = bin
NAME = mycut
EXEC = $(BIN)/$(NAME)

ARGS ?= -f2
INPUT ?= ./input/sample.tsv

$(EXEC): main.c
	$(CC) $(CFLAGS) main.c -o $@

$(BIN):
	@mkdir -p $@

run: $(EXEC)
	$^ $(ARGS) $(INPUT)

hot:
	ls * | entr -c make $(EXEC) --no-print-directory

run-hot:
	ls * | entr -c make run --no-print-directory ARGS="$(ARGS)" INPUT="$(INPUT)"

clean:
	@$(RM) $(BIN)/*

.PHONY = run hot run-hot clean
