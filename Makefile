CC = gcc
CFLAGS = -std=c11 -Wall -Wextra
TARGET = sim

all: $(TARGET)

$(TARGET): sim.c config.h
	$(CC) $(CFLAGS) sim.c -o $(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all clean