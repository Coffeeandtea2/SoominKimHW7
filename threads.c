/*
 * Lecture 8 (IPC) Homework: Threads and synchronization
 *
 * The program:
 *   1. Inputs an integer value N.
 *   2. Allocates an array of N random integer values on the heap (malloc/free).
 *   3. Splits the array into 4 parts of approximately equal size
 *      (N must be sufficiently large, e.g. 16 or more).
 *   4. Creates 4 worker threads, each of which:
 *        - calculates the sum of the elements in its part;
 *        - adds the result to the global variable `sum`,
 *          which is protected by a mutex to avoid concurrent modification.
 *   5. The main thread:
 *        - prints the content of the array;
 *        - joins the 4 worker threads;
 *        - prints the resulting value of `sum` once all threads finish.
 *
 * Build:  gcc threads.c -o threads -lpthread
 * Run:    ./threads 16
 */

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define NUM_THREADS 4

/* Shared global protected by the mutex. */
static long long sum = 0;
static pthread_mutex_t sum_mtx = PTHREAD_MUTEX_INITIALIZER;

/* Describes the slice of the array a worker is responsible for. */
typedef struct {
    int  id;          /* worker index (0..3), used only for logging */
    int *data;        /* pointer to the start of this worker's part   */
    int  count;       /* number of elements in this worker's part     */
} part_t;

/* Worker thread: sums its part and adds the result to the global sum. */
static void *worker(void *arg) {
    part_t *p = (part_t *) arg;

    long long local = 0;
    for (int i = 0; i < p->count; i++) {
        local += p->data[i];
    }

    /* Critical section: protect the shared global with the mutex. */
    pthread_mutex_lock(&sum_mtx);
    sum += local;
    pthread_mutex_unlock(&sum_mtx);

    printf("Worker %d summed %d elements -> partial sum = %lld\n",
           p->id, p->count, local);
    return NULL;
}

int main(int argc, char *argv[]) {
    int n;

    /* 1. Input N (from argv if given, otherwise read from stdin). */
    if (argc > 1) {
        n = atoi(argv[1]);
    } else {
        printf("Enter N (>= 16): ");
        if (scanf("%d", &n) != 1) {
            fprintf(stderr, "Invalid input.\n");
            return EXIT_FAILURE;
        }
    }

    if (n < 16) {
        fprintf(stderr, "N must be at least 16 (got %d).\n", n);
        return EXIT_FAILURE;
    }

    /* 2. Allocate the array of N random integers on the heap. */
    int *array = malloc((size_t) n * sizeof(int));
    if (array == NULL) {
        perror("malloc");
        return EXIT_FAILURE;
    }

    srand((unsigned) time(NULL));
    for (int i = 0; i < n; i++) {
        array[i] = rand() % 100;   /* values in [0, 99] */
    }

    /* 5a. Print the content of the array. */
    printf("Array (%d elements):\n", n);
    for (int i = 0; i < n; i++) {
        printf("%4d", array[i]);
        if ((i + 1) % 16 == 0 || i == n - 1) {
            printf("\n");
        }
    }

    /* 3. Split into 4 parts of approximately equal size. */
    pthread_t threads[NUM_THREADS];
    part_t    parts[NUM_THREADS];

    int base = n / NUM_THREADS;   /* base size of each part           */
    int rem  = n % NUM_THREADS;   /* first `rem` parts get one extra  */
    int offset = 0;

    for (int t = 0; t < NUM_THREADS; t++) {
        int count = base + (t < rem ? 1 : 0);
        parts[t].id    = t;
        parts[t].data  = array + offset;
        parts[t].count = count;
        offset += count;
    }

    /* 4. Create the 4 worker threads. */
    for (int t = 0; t < NUM_THREADS; t++) {
        int s = pthread_create(&threads[t], NULL, worker, &parts[t]);
        if (s != 0) {
            perror("pthread_create");
            free(array);
            return EXIT_FAILURE;
        }
    }

    /* 5b. Join the 4 worker threads. */
    for (int t = 0; t < NUM_THREADS; t++) {
        int s = pthread_join(threads[t], NULL);
        if (s != 0) {
            perror("pthread_join");
            free(array);
            return EXIT_FAILURE;
        }
    }

    /* 5c. Print the resulting sum. */
    printf("Total sum of all %d elements = %lld\n", n, sum);

    free(array);
    return EXIT_SUCCESS;
}
