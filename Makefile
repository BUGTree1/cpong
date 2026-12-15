SRC_DIR := ./src
DEST_DIR := ./out
FILENAME := pong

CC := gcc
CFLAGS := -Wall -Wextra -O3
LIBS := -lm -lSDL3

SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(patsubst $(SRC_DIR)/%.c,$(DEST_DIR)/%.o,$(SRCS))

.PHONY: run build clean

run: build
	$(DEST_DIR)/$(FILENAME)

build: $(DEST_DIR) $(DEST_DIR)/$(FILENAME)

clean:
	rm -rf $(DEST_DIR)

$(DEST_DIR):
	mkdir -p $@

$(DEST_DIR)/$(FILENAME): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LIBS)

$(DEST_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) -c $(CFLAGS) $< -o $@
