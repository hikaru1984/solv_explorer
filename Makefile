TARGET = solv_explorer

CC := g++
CFLAGS := -O0 -std=c++26 -Wall -Wextra -Wc++26-extensions -Wno-unused-variable -Wno-unused-parameter -pedantic -DDEBUG
CFLAGS += $(shell pkg-config --cflags sdl3)
LDLIBS := $(shell pkg-config --libs sdl3)

OBJ := $(patsubst %.cpp,%.o,$(wildcard *.cpp))

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $^ $(CFLAGS) $(LDLIBS) -o $@

%.o: %.cpp
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o $(TARGET)
