CFLAGS = -Wall -Wextra -pedantic -std=c17 -ggdb
CC = gcc

BIN = bin
NAME = mycut
EXEC = $(BIN)/$(NAME)

$(EXEC): main.c
	$(CC) $(CFLAGS) main.c -o $@

$(BIN):
	@mkdir -p $@

run: $(EXEC)
	$^ -f2 ./input/sample.tsv

hot:
	ls * | entr -c make run --no-print-directory

clean:
	@$(RM) $(BIN)/*

.PHONY = run hot clean
