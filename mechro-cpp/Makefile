CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra \
            -I../crow-src/include \
            -DCROW_ENABLE_SSL
LDFLAGS  := -lcurl -lpthread -lssl -lcrypto

TARGET   := mechro_server
SRC      := main.cpp

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "✓ Build complete — run with:"
	@echo "  ANTHROPIC_API_KEY=sk-... ./$(TARGET)"

run: $(TARGET)
	ANTHROPIC_API_KEY=$(ANTHROPIC_API_KEY) ./$(TARGET)

clean:
	rm -f $(TARGET)
