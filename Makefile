# Makefile for simple shell project

CC = gcc
CFLAGS = -Wall -Iinclude
SRC = src/main.c src/shell.c src/execute.c
OBJ = $(SRC:.c=.o)
TARGET = bin/myshell

all: $(TARGET)

$(TARGET): $(OBJ)
	mkdir -p bin
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJ)

clean:
	rm -f src/*.o $(TARGET)
