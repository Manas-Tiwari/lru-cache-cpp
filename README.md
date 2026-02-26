# LRUCache

A thread-safe, header-only LRU (Least Recently Used) cache implementation in C++17.

## Features

- **Header-only** — just drop `lru.hpp` into your project
- **Thread-safe** — all public methods are protected by a mutex
- **Generic** — works with any key/value types that are hashable
- **STL-based** — implemented using `std::list` and `std::unordered_map`

## Requirements

- C++17 or later

## Installation

Since this is a header-only library, no build or installation step is needed. Simply copy `lru.hpp` into your project and include it:

```cpp
#include "lru.hpp"
```

## Usage

### Basic Example

```cpp
#include "lru.hpp"

int main() {
    LRUCache<int, std::string> cache;

    cache.add(1, "one");
    cache.add(2, "two");
    cache.add(3, "three");

    auto val = cache.get(1); // Returns std::optional<std::string>
    if (val) {
        std::cout << *val << "\n"; // Prints: one
    }

    cache.remove(2);

    std::cout << cache.size() << "\n";  // Prints: 2
    std::cout << cache.contains(2) << "\n"; // Prints: 0 (false)
}
```

### Custom Cache Limit

The default cache limit is 1024. You can set a custom limit via the constructor:

```cpp
// Create a cache with a limit of 5, seeded with an initial key-value pair
LRUCache<std::string, int> cache("hits", 0, /*cache_limit=*/5);
```

### Copy Constructor

A thread-safe copy constructor is provided:

```cpp
LRUCache<int, int> cache_a;
cache_a.add(1, 100);

LRUCache<int, int> cache_b(cache_a); // Deep copy, safely locks cache_a
```

> **Note:** Move construction and assignment are deleted to avoid unsafe transfers of mutex ownership.

## API Reference

| Method | Description |
|---|---|
| `void add(K key, V val)` | Adds or updates a key-value pair. Evicts the LRU entry if the cache is full. |
| `std::optional<V> get(K key)` | Returns the value for a key, or `std::nullopt` if not found. Marks the key as most recently used. |
| `int remove(K key)` | Removes a key-value pair. Returns `0` on success, `-1` if the key is not found. |
| `bool contains(K key) const` | Returns `true` if the key exists in the cache. |
| `size_t size() const` | Returns the current number of entries. |
| `bool empty() const` | Returns `true` if the cache is empty. |
| `void clear()` | Removes all entries from the cache. |

## How It Works

The cache uses a doubly-linked list (`std::list`) paired with an `std::unordered_map` for O(1) average-case lookups, insertions, and deletions.

- The **list** maintains the usage order — the most recently used item is at the front, and the least recently used item is at the back.
- The **map** stores iterators into the list, allowing direct O(1) access to any node.
- When the cache is full, the entry at the **back of the list** (the LRU item) is evicted.
- A `std::mutex` protects all public operations, making the cache safe for concurrent use.
