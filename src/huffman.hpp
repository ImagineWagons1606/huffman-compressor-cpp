#pragma once
#include <string>

// Huffman coding for arbitrary bytes.
//
// Container format (little-endian):
//   4 bytes   magic "HUF1"
//   8 bytes   original size in bytes
//   256 * 4   frequency of each byte value (the decoder rebuilds the same tree from these)
//   rest      the encoded bit stream, most significant bit first
namespace huff {

std::string compress(const std::string& input);

// Throws std::runtime_error if the data is not a valid container.
std::string decompress(const std::string& data);

}  // namespace huff
