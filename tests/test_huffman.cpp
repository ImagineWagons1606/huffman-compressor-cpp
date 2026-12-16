#include "../src/huffman.hpp"

#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>

static bool roundtrip(const std::string& s) {
    return huff::decompress(huff::compress(s)) == s;
}

int main() {
    assert(roundtrip(""));                    // empty input
    assert(roundtrip("a"));                   // one symbol, one byte
    assert(roundtrip("aaaaaaaaaaaaaaaa"));    // one symbol repeated
    assert(roundtrip("abracadabra"));

    std::string binary;                       // all byte values, non-text data
    for (int i = 0; i < 5000; ++i) binary.push_back(static_cast<char>((i * 37) % 256));
    assert(roundtrip(binary));

    std::string text;
    for (int i = 0; i < 200; ++i) text += "the quick brown fox ";
    assert(roundtrip(text));
    assert(huff::compress(text).size() < text.size());  // repetitive text should shrink

    bool threw = false;
    try {
        huff::decompress("nope");
    } catch (const std::runtime_error&) {
        threw = true;
    }
    assert(threw);

    std::cout << "huffman tests passed\n";
    return 0;
}
