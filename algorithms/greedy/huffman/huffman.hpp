#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <queue>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace algo::greedy {

// Optimal prefix-free Huffman encoder/decoder using std::unique_ptr (zero shared_ptr overhead).
// Handles empty strings, single-symbol inputs (assigned code "0"), and arbitrary 8-bit bytes.
class HuffmanCodec {
public:
    explicit HuffmanCodec(std::string_view sample) {
        build_tree(sample);
    }

    [[nodiscard]] std::string encode(std::string_view input) const {
        if (input.empty()) {
            return {};
        }
        if (!root_) {
            throw std::invalid_argument("HuffmanCodec::encode: codec built on empty sample");
        }

        std::size_t total_bits = 0;
        for (char ch : input) {
            const auto& code = codes_[static_cast<unsigned char>(ch)];
            if (code.empty()) {
                throw std::invalid_argument("HuffmanCodec::encode: symbol not in Huffman alphabet");
            }
            if (total_bits > std::numeric_limits<std::size_t>::max() - code.size()) {
                throw std::length_error("HuffmanCodec::encode: encoded output exceeds maximum size");
            }
            total_bits += code.size();
        }

        std::string out;
        out.reserve(total_bits);
        for (char ch : input) {
            out += codes_[static_cast<unsigned char>(ch)];
        }
        return out;
    }

    [[nodiscard]] std::string decode(std::string_view bits) const {
        if (bits.empty()) {
            return {};
        }
        if (!root_) {
            throw std::invalid_argument("HuffmanCodec::decode: codec built on empty sample");
        }

        std::string out;
        const Node* cur = root_.get();

        // Single-symbol alphabet: every '0' bit emits the sole symbol.
        if (cur->is_leaf()) {
            out.reserve(bits.size());
            for (char bit : bits) {
                if (bit != '0') {
                    throw std::invalid_argument("HuffmanCodec::decode: invalid bit for single-symbol tree");
                }
                out.push_back(static_cast<char>(cur->symbol));
            }
            return out;
        }

        for (char bit : bits) {
            if (bit == '0') {
                cur = cur->left.get();
            } else if (bit == '1') {
                cur = cur->right.get();
            } else {
                throw std::invalid_argument("HuffmanCodec::decode: non-binary character in bitstream");
            }
            if (!cur) {
                throw std::invalid_argument("HuffmanCodec::decode: corrupted bitstream");
            }
            if (cur->is_leaf()) {
                out.push_back(static_cast<char>(cur->symbol));
                cur = root_.get();
            }
        }

        if (cur != root_.get()) {
            throw std::invalid_argument("HuffmanCodec::decode: truncated bitstream");
        }
        return out;
    }

    [[nodiscard]] std::unordered_map<char, std::string> code_table() const {
        std::unordered_map<char, std::string> table;
        for (std::size_t b = 0; b < 256; ++b) {
            if (!codes_[b].empty()) {
                table.emplace(static_cast<char>(b), codes_[b]);
            }
        }
        return table;
    }

    [[nodiscard]] bool empty() const noexcept { return root_ == nullptr; }

private:
    struct Node {
        std::uint8_t symbol = 0;
        std::size_t freq = 0;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;

        Node(std::uint8_t sym, std::size_t f) noexcept
            : symbol(sym), freq(f) {}

        Node(std::size_t f, std::unique_ptr<Node> l, std::unique_ptr<Node> r) noexcept
            : freq(f), left(std::move(l)), right(std::move(r)) {}

        [[nodiscard]] bool is_leaf() const noexcept { return !left && !right; }
    };

    void build_tree(std::string_view sample) {
        if (sample.empty()) {
            return;
        }

        std::array<std::size_t, 256> freq{};
        std::size_t distinct = 0;
        for (char ch : sample) {
            if (freq[static_cast<unsigned char>(ch)]++ == 0) {
                ++distinct;
            }
        }

        // Pool owns every node; the min-heap tracks (freq, insertion order, pool index).
        struct HeapEntry {
            std::size_t freq;
            std::size_t order;
            std::size_t pool_idx;
        };
        struct EntryCmp {
            bool operator()(const HeapEntry& a, const HeapEntry& b) const noexcept {
                if (a.freq != b.freq) return a.freq > b.freq;
                return a.order > b.order;
            }
        };

        std::vector<std::unique_ptr<Node>> pool;
        pool.reserve(distinct * 2 - 1);
        std::vector<HeapEntry> heap_storage;
        heap_storage.reserve(distinct);
        std::priority_queue<HeapEntry, std::vector<HeapEntry>, EntryCmp> pq(
            EntryCmp{}, std::move(heap_storage));
        std::size_t next_order = 0;

        for (std::size_t b = 0; b < 256; ++b) {
            if (freq[b] > 0) {
                const std::size_t idx = pool.size();
                pool.push_back(std::make_unique<Node>(static_cast<std::uint8_t>(b), freq[b]));
                pq.push(HeapEntry{freq[b], next_order++, idx});
            }
        }

        while (pq.size() > 1) {
            const HeapEntry left_e = pq.top();
            pq.pop();
            const HeapEntry right_e = pq.top();
            pq.pop();

            auto left = std::move(pool[left_e.pool_idx]);
            auto right = std::move(pool[right_e.pool_idx]);
            const std::size_t merged_freq = left->freq + right->freq;
            const std::size_t merged_idx = pool.size();
            pool.push_back(std::make_unique<Node>(merged_freq, std::move(left), std::move(right)));
            pq.push(HeapEntry{merged_freq, next_order++, merged_idx});
        }

        root_ = std::move(pool[pq.top().pool_idx]);
        std::string path;
        assign_codes(root_.get(), path);
    }

    void assign_codes(const Node* node, std::string& path) {
        if (!node) return;
        if (node->is_leaf()) {
            if (path.empty()) {
                codes_[node->symbol] = "0";
            } else {
                codes_[node->symbol] = path;
            }
            return;
        }
        path.push_back('0');
        assign_codes(node->left.get(), path);
        path.pop_back();

        path.push_back('1');
        assign_codes(node->right.get(), path);
        path.pop_back();
    }

    std::unique_ptr<Node> root_;
    std::array<std::string, 256> codes_{};
};

} // namespace algo::greedy
