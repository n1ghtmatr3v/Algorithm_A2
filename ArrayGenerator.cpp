#include <iostream>
#include <vector>
#include <random>
#include <algorithm>
#include <chrono>
#include <fstream>

using namespace std;

enum class ArrayType {
    RANDOM,
    REVERSED,
    ALMOST_SORTED
};

class ArrayGenerator {
public:
    ArrayGenerator(int maxSize, int minValue, int maxValue)
        : maxSize_(maxSize), minValue_(minValue), maxValue_(maxValue) {

        random_device rd;
        mt19937 gen(rd());
        uniform_int_distribution<int> dist(minValue_, maxValue_);

        randomBase_.resize(maxSize_);
        for (int i = 0; i < maxSize_; ++i) {
            randomBase_[i] = dist(gen);
        }

        reversedBase_ = randomBase_;
        sort(reversedBase_.begin(), reversedBase_.end());
        reverse(reversedBase_.begin(), reversedBase_.end());

        almostSortedBase_ = randomBase_;
        sort(almostSortedBase_.begin(), almostSortedBase_.end());

        int swapsCount = maxSize_ / 20;
        for (int i = 0; i < swapsCount; ++i) {
            int a = gen() % maxSize_;
            int b = gen() % maxSize_;
            swap(almostSortedBase_[a], almostSortedBase_[b]);
        }
    }

    vector<int> getArray(ArrayType type, int size) const {
        vector<int> result;

        if (size > maxSize_) {
            size = maxSize_;
        }

        result.resize(size);

        const vector<int>* source = nullptr;
        switch (type) {
        case ArrayType::RANDOM:
            source = &randomBase_;
            break;
        case ArrayType::REVERSED:
            source = &reversedBase_;
            break;
        case ArrayType::ALMOST_SORTED:
            source = &almostSortedBase_;
            break;
        }

        for (int i = 0; i < size; ++i) {
            result[i] = (*source)[i];
        }

        return result;
    }

private:
    int maxSize_;
    int minValue_;
    int maxValue_;

    vector<int> randomBase_;
    vector<int> reversedBase_;
    vector<int> almostSortedBase_;
};

class SortTester {
public:
    long long testMergeSort(const vector<int>& arr, int repeats = 5) {
        long long total = 0;
        for (int i = 0; i < repeats; ++i) {
            vector<int> copy = arr;
            auto start = chrono::high_resolution_clock::now();
            mergeSort(copy, 0, (int)copy.size() - 1);
            auto end = chrono::high_resolution_clock::now();
            long long usec = chrono::duration_cast<chrono::microseconds>(end - start).count();
            total += usec;
        }
        return total / repeats;
    }

    long long testHybridMergeInsertion(const vector<int>& arr, int threshold, int repeats = 5) {
        long long total = 0;
        for (int i = 0; i < repeats; ++i) {
            vector<int> copy = arr;
            auto start = chrono::high_resolution_clock::now();
            hybridMergeSort(copy, 0, (int)copy.size() - 1, threshold);
            auto end = chrono::high_resolution_clock::now();
            long long usec = chrono::duration_cast<chrono::microseconds>(end - start).count();
            total += usec;
        }
        return total / repeats;
    }

    void mergeSort(vector<int>& a, int left, int right) {
        if (left >= right) {
            return;
        }
        int mid = left + (right - left) / 2;
        mergeSort(a, left, mid);
        mergeSort(a, mid + 1, right);
        merge(a, left, mid, right);
    }
    void hybridMergeSort(vector<int>& a, int left, int right, int threshold) {
        int len = right - left + 1;
        if (len <= threshold) {
            insertionSort(a, left, right);
            return;
        }
        int mid = left + (right - left) / 2;
        hybridMergeSort(a, left, mid, threshold);
        hybridMergeSort(a, mid + 1, right, threshold);
        merge(a, left, mid, right);
    }

private:
    void insertionSort(vector<int>& a, int left, int right) {
        for (int i = left + 1; i <= right; ++i) {
            int key = a[i];
            int j = i - 1;
            while (j >= left && a[j] > key) {
                a[j + 1] = a[j];
                j--;
            }
            a[j + 1] = key;
        }
    }

    void merge(vector<int>& a, int left, int mid, int right) {
        int n1 = mid - left + 1;
        int n2 = right - mid;

        vector<int> L(n1);
        vector<int> R(n2);

        for (int i = 0; i < n1; ++i) {
            L[i] = a[left + i];
        }
        for (int j = 0; j < n2; ++j) {
            R[j] = a[mid + 1 + j];
        }

        int i = 0, j = 0, k = left;

        while (i < n1 && j < n2) {
            if (L[i] <= R[j]) {
                a[k] = L[i];
                i++;
            }
            else {
                a[k] = R[j];
                j++;
            }
            k++;
        }

        while (i < n1) {
            a[k] = L[i];
            i++;
            k++;
        }

        while (j < n2) {
            a[k] = R[j];
            j++;
            k++;
        }
    }
};

int main() {
    const int MAX_SIZE = 100000;
    const int MIN_SIZE = 500;
    const int STEP = 100;
    const int REPEATS = 5;
    const int RANDOM_MIN = 0;
    const int RANDOM_MAX = 6000;

    const int HYBRID_THRESHOLD = 20;

    ArrayGenerator generator(MAX_SIZE, RANDOM_MIN, RANDOM_MAX);
    SortTester tester;

    ofstream outRandom("random_results.csv");
    ofstream outReversed("reversed_results.csv");
    ofstream outAlmost("almost_sorted_results.csv");

    if (!outRandom || !outReversed || !outAlmost) {
        cerr << "Не удалось открыть файлы для записи результатов\n";
        return 1;
    }

    outRandom << "size,merge_us,hybrid_us\n";
    outReversed << "size,merge_us,hybrid_us\n";
    outAlmost << "size,merge_us,hybrid_us\n";

    for (int size = MIN_SIZE; size <= MAX_SIZE; size += STEP) {
        vector<int> arrRandom = generator.getArray(ArrayType::RANDOM, size);
        long long tMergeRandom = tester.testMergeSort(arrRandom, REPEATS);
        long long tHybridRandom = tester.testHybridMergeInsertion(arrRandom, HYBRID_THRESHOLD, REPEATS);
        outRandom << size << "," << tMergeRandom << "," << tHybridRandom << "\n";

        vector<int> arrReversed = generator.getArray(ArrayType::REVERSED, size);
        long long tMergeReversed = tester.testMergeSort(arrReversed, REPEATS);
        long long tHybridReversed = tester.testHybridMergeInsertion(arrReversed, HYBRID_THRESHOLD, REPEATS);
        outReversed << size << "," << tMergeReversed << "," << tHybridReversed << "\n";

        vector<int> arrAlmost = generator.getArray(ArrayType::ALMOST_SORTED, size);
        long long tMergeAlmost = tester.testMergeSort(arrAlmost, REPEATS);
        long long tHybridAlmost = tester.testHybridMergeInsertion(arrAlmost, HYBRID_THRESHOLD, REPEATS);
        outAlmost << size << "," << tMergeAlmost << "," << tHybridAlmost << "\n";

        if (size % 5000 == 0) {
            cout << "size = " << size << " done\n";
        }
    }

    cout << "Измерения завершены. Результаты в файлах:\n";
    cout << "  random_results.csv\n";
    cout << "  reversed_results.csv\n";
    cout << "  almost_sorted_results.csv\n";

    return 0;
}