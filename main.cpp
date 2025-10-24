#include <iostream>
#include <map>
#include <iomanip>
#include <errno.h>

#define LRU_ARR_SIZE 10000
#define VALUES_ARR_SIZE 100000

class LRUCache 
{
    int capacity;

    std::map<int, int> values;

    int* lruMap;
    int* lru;
    int* divergence;
    int last;
    int next;

    void lru_diverge_index(int index)
    {
        // figure out divergences

        int leftIndex = (index - 1 + LRU_ARR_SIZE) % LRU_ARR_SIZE;
        int rightIndex = (index + 1 + LRU_ARR_SIZE) % LRU_ARR_SIZE;
        
        int ourDivergence = divergence[index];

        // index has divergence
        if (ourDivergence != 0)
        {
            // we are the left side of divergence
            if (ourDivergence > 0)
            {
                if (divergence[leftIndex] != 0)
                {
                    int lldIndex = (index + divergence[leftIndex] - 1 + LRU_ARR_SIZE) % LRU_ARR_SIZE;
                    int lrdIndex = leftIndex;
                    int rldIndex = index;
                    int rrdIndex = (index + divergence[index] + LRU_ARR_SIZE) % LRU_ARR_SIZE;

                    divergence[(lldIndex + 1 + LRU_ARR_SIZE) % LRU_ARR_SIZE] = divergence[lldIndex] + divergence[rldIndex];
                    divergence[rrdIndex] = divergence[lrdIndex] + divergence[rrdIndex];
                    divergence[lldIndex] = 0;
                    divergence[lrdIndex] = 0;
                    divergence[rldIndex] = 0;

                    lruMap[lru[index]] = -1;
                    lru[index] = -1;

                    lru[(lldIndex + 1 + LRU_ARR_SIZE) % LRU_ARR_SIZE] = lru[leftIndex];
                    lru[leftIndex] = -1;
                    lruMap[lru[(lldIndex + 1 + LRU_ARR_SIZE) % LRU_ARR_SIZE]] = (lldIndex + 1 + LRU_ARR_SIZE) % LRU_ARR_SIZE;
                }
                else
                {
                    --divergence[(index + divergence[index] + LRU_ARR_SIZE) % LRU_ARR_SIZE];

                    divergence[(index - 1 + LRU_ARR_SIZE) % LRU_ARR_SIZE] = divergence[index] + 1;
                    divergence[index] = 0;

                    lruMap[lru[index]] = -1;
                    lru[index] = -1;
                }
            }
            // we are the right side of divergence
            else if (ourDivergence < 0)
            {
                if (divergence[rightIndex] != 0)
                {
                    int lldIndex = (index + divergence[index] + LRU_ARR_SIZE) % LRU_ARR_SIZE;
                    int lrdIndex = index;
                    int rldIndex = rightIndex;
                    int rrdIndex = (index + divergence[rightIndex] + 1 + LRU_ARR_SIZE) % LRU_ARR_SIZE;

                    divergence[lldIndex] = divergence[lldIndex] + divergence[rldIndex];
                    divergence[(rrdIndex - 1 + LRU_ARR_SIZE) % LRU_ARR_SIZE] = divergence[lrdIndex] + divergence[rrdIndex];
                    divergence[rrdIndex] = 0;
                    divergence[lrdIndex] = 0;
                    divergence[rldIndex] = 0;

                    lruMap[lru[index]] = -1;
                    lru[index] = -1;

                    lru[(rrdIndex - 1 + LRU_ARR_SIZE) % LRU_ARR_SIZE] = lru[rightIndex];
                    lru[rightIndex] = -1;
                    lruMap[lru[(rrdIndex - 1 + LRU_ARR_SIZE) % LRU_ARR_SIZE]] = (rrdIndex - 1 + LRU_ARR_SIZE) % LRU_ARR_SIZE;
                }
                else
                {
                    ++divergence[(index + divergence[index] + LRU_ARR_SIZE) % LRU_ARR_SIZE];

                    divergence[(index + 1 + LRU_ARR_SIZE) % LRU_ARR_SIZE] = divergence[index] - 1;
                    divergence[index] = 0;

                    lruMap[lru[index]] = -1;
                    lru[index] = -1;
                }
            }
        }
        // divergence exists to the left
        else if (divergence[leftIndex] != 0)
        {
            ++divergence[(index + divergence[leftIndex] - 1 + LRU_ARR_SIZE) % LRU_ARR_SIZE];

            // pull key to the right
            lruMap[lru[leftIndex]] = index;
            lruMap[lru[index]] = -1;
            lru[index] = lru[leftIndex];
            lru[leftIndex] = -1;

            // pull divergence to the right
            divergence[index] = divergence[leftIndex] - 1;
            divergence[leftIndex] = 0;
        }
        // divergence exists to the right
        else if (divergence[rightIndex] != 0)
        {
            --divergence[(index + divergence[rightIndex] + 1 + LRU_ARR_SIZE) % LRU_ARR_SIZE];

            // pull key to the left
            lruMap[lru[rightIndex]] = index;
            lruMap[lru[index]] = -1;
            lru[index] = lru[rightIndex];
            lru[rightIndex] = -1;

            // pull divergence to the left
            divergence[index] = divergence[rightIndex] + 1;
            divergence[rightIndex] = 0;
        }
        // no divergence around us
        else
        {
            lruMap[lru[index]] = -1;
            lru[index] = -1;

            divergence[leftIndex] = 2;
            divergence[rightIndex] = -2;
        }
    }

