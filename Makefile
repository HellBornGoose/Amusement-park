CC=gcc

CFLAGS=-std=gnu99 -Wall -Wextra -Werror -pedantic
LDFLAGS=-pthread -lrt
SRC=2_proj.c
BIN=proj2

all: $(BIN)

$(BIN): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(BIN) $(LDFLAGS)

clean:
	rm -f $(BINARY)

run:
	./proj2 2 10 4 10 10 10

zip:
	zip proj2.zip $(SOURCE) Makefile

