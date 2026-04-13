CC      := gcc
CFLAGS  := -O2 -Wall -Wextra

TARGET   := ../mechro_agent
SRC      := agent.c

.PHONY: all clean run test

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $^
	@echo "✓ Mechro C-Agent built at $(TARGET)"

run: all
	$(TARGET)

test: all
	@echo "Verifying C-Agent binary..."
	@test -f $(TARGET) && echo "✓ Binary found." || echo "✗ Binary missing."

clean:
	rm -f $(TARGET)