    bool lru_key_exists(int key)
    {
        return lruMap[key] >= 0;
    }

    void lru_remove_key(int key)
    {
        if (!lru_key_exists(key)) throw std::runtime_error("Cannot remove a key that doesn't exist.");
        lru_diverge_index(lruMap[key]);
    }

    int lru_remove_last()
    {
        int result = lru[last];

        int previousLast = last;
        lruMap[lru[last]] = -1;

        if (divergence[last] > 0)
        {
            last += divergence[last];
            divergence[last] = 0;
            divergence[previousLast] = 0;
        }
        else
        {
            last = (last + 1) % LRU_ARR_SIZE;
        }

        lru[previousLast] = -1;

        return result;
    }

    void lru_insert(int key)
    {
        if (next + 1 == last) throw std::runtime_error("Failed to insert. Out of space.");

        if (lru_key_exists(key))
        {
            if (lru[last] == key)
            {
                lru_remove_last();
            }
            else
            {
                lru_remove_key(key);
            }
        }

        lru[next] = key;
        lruMap[key] = next;
        next = (next + 1 + LRU_ARR_SIZE) % LRU_ARR_SIZE;
    }

public:
    LRUCache(int capacity)
    {
        this->capacity = capacity;

        // values = new int[VALUES_ARR_SIZE];
        lruMap = new int[LRU_ARR_SIZE];
        lru = new int[LRU_ARR_SIZE];
        divergence = new int[LRU_ARR_SIZE];
        last = 0;
        next = 0;

        // for (int i = 0; i < VALUES_ARR_SIZE; ++i) values[i] = -1;
        for (int i = 0; i < LRU_ARR_SIZE; ++i) lruMap[i] = -1;
        for (int i = 0; i < LRU_ARR_SIZE; ++i) lru[i] = -1;
        for (int i = 0; i < LRU_ARR_SIZE; ++i) divergence[i] = 0;
    }

    ~LRUCache()
    {
        delete[] lruMap;
        delete[] lru;
        delete[] divergence;
    }

    void lru_print()
    {
        int length = 20;

        for (int i = 0; i < length; ++i)
        {
            std::cout << std::left << std::setw(2) << lruMap[i] << " ";
        }

        std::cout << std::endl;

        for (int i = 0; i < length; ++i)
        {
            std::cout << std::left << std::setw(2) << lru[i] << " ";
        }

        std::cout << std::endl;

        for (int i = 0; i < length; ++i)
        {
            std::cout << "\033[34m" << std::left << std::setw(2) << divergence[i] << "\033[0m ";
        }

        std::cout << '\n' << std::endl;
    }

    void print_last_and_next()
    {
        std::cout << "Last Index: " << last << std::endl;
        std::cout << "Next Index: " << next << std::endl;
    }

    void print_values()
    {
        for (const auto& [key, value] : values)
        {
            std::cout << "\033[34m" << "[" << key << "] = " << value << ",\033[0m ";
        }

        std::cout << '\n' << std::endl;
    }
    
    int get(int key)
    {
        if (key < 0 || key > 10000) throw std::runtime_error("Key is out of bounds.");

        if (values.find(key) != values.end())
        {
            lru_insert(key);
            return values[key];
        }

        return -1;
    }
    
    void put(int key, int value)
    {
        if (key < 0 || key > 10000) throw std::runtime_error("Key is out of bounds.");
        if (value < 0 || value > 100000) throw std::runtime_error("Value is out of bounds.");

        int currKey = lru[(next - 1 + LRU_ARR_SIZE) % LRU_ARR_SIZE];

        if (currKey == key)
        {
            values[key] = value;
            return;
        }

        if (values.size() >= capacity)
        {
            int removedKey = lru_remove_last();
            values.erase(removedKey);
        }

        lru_insert(key);

        values[key] = value;
    }
};

int main() 
{
    LRUCache cache(2);

    //[[3],[1,1],[2,2],[4,4],[1]]

    std::cout << cache.get(3) << std::endl;

    cache.lru_print();
    cache.print_values();
    cache.put(1, 1);

    cache.lru_print();
    cache.print_values();
    cache.put(2, 2);

    cache.lru_print();
    cache.print_values();
    cache.put(4, 4);

    cache.lru_print();
    cache.print_values();
    std::cout << cache.get(1) << std::endl;

    return 0;
}