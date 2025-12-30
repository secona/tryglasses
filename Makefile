CC      := g++
CCFLAGS := -Wall -Wextra `pkg-config --cflags gtk4 epoxy`
LDFLAGS := `pkg-config --libs gtk4 epoxy` -lGL -lm

TARGET  := tryglasses
SOURCES := main.cpp
OBJECTS := $(SOURCES:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET) $(LDFLAGS)

%.o: %.cpp
	$(CC) $(CCFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)

compile_commands.json:
	make clean
	bear -- make all

.PHONY: all clean run compile_commands.json
