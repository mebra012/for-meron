
CC = gcc
CFLAGS = -Wall -Wextra -std=c99
LDFLAGS = -lgdbm
TARGET = cal
SRC = src/main.c src/cli.c src/event.c src/store.c src/net.c
OBJ = $(SRC:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $(TARGET) $(LDFLAGS)

src/%.o: src/%.c src/%.h
	$(CC) $(CFLAGS) -c $< -o $@

src/main.o: src/main.c src/cli.h

clean:
	rm -f $(OBJ) $(TARGET)
