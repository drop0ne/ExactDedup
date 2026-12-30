#ifndef EXACT_DEDUP_HPP
#define EXACT_DEDUP_HPP
#include <cstddef>
#include <functional>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>

namespace exact_dedup {
class Seen {
    std::set<std::string, std::less<>> keys;
    std::size_t max_keys, bytes_left;

public:
    explicit Seen(std::size_t count = 1000000, std::size_t bytes = 67108864)
        : max_keys(count), bytes_left(bytes) {
        if (!count || count > 1000000 || bytes > 1073741824)
            throw std::invalid_argument("invalid deduplication capacity");
    }

    // Always compare the complete key. A failed insert leaves the budget intact.
    bool add(std::string_view key) {
        if (key.size() > 1048576) throw std::length_error("record too large");
        if (keys.find(key) != keys.end()) return false;
        if (keys.size() >= max_keys || key.size() > bytes_left)
            throw std::length_error("unique record budget exhausted");
        keys.emplace(key);
        bytes_left -= key.size();
        return true;
    }
};
}
#endif
