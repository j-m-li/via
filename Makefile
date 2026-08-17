CC := clang
CFLAGS := -Wall -Wextra -Wpedantic -std=c90 -O2
DEBUGFLAGS := -g -O0 -DDEBUG
LDFLAGS :=

ifdef DEBUG
CFLAGS += $(DEBUGFLAGS)
endif

ifdef VERBOSE
CFLAGS += -v
endif

SRCS := src/main.c src/buffer.c src/terminal.c src/editor.c src/command.c src/editor_helpers.c src/utf8.c
OBJS := $(SRCS:.c=.o)
TARGET := via

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET)

test:
	@echo "Tests not yet implemented"

.PHONY: all clean test
