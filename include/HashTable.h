#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <string>
#include "DynamicArray.h"

// Hash table with separate chaining, keyed by a string (the barcode).
// Starts with 1009 buckets (a prime). When the load factor would go above
// 0.75 the table grows to the next prime >= 2 * capacity and every entry is
// rehashed, so chains stay short on any dataset size.
// put / get / remove are O(1) on average, O(n) in the worst case.
template <typename V>
class HashTable {
private:
    struct HashEntry {
        std::string key;
        V value;
        HashEntry* next;

        HashEntry(const std::string& k, const V& v, HashEntry* n) : key(k), value(v), next(n) {}
    };

public:
    static const int INITIAL_CAPACITY = 1009;

    explicit HashTable(int initialCapacity = INITIAL_CAPACITY)
        : buckets(nullptr), capacity(nextPrime(initialCapacity < 3 ? 3 : initialCapacity)), count(0), resizes(0) {
        buckets = new HashEntry*[capacity];
        for (int i = 0; i < capacity; i++) buckets[i] = nullptr;
    }

    ~HashTable() {
        clear();
        delete[] buckets;
    }

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    // Inserts a new key or replaces the value of an existing key.
    // Returns true if a new key was added.
    bool put(const std::string& key, const V& value) {
        int index = hashIndex(key, capacity);
        for (HashEntry* e = buckets[index]; e != nullptr; e = e->next) {
            if (e->key == key) {
                e->value = value;
                return false;
            }
        }
        if ((count + 1) > capacity * 0.75) {           // keep load factor <= 0.75
            rehash(nextPrime(capacity * 2));
            index = hashIndex(key, capacity);
        }
        buckets[index] = new HashEntry(key, value, buckets[index]);   // insert at chain head
        count++;
        return true;
    }

    // Returns a pointer to the value, or nullptr if the key is absent.
    V* get(const std::string& key) {
        int index = hashIndex(key, capacity);
        for (HashEntry* e = buckets[index]; e != nullptr; e = e->next)
            if (e->key == key) return &e->value;
        return nullptr;
    }

    bool contains(const std::string& key) { return get(key) != nullptr; }

    bool remove(const std::string& key) {
        int index = hashIndex(key, capacity);
        HashEntry* prev = nullptr;
        HashEntry* e = buckets[index];
        while (e != nullptr && e->key != key) {
            prev = e;
            e = e->next;
        }
        if (e == nullptr) return false;
        if (prev == nullptr) buckets[index] = e->next;   // removing the chain head
        else prev->next = e->next;
        delete e;
        count--;
        return true;
    }

    void clear() {
        for (int i = 0; i < capacity; i++) {
            HashEntry* e = buckets[i];
            while (e != nullptr) {
                HashEntry* next = e->next;
                delete e;
                e = next;
            }
            buckets[i] = nullptr;
        }
        count = 0;
    }

    void values(DynamicArray<V>& out) const {
        for (int i = 0; i < capacity; i++)
            for (HashEntry* e = buckets[i]; e != nullptr; e = e->next) out.add(e->value);
    }

    // ----- statistics (shown in the Statistics menu and used by tests) -----
    int size() const { return count; }
    int getCapacity() const { return capacity; }
    int resizeCount() const { return resizes; }
    double loadFactor() const { return (double)count / capacity; }

    int longestChain() const {
        int best = 0;
        for (int i = 0; i < capacity; i++) {
            int len = 0;
            for (HashEntry* e = buckets[i]; e != nullptr; e = e->next) len++;
            if (len > best) best = len;
        }
        return best;
    }

    int usedBuckets() const {
        int used = 0;
        for (int i = 0; i < capacity; i++)
            if (buckets[i] != nullptr) used++;
        return used;
    }

    int bucketOf(const std::string& key) const { return hashIndex(key, capacity); }

private:
    HashEntry** buckets;
    int capacity;
    int count;
    int resizes;

    // Polynomial rolling hash: h = (h * 31 + character) mod capacity.
    // Taking the mod at every step keeps the number small and non-negative.
    static int hashIndex(const std::string& key, int cap) {
        unsigned long long h = 0;
        for (int i = 0; i < (int)key.length(); i++)
            h = (h * 31 + (unsigned char)key[i]) % (unsigned long long)cap;
        return (int)h;
    }

    void rehash(int newCapacity) {
        HashEntry** fresh = new HashEntry*[newCapacity];
        for (int i = 0; i < newCapacity; i++) fresh[i] = nullptr;
        // move every node into its new bucket (no new allocations needed)
        for (int i = 0; i < capacity; i++) {
            HashEntry* e = buckets[i];
            while (e != nullptr) {
                HashEntry* next = e->next;
                int index = hashIndex(e->key, newCapacity);
                e->next = fresh[index];
                fresh[index] = e;
                e = next;
            }
        }
        delete[] buckets;
        buckets = fresh;
        capacity = newCapacity;
        resizes++;
    }

    static bool isPrime(int n) {
        if (n < 2) return false;
        for (int d = 2; (long long)d * d <= n; d++)
            if (n % d == 0) return false;
        return true;
    }

    static int nextPrime(int n) {
        while (!isPrime(n)) n++;
        return n;
    }
};

#endif
