#pragma once

#include "ds/DynamicArray.hpp"
#include <cstddef>

namespace FlowerShop::DS {

/**
 * @brief خوارزميات البحث المُنفذة يدوياً (Linear Search & Binary Search)
 * Manual searching algorithms without STL search utilities.
 */
class SearchingAlgorithms {
public:
    // بحث خطي لإرجاع أول فهرس يحقق الشرط - O(n)
    template <typename T, typename Predicate>
    static int linearSearchFirst(const DynamicArray<T>& arr, Predicate pred) {
        for (std::size_t i = 0; i < arr.size(); ++i) {
            if (pred(arr[i])) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }

    // بحث خطي لإرجاع جميع العناصر المطابقة (مثل البحث النصي بالاسم العربي) - O(n)
    template <typename T, typename Predicate>
    static DynamicArray<T> linearSearchAll(const DynamicArray<T>& arr, Predicate pred) {
        DynamicArray<T> matches;
        for (std::size_t i = 0; i < arr.size(); ++i) {
            if (pred(arr[i])) {
                matches.pushBack(arr[i]);
            }
        }
        return matches;
    }

    // بحث ثنائي على مصفوفة مرتبة تصاعدياً حسب المفتاح (مثل رقم المعرف ID) - O(log n)
    template <typename T, typename Key, typename KeyExtractor>
    static int binarySearch(const DynamicArray<T>& sortedArr, const Key& targetKey, KeyExtractor extractKey) {
        if (sortedArr.isEmpty()) {
            return -1;
        }
        long long low = 0;
        long long high = static_cast<long long>(sortedArr.size()) - 1;
        while (low <= high) {
            const long long mid = low + (high - low) / 2;
            const Key midKey = extractKey(sortedArr[static_cast<std::size_t>(mid)]);
            if (midKey == targetKey) {
                return static_cast<int>(mid);
            }
            if (midKey < targetKey) {
                low = mid + 1;
            } else {
                high = mid - 1;
            }
        }
        return -1;
    }
};

} // namespace FlowerShop::DS
