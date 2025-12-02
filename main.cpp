// Get modern behaviour out of time.h, per https://stackoverflow.com/a/40515669
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <algorithm>
#include <cassert>

/*
#define DATA_T int64_t
#define DATA_PRINTF "%ld"
#define RAND_EXPR (rand() % 256 - 128)
*/
#define DATA_T double
#define DATA_PRINTF "%g"
#define RAND_EXPR ((double)rand() / RAND_MAX - 0.5)


/*
*  Utility code to create appropriate arrays.
*/

enum array_ordering { RANDOM, SORTED, REVERSE_SORTED, ALMOST_SORTED, MANY_DUPLICATE };

void gently_shuffle_array(DATA_T* array, uint64_t length) {
    uint64_t limit = 10;
    // shuffle array indicies a little, with nearby values
    for (uint64_t i = 0; i < length - limit - 1; i++) {
        uint64_t offset = rand() % limit;
        DATA_T tmp = array[i + offset];
        array[i + offset] = array[i];
        array[i] = tmp;
    }
}

DATA_T* create_array(uint64_t length, array_ordering order) {
    DATA_T* array = (DATA_T*)malloc(length * sizeof(DATA_T));
    if (array == NULL) {
        return NULL;
    }
    for (uint64_t i = 0; i < length; i++) {
        array[i] = RAND_EXPR;
    }

    // order the array as requested
    switch (order) {
    case RANDOM:
        break;
    case SORTED:
        std::sort(array, array + length);
        break;
    case ALMOST_SORTED:
        std::sort(array, array + length);
        gently_shuffle_array(array, length);
        break;
    case REVERSE_SORTED:
        std::sort(array, array + length);
        std::reverse(array, array + length);
        break;
    case MANY_DUPLICATE:
        for (uint64_t i = 0; i < length/2; i++) {
            uint64_t target = rand() % length;
            array[target] = array[i];
        };
        break;
    }
    return array;
}


/*
*  Library sorting implementations, adapted to have the same (DATA_T*, uint64_t) signature.
*/

int data_cmp(const void* a, const void* b) {
    // comparator function for qsort, per https://en.cppreference.com/w/c/algorithm/qsort
    DATA_T arg1 = *(const DATA_T*)a;
    DATA_T arg2 = *(const DATA_T*)b;
    if (arg1 < arg2) return -1;
    if (arg1 > arg2) return 1;
    return 0;
}

void quicksort(DATA_T* array, uint64_t length) {
    qsort(array, length, sizeof(DATA_T), data_cmp);
}

void merge(DATA_T* a, uint64_t n, uint64_t m) {
    // adapt merge to the same interface the other functions use
    uint64_t i, j, k;
    DATA_T* x = (DATA_T*)malloc(n * sizeof (DATA_T*));
    for (i = 0, j = m, k = 0; k < n; k++) {
        x[k] = j == n      ? a[i++]
             : i == m      ? a[j++]
             : a[j] < a[i] ? a[j++]
             :               a[i++];
    }
    for (i = 0; i < n; i++) {
        a[i] = x[i];
    }
    free(x);
}

void merge_sort(DATA_T* a, uint64_t n) {
    if (n < 2)
        return;
    uint64_t m = n / 2;
    merge_sort(a, m);
    merge_sort(a + m, n - m);
    merge(a, n, m);
}

void insertion_sort(DATA_T* a, const uint64_t n) {
	for(uint64_t i = 1; i < n; ++i) {
		int key = a[i];
		uint64_t j = i;
		while( (j > 0) && (key < a[j - 1]) ) {
			a[j] = a[j - 1];
			--j;
		}
		a[j] = key;
	}
}

/*
*  Testing code.
*/

bool is_sorted(DATA_T* array, uint64_t length) {
    for (uint64_t i = 0; i < length - 1; i++) {
        if (array[i] > array[i + 1]) {
            return false;
        }
    }
    return true;
}

void time_sort(const char* descr, void(*sort)(DATA_T*, uint64_t), uint64_t length, array_ordering order) {
    struct timespec start, end;

    DATA_T* array = create_array(length, order);
    if (array == NULL) {
        printf("Couldn't allocate.\n");
        return;
    }

    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &start);
    sort(array, length);
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &end);
    assert(is_sorted(array, length));

    free(array);
    double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    printf("%25s sorted %8lu values in %7.2f ms\n", descr, length, elapsed * 1000);
}

void time_them(uint64_t length) {
    time_sort("qsort on random", quicksort, length, RANDOM);
    time_sort("merge_sort on random", merge_sort, length, RANDOM);
    time_sort("insertion_sort on random", insertion_sort, length, RANDOM);

    time_sort("qsort on sorted", quicksort, length, SORTED);
    time_sort("merge_sort on sorted", merge_sort, length, SORTED);
    time_sort("insertion_sort on sorted", insertion_sort, length, SORTED);

    time_sort("qsort on reverse sorted", quicksort, length, REVERSE_SORTED);
    time_sort("merge_sort on reverse sorted", merge_sort, length, REVERSE_SORTED);
    time_sort("insertion_sort on reverse sorted", insertion_sort, length, REVERSE_SORTED);

    time_sort("qsort on ALMOST_SORTED", quicksort, length, ALMOST_SORTED);
    time_sort("merge_sort on ALMOST_SORTED", merge_sort, length, ALMOST_SORTED);
    time_sort("insertion_sort on ALMOST_SORTED", insertion_sort, length, ALMOST_SORTED);

    time_sort("qsort on MANY_DUPLICATE", quicksort, length, MANY_DUPLICATE);
    time_sort("merge_sort on MANY_DUPLICATE", merge_sort, length, MANY_DUPLICATE);
    time_sort("insertion_sort on MANY_DUPLICATE", insertion_sort, length, MANY_DUPLICATE);
}

void just_sort(void(*sort)(DATA_T*, uint64_t), uint64_t length, array_ordering order) {
    DATA_T* array = create_array(length, order);
    if (array == NULL) {
        printf("Couldn't allocate.\n");
        return;
    }
    sort(array, length);
    assert(is_sorted(array, length));
    free(array);
}


int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("Must give array size on command line.\n");
        return 1;
    }
    uint64_t length = atol(argv[1]);
    printf("Array size: %lu kB\n", length * sizeof(DATA_T) / 1024);
    
    // Warm up to get the CPU out of a low-power state...
    // just_sort(quicksort, length, RANDOM);
    // just_sort(quicksort, length, RANDOM);
    // just_sort(quicksort, length, RANDOM);
    
    // The real test...
    time_them(length);

    return 0;
}


