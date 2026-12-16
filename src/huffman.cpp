#include "huffman.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

namespace huff {
namespace {

constexpr char kMagic[4] = {'H', 'U', 'F', '1'};
constexpr size_t kHeaderSize = 4 + 8 + 256 * 4;

struct Node {
    uint64_t weight;
    int symbol;  // byte value for leaves, -1 for internal nodes
    int left;
    int right;
};

using Freq = std::array<uint32_t, 256>;

// Builds the tree from frequencies. Ties are broken by node index so the
// encoder and decoder always produce the identical tree.
std::vector<Node> build_tree(const Freq& freq, int& root) {
    std::vector<Node> nodes;
    using Item = std::pair<uint64_t, int>;  // (weight, node index)
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> pq;

    for (int s = 0; s < 256; ++s) {
        if (freq[s] == 0) continue;
        nodes.push_back({freq[s], s, -1, -1});
        pq.push({freq[s], static_cast<int>(nodes.size()) - 1});
    }
    root = -1;
    if (pq.empty()) return nodes;

    while (pq.size() > 1) {
        Item a = pq.top(); pq.pop();
        Item b = pq.top(); pq.pop();
        uint64_t w = a.first + b.first;
        nodes.push_back({w, -1, a.second, b.second});
        pq.push({w, static_cast<int>(nodes.size()) - 1});
    }
    root = pq.top().second;
    return nodes;
}

// Walks the tree and records the bit path to each leaf.
// A tree with a single symbol gives that symbol an empty code, so it costs no bits.
void assign_codes(const std::vector<Node>& nodes, int idx, std::vector<bool>& prefix,
                  std::array<std::vector<bool>, 256>& codes) {
    const Node& n = nodes[idx];
    if (n.symbol >= 0) {
        codes[n.symbol] = prefix;
        return;
    }
    prefix.push_back(false);
    assign_codes(nodes, n.left, prefix, codes);
    prefix.back() = true;
    assign_codes(nodes, n.right, prefix, codes);
    prefix.pop_back();
}

void put_u32(std::string& out, uint32_t v) {
    for (int i = 0; i < 4; ++i) out.push_back(static_cast<char>((v >> (8 * i)) & 0xFF));
}

void put_u64(std::string& out, uint64_t v) {
    for (int i = 0; i < 8; ++i) out.push_back(static_cast<char>((v >> (8 * i)) & 0xFF));
}

uint32_t get_u32(const std::string& d, size_t pos) {
    uint32_t v = 0;
    for (int i = 0; i < 4; ++i) v |= static_cast<uint32_t>(static_cast<unsigned char>(d[pos + i])) << (8 * i);
    return v;
}

uint64_t get_u64(const std::string& d, size_t pos) {
    uint64_t v = 0;
    for (int i = 0; i < 8; ++i) v |= static_cast<uint64_t>(static_cast<unsigned char>(d[pos + i])) << (8 * i);
    return v;
}

}  // namespace

std::string compress(const std::string& input) {
    if (input.size() > UINT32_MAX) throw std::runtime_error("input too large (limit is 4 GiB)");

    Freq freq{};
    for (unsigned char ch : input) ++freq[ch];

    std::string out(kMagic, 4);
    put_u64(out, input.size());
    for (uint32_t f : freq) put_u32(out, f);

    int root = -1;
    std::vector<Node> nodes = build_tree(freq, root);
    if (root < 0) return out;  // empty input

    std::array<std::vector<bool>, 256> codes;
    std::vector<bool> prefix;
    assign_codes(nodes, root, prefix, codes);

    uint8_t cur = 0;
    int nbits = 0;
    for (unsigned char ch : input) {
        for (bool bit : codes[ch]) {
            cur = static_cast<uint8_t>((cur << 1) | (bit ? 1 : 0));
            if (++nbits == 8) {
                out.push_back(static_cast<char>(cur));
                cur = 0;
                nbits = 0;
            }
        }
    }
    if (nbits > 0) out.push_back(static_cast<char>(cur << (8 - nbits)));
    return out;
}

std::string decompress(const std::string& data) {
    if (data.size() < kHeaderSize) throw std::runtime_error("file too short to be a HUF1 container");
    if (data.compare(0, 4, kMagic, 4) != 0) throw std::runtime_error("not a HUF1 file (bad magic)");

    uint64_t size = get_u64(data, 4);
    Freq freq{};
    uint64_t total = 0;
    for (int s = 0; s < 256; ++s) {
        freq[s] = get_u32(data, 12 + 4 * static_cast<size_t>(s));
        total += freq[s];
    }
    if (total != size) throw std::runtime_error("corrupt header: frequency table does not match size");

    std::string out;
    out.reserve(static_cast<size_t>(size));
    if (size == 0) return out;

    int root = -1;
    std::vector<Node> nodes = build_tree(freq, root);

    size_t pos = kHeaderSize;
    int bit_index = 7;
    int node = root;
    while (out.size() < size) {
        if (nodes[node].symbol >= 0) {  // reached a leaf: emit it and start over at the root
            out.push_back(static_cast<char>(nodes[node].symbol));
            node = root;
            continue;
        }
        if (pos >= data.size()) throw std::runtime_error("truncated data");
        int bit = (static_cast<unsigned char>(data[pos]) >> bit_index) & 1;
        if (--bit_index < 0) {
            bit_index = 7;
            ++pos;
        }
        node = bit ? nodes[node].right : nodes[node].left;
    }
    return out;
}

}  // namespace huff
