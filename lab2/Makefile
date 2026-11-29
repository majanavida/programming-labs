CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Werror -pedantic -Iinclude
TARGET = lab2.exe
SOURCES = src/main.cpp src/svg.cpp

all: $(TARGET)

$(TARGET): $(SOURCES) include/svg.hpp
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $(TARGET)

clean:
	if exist $(TARGET) del /Q $(TARGET)

.PHONY: all clean
