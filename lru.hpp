#pragma once

#include <cstddef>
#include <list>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <utility>

template <typename K, typename V>
class LRUCache {
 private:
  using list_type = std::pair<K, V>;
  using list_itr = typename std::list<list_type>::iterator;

  std::unordered_map<K, list_itr> umap;
  std::list<list_type> lru_list;
  size_t CACHE_LIMIT = 1024;
  mutable std::mutex mtx;

  // Return umap limit upto which elements can be added without removing any
  // element.
  size_t get_cache_limit() const;

  // Moves a node to the front of the std::list.
  // Assumes string is already present.
  void move_to_front(K key);

  // Returns true if key is found in the unordered_map.
  bool _contains_unlocked(K key) const;

  // Update val of the provided key.
  // Updated key becomes the most recently used key.
  void update(K key, V val);

  // Remove pair from the cache.
  // Returns -1 if key not found. Lock free.
  int _remove_unlocked(K key);

  // Add new pair in cache.
  // Removes least recently used pair if cache size exceeds limit.
  // Lock free.
  void _add_unlocked(K key, V val);

 public:
  LRUCache() = default;
  LRUCache(K key, V val, size_t cache_limit = 1024);
  LRUCache(const LRUCache &cache);

  LRUCache(LRUCache &&) = delete;
  LRUCache &operator=(const LRUCache &) = delete;
  LRUCache &operator=(LRUCache &&) = delete;

  // Add new pair in cache.
  // Removes least recently used pair if cache size exceeds limit.
  // Locks mutex and uses private _add_unlocked func.
  void add(K key, V val);

  // Return val for provided key.
  // Requested key becomes the most recently used key.
  std::optional<V> get(K key);

  // Remove pair from the cache. Locks mutex.
  int remove(K key);

  // Returns size of the list.
  size_t size() const;

  // Returns if list is empty.
  bool empty() const;

  // Returns if a key is present in the umap.
  bool contains(K key) const;

  // Clears unordered_map and list.
  void clear();
};

template <typename K, typename V>
LRUCache<K, V>::LRUCache(K key, V val, size_t limit) : CACHE_LIMIT(limit) {
  _add_unlocked(key, val);
}

template <typename K, typename V>
LRUCache<K, V>::LRUCache(const LRUCache &cache) {
  std::lock_guard lock(cache.mtx);
  lru_list = cache.lru_list;
  CACHE_LIMIT = cache.CACHE_LIMIT;
  for (auto it = lru_list.begin(); it != lru_list.end(); ++it) {
    umap[it->first] = it;
  }
}

template <typename K, typename V>
size_t LRUCache<K, V>::get_cache_limit() const {
  return CACHE_LIMIT;
}

template <typename K, typename V>
void LRUCache<K, V>::clear() {
  std::lock_guard lock(mtx);
  umap.clear();
  lru_list.clear();
}

template <typename K, typename V>
bool LRUCache<K, V>::_contains_unlocked(K key) const {
  return umap.find(key) != umap.end();
}

template <typename K, typename V>
void LRUCache<K, V>::move_to_front(K key) {
  auto node_itr = umap.at(key);
  lru_list.splice(lru_list.begin(), lru_list, node_itr);
}

template <typename K, typename V>
void LRUCache<K, V>::update(K key, V val) {
  umap.at(key)->second = std::move(val);
  move_to_front(key);
}

template <typename K, typename V>
void LRUCache<K, V>::_add_unlocked(K key, V val) {
  if (_contains_unlocked(key)) {
    // Key already present, just update the value.
    update(key, val);
    return;
  }

  auto cache_limit = get_cache_limit();
  if (umap.size() >= cache_limit) {
    _remove_unlocked(lru_list.back().first);
  }

  lru_list.push_front({key, val});
  umap[key] = lru_list.begin();
}

template <typename K, typename V>
int LRUCache<K, V>::_remove_unlocked(K key) {
  if (!_contains_unlocked(key)) {
    return -1;
  }

  auto pair_it = umap.at(key);
  umap.erase(key);
  lru_list.erase(pair_it);
  return 0;
}

template <typename K, typename V>
void LRUCache<K, V>::add(K key, V val) {
  std::lock_guard lock(mtx);
  _add_unlocked(key, val);
}

template <typename K, typename V>
std::optional<V> LRUCache<K, V>::get(K key) {
  std::lock_guard lock(mtx);
  if (!_contains_unlocked(key)) {
    return std::nullopt;
  }

  move_to_front(key);
  return umap.at(key)->second;
}

template <typename K, typename V>
int LRUCache<K, V>::remove(K key) {
  std::lock_guard lock(mtx);
  return _remove_unlocked(key);
}

template <typename K, typename V>
size_t LRUCache<K, V>::size() const {
  std::lock_guard lock(mtx);
  return umap.size();
}

template <typename K, typename V>
bool LRUCache<K, V>::empty() const {
  std::lock_guard lock(mtx);
  return umap.empty();
}

template <typename K, typename V>
bool LRUCache<K, V>::contains(K key) const {
  std::lock_guard lock(mtx);
  return _contains_unlocked(key);
}
