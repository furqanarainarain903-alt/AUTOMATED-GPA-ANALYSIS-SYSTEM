CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -pedantic
TARGET = gpa_system

.PHONY: all run clean reset-data

all: $(TARGET)

$(TARGET): main.c
	$(CC) $(CFLAGS) main.c -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)

reset-data:
	rm -f admins.dat instructors.dat students.dat complaints.dat
