CC = gcc
CFLAGS = -Wall -Iinclude -g
LDFLAGS = -lreadline
SRC = src/main.c src/shell.c src/execute.c src/tokenize.c
OBJ = $(SRC:.c=.o)
TARGET = bin/myshell

all: $(TARGET)

$(TARGET): $(OBJ)
	mkdir -p bin
	$(CC) $(OBJ) -o $(TARGET) $(LDFLAGS)

clean:
	rm -f src/*.o $(TARGET)
