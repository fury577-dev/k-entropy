CC      = gcc
CFLAGS  = -Wall -Wextra -Werror -pedantic -O3 -fstack-protector-strong -D_GNU_SOURCE -std=gnu99
TARGET  = k-entropy
SRC     = k_entropy.c
OBJ     = $(SRC:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)

.PHONY: all clean
