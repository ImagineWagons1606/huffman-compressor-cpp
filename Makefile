CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -O2

all: huffman

huffman: src/huffman.cpp src/main.cpp src/huffman.hpp
	$(CXX) $(CXXFLAGS) -o $@ src/huffman.cpp src/main.cpp

test: tests/test_huffman.cpp src/huffman.cpp src/huffman.hpp
	$(CXX) $(CXXFLAGS) -o test_huffman tests/test_huffman.cpp src/huffman.cpp
	./test_huffman

clean:
	rm -f huffman test_huffman
