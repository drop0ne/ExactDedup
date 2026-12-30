#include "../cpp/exact_dedup.hpp"
#include <cassert>
int main() {
    exact_dedup::Seen seen(2, 3);
    std::string key = "ab";
    assert(seen.add(key));
    key[1] = 'c';
    try { seen.add(key); return 1; } catch (const std::length_error &) {}
    assert(!seen.add("ab"));
    assert(seen.add("a"));
    assert(!seen.add("a"));
}
