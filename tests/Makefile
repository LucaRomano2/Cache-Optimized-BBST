CXX = g++
CXXFLAGS = -std=c++20 -O3 -Wall -Wextra

TARGET = tests
SOURCE = tests.cpp

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SOURCE) ../src/rb_tree.cpp
	$(CXX) $(CXXFLAGS) $(SOURCE) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)