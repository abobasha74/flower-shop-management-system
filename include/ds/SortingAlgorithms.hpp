#pragma once

#include "ds/DynamicArray.hpp"
#include <cstddef>
#include <utility>

namespace FlowerShop::DS {

/**
 * @brief خوارزميات الفرز المُنفذة يدوياً (Quick Sort, Merge Sort, Insertion Sort)
 * Manual sorting implementations without using std::sort or std::stable_sort.
 */
class SortingAlgorithms {
public:
    // فرز سريع (Quick Sort) - مناسب للفرز حسب السعر والشعبية - O(n log n) average
    template <typename T, typename Compare>
    static void quickSort(DynamicArray<T>& arr, Compare comp) {
        if (arr.size() <= 1) {
            return;
        }
        quickSortRange(arr, 0, static_cast<long long>(arr.size()) - 1, comp);
    }

    // فرز الدمج (Merge Sort) - فرز مستقر مناسب لأسماء المنتجات العربية - O(n log n) worst-case
    template <typename T, typename Compare>
    static void mergeSort(DynamicArray<T>& arr, Compare comp) {
        if (arr.size() <= 1) {
            return;
        }
        DynamicArray<T> buffer(arr.size());
        for (std::size_t i = 0; i < arr.size(); ++i) {
            buffer.pushBack(arr[i]);
        }
        mergeSortRange(arr, buffer, 0, arr.size() - 1, comp);
    }

    // فرز الإدراج (Insertion Sort) - فعال للمجموعات الصغيرة أو شبه المرتبة
    template <typename T, typename Compare>
    static void insertionSort(DynamicArray<T>& arr, Compare comp) {
        const std::size_t n = arr.size();
        for (std::size_t i = 1; i < n; ++i) {
            T key = std::move(arr[i]);
            std::size_t j = i;
            while (j > 0 && comp(key, arr[j - 1])) {
                arr[j] = std::move(arr[j - 1]);
                --j;
            }
            arr[j] = std::move(key);
        }
    }

private:
    template <typename T, typename Compare>
    static void quickSortRange(DynamicArray<T>& arr, long long low, long long high, Compare comp) {
        if (low >= high) {
            return;
        }
        // Median-of-three pivot selection to avoid worst-case on sorted input
        const long long mid = low + (high - low) / 2;
        if (comp(arr[static_cast<std::size_t>(mid)], arr[static_cast<std::size_t>(low)])) {
            std::swap(arr[static_cast<std::size_t>(mid)], arr[static_cast<std::size_t>(low)]);
        }
        if (comp(arr[static_cast<std::size_t>(high)], arr[static_cast<std::size_t>(low)])) {
            std::swap(arr[static_cast<std::size_t>(high)], arr[static_cast<std::size_t>(low)]);
        }
        if (comp(arr[static_cast<std::size_t>(mid)], arr[static_cast<std::size_t>(high)])) {
            std::swap(arr[static_cast<std::size_t>(mid)], arr[static_cast<std::size_t>(high)]);
        }

        const T pivot = arr[static_cast<std::size_t>(mid)];
        long long lt = low;
        long long idx = low;
        long long gt = high;
        while (idx <= gt) {
            if (comp(arr[static_cast<std::size_t>(idx)], pivot)) {
                std::swap(arr[static_cast<std::size_t>(lt)], arr[static_cast<std::size_t>(idx)]);
                ++lt;
                ++idx;
            } else if (comp(pivot, arr[static_cast<std::size_t>(idx)])) {
                std::swap(arr[static_cast<std::size_t>(idx)], arr[static_cast<std::size_t>(gt)]);
                --gt;
            } else {
                ++idx;
            }
        }

        quickSortRange(arr, low, lt - 1, comp);
        quickSortRange(arr, gt + 1, high, comp);
    }

    template <typename T, typename Compare>
    static void mergeSortRange(DynamicArray<T>& arr, DynamicArray<T>& buffer,
                               std::size_t left, std::size_t right, Compare comp) {
        if (left >= right) {
            return;
        }
        const std::size_t mid = left + (right - left) / 2;
        mergeSortRange(arr, buffer, left, mid, comp);
        mergeSortRange(arr, buffer, mid + 1, right, comp);
        mergeRanges(arr, buffer, left, mid, right, comp);
    }

    template <typename T, typename Compare>
    static void mergeRanges(DynamicArray<T>& arr, DynamicArray<T>& buffer,
                            std::size_t left, std::size_t mid, std::size_t right, Compare comp) {
        for (std::size_t k = left; k <= right; ++k) {
            buffer[k] = std::move(arr[k]);
        }
        std::size_t i = left;
        std::size_t j = mid + 1;
        std::size_t k = left;

        while (i <= mid && j <= right) {
            // Preserve stability: if equal, take left element first
            if (!comp(buffer[j], buffer[i])) {
                arr[k++] = std::move(buffer[i++]);
            } else {
                arr[k++] = std::move(buffer[j++]);
            }
        }
        while (i <= mid) {
            arr[k++] = std::move(buffer[i++]);
        }
        while (j <= right) {
            arr[k++] = std::move(buffer[j++]);
        }
    }
};

} // namespace FlowerShop::DS
