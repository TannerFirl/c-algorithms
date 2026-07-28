/*
 * clap_perf_test.c
 *
 * Standalone benchmark harness for arraylist_sort() used to independently
 * verify the "median-of-three pivot selection" optimization commit.
 *
 * It builds an ArrayList of N elements already sorted in ascending order
 * (the pathological worst-case input for a quicksort that always pivots
 * on the last element) and calls arraylist_sort() on it ITERATIONS times
 * (rebuilding the already-sorted list before each call), timing only the
 * calls to arraylist_sort() with a monotonic clock.
 *
 * Usage: clap_perf_test [N] [ITERATIONS]
 *   N            number of elements in the array (default 20000)
 *   ITERATIONS   number of times to sort a freshly-built array (default 1)
 *
 * Prints exactly one line: PERF_TIME_SEC=<seconds>
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "src/arraylist.h"
#include "src/compare-int.h"

static double now_sec(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (double) ts.tv_sec + (double) ts.tv_nsec / 1e9;
}

int main(int argc, char *argv[])
{
	unsigned int n = 20000;
	unsigned int iterations = 1;
	unsigned int iter, i;
	int *values;
	double start, end, total = 0.0;

	if (argc > 1) {
		n = (unsigned int) strtoul(argv[1], NULL, 10);
	}
	if (argc > 2) {
		iterations = (unsigned int) strtoul(argv[2], NULL, 10);
	}

	values = malloc(sizeof(int) * n);
	if (values == NULL) {
		fprintf(stderr, "out of memory allocating %u ints\n", n);
		return 1;
	}
	for (i = 0; i < n; ++i) {
		values[i] = (int) i;
	}

	for (iter = 0; iter < iterations; ++iter) {
		ArrayList *list;
		unsigned int j;

		/* Build a fresh ArrayList containing the already-sorted
		 * ascending sequence 0..n-1 for each iteration, so that
		 * every call to arraylist_sort() sees the same pathological
		 * (already-sorted) input. Only the arraylist_sort() call
		 * itself is timed; list construction is excluded. */
		list = arraylist_new(n);
		if (list == NULL) {
			fprintf(stderr, "failed to allocate arraylist\n");
			return 1;
		}
		for (j = 0; j < n; ++j) {
			arraylist_append(list, &values[j]);
		}

		start = now_sec();
		arraylist_sort(list, int_compare);
		end = now_sec();
		total += (end - start);

		/* Sanity check: verify the list really got sorted. */
		for (j = 1; j < n; ++j) {
			int a = *(int *) list->data[j - 1];
			int b = *(int *) list->data[j];
			if (a > b) {
				fprintf(stderr, "sort result is not ordered "
					"(index %u: %d > %d)\n", j, a, b);
				return 1;
			}
		}

		arraylist_free(list);
	}

	free(values);

	printf("PERF_TIME_SEC=%.9f\n", total);

	return 0;
}
