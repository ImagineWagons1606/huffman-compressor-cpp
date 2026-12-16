# Huffman File Compressor (C++)

A lossless file compressor written in C++17 using Huffman coding. It works on any file, not just text. Each byte gets a variable-length bit code, with common bytes getting shorter codes.

## Build

```bash
make
```

Or without make:

```bash
g++ -std=c++17 -O2 -o huffman src/huffman.cpp src/main.cpp
```

## Usage

```bash
./huffman compress notes.txt notes.huf
./huffman decompress notes.huf notes_restored.txt
```

Compressing prints the size before and after. Decompressing restores the exact original bytes.

## Tests

```bash
make test
```

The tests cover empty input, single-symbol input, binary data, and rejection of invalid files.

## How it works

1. Count how many times each byte value appears.
2. Build a Huffman tree by repeatedly merging the two least-frequent nodes with a priority queue.
3. Read each byte's code from its path in the tree (left is 0, right is 1).
4. Write a small header with the original size and the frequency table, then the packed bits.
5. To decompress, rebuild the same tree from the stored frequencies and follow bits from the root until reaching a leaf.

The header costs about 1 KB, so very small files can grow after compression.
