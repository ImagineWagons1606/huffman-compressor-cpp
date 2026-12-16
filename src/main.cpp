#include "huffman.hpp"

#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

static std::string read_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("cannot open " + path);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

static void write_file(const std::string& path, const std::string& data) {
    std::ofstream out(path, std::ios::binary);
    if (!out) throw std::runtime_error("cannot write " + path);
    out.write(data.data(), static_cast<std::streamsize>(data.size()));
}

int main(int argc, char** argv) {
    try {
        if (argc != 4) {
            throw std::runtime_error("usage: huffman compress|decompress <input> <output>");
        }
        std::string mode = argv[1];
        std::string input = read_file(argv[2]);

        if (mode == "compress") {
            std::string packed = huff::compress(input);
            write_file(argv[3], packed);
            double pct = input.empty() ? 0.0 : 100.0 * static_cast<double>(packed.size()) / static_cast<double>(input.size());
            std::cout << input.size() << " -> " << packed.size() << " bytes (" << pct << "% of original)\n";
        } else if (mode == "decompress") {
            write_file(argv[3], huff::decompress(input));
            std::cout << "decompressed to " << argv[3] << '\n';
        } else {
            throw std::runtime_error("unknown mode: " + mode);
        }
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
