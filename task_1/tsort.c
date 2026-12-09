#include <ctype.h>  // isdigit
#include <errno.h>  // defines the integer variable errno, which is
#include <stddef.h> // size_t, SIZE_MAX, etc
#include <stdio.h>  // printf, etc
#include <stdlib.h> // exit, strtoull, random
//    set by system calls and some library functions in the event of an error
//    to indicate what went wrong
#include <limits.h> // INT_MAX, UINT_MAX
#include <pthread.h>
#include <stdint.h> // SIZE_MAX
#include <string.h> // strerror

size_t positive_parse(const char *str) {
  if (*str == '\0') {
    fprintf(stderr, "Invalid number\n");
    exit(1);
  }

  // arrays in c are stored in contiguous memory, therefore, the elements are
  // stored directly next to each other
  for (const char *p = str; *p != '\0'; p++) {
    if (!isdigit((unsigned char)*p)) {
      fprintf(stderr, "Invalid number: %s\n",
              str); // receives the address stored in str and reads consecutive
                    // characters until it reaches \0
      exit(1);
    }
  }

  // convert string to the integer
  errno = 0; // reset
  unsigned long long value = strtoull(str, NULL, 10);
  if (errno == ERANGE || value > SIZE_MAX ||
      value == 0) { // ERANGE - result too large
    fprintf(stderr, "Invalid number: %s\n",
            str); // stream: stdin - 0, stdout - 1, stderr - 2
    exit(1);
  }
  return (size_t)value;
}

void print_array(const unsigned int *array, size_t arr_total) {
  for (size_t i = 0; i < arr_total; ++i) {
    if (i == 10 && arr_total > 20) {
      i = arr_total - 10;
    }
    printf("%u\n", array[i]);
  }
}

unsigned int calculate_checksum(const unsigned int *array, size_t arr_total) {
  //  XOR
  // 0 0 0
  // 0 1 1
  // 1 0 1
  // 1 1 0
  unsigned int checksum = 0;
  for (size_t i = 0; i < arr_total; ++i) {
    checksum ^= array[i];
  }
  return checksum;
}

void bubble_sort(unsigned int *array, size_t arr_total) {
  if (arr_total < 2)
    return;

  for (size_t i = 0; i < arr_total - 1; ++i) {
    for (size_t j = 0; j < arr_total - i - 1; ++j) {
      if (array[j] > array[j + 1]) {
        unsigned int temp = array[j];
        array[j] = array[j + 1];
        array[j + 1] = temp;
      }
    }
  }
}

typedef struct {
  unsigned int *array;
  size_t n;
  size_t k;
} SharedData;

typedef struct {
  SharedData *data;
  size_t subarray_index;
} WorkerData;

void *worker(void *arg) {
  printf("Worker is active!\n");
  WorkerData *worker_data = arg;
  SharedData *data = worker_data->data; // retrieves the address stored in the
                                        // shared member of worker_data
  size_t index = worker_data->subarray_index;

  if (index >= data->n) {
    return NULL;
  }

  bubble_sort(data->array + index * data->k, data->k);
  return NULL;
}

int main(int argc, char *argv[]) {
  if (argc != 4) {
    fprintf(stderr, "Usage: %s <n> <k> <t>\n", argv[0]);
    return 1;
  }
  // $ ./tsort <n> <k> <t> e.g. 5 100 2
  // The arguments are positive integers representing:
  // • <n> — the number of subarrays;
  // • <k> — the number of elements in each subarray;
  // • <t> — the number of worker threads

  size_t n = positive_parse(argv[1]);
  size_t k = positive_parse(argv[2]);
  size_t t = positive_parse(argv[3]);

  printf("%zu\n", n);
  printf("%zu\n", k);
  printf("%zu\n", t);

  /* Array */
  if (n > SIZE_MAX / k) { // n * k > SIZE_MAX
    fprintf(stderr, "Out of the range! ");
    return 1;
  }
  size_t arr_total = n * k;
  printf("Total number of elements in the array: %zu\n", arr_total);

  if (arr_total >
      SIZE_MAX /
          sizeof(
              unsigned int)) { // arr_total  * sizeof(unsigned int) > SIZE_MAX
    fprintf(stderr, "Out of the range! ");
    return 1;
  }
  size_t bytes = arr_total * sizeof(unsigned int);

  // The malloc() function allocates size bytes and returns a pointer to the
  //   allocated memory

  unsigned int *array =
      malloc(bytes); // declares a pointer to dynamically allocated memory
  // unsigned int(4 byte) -> so for each element would be allocated 4 bytes

  // check whether malloc worked
  if (array == NULL) {
    fprintf(stderr, "Memory was not allocated!");
    return 1;
  }

  /* fill an array with some random numbers in unspecified range */
  for (size_t i = 0; i < arr_total; ++i) {
    array[i] =
        ((unsigned int)rand() << 1) |
        (rand() &
         1); // after those manipulations it becomes exactly equal to UINT_MAX
  }

  printf("RAND_MAX: %i\n", RAND_MAX); // 2147483647
  printf("INT_MAX:  %d\n", INT_MAX);  // 2147483647
  printf("UINT_MAX: %u\n", UINT_MAX); // 4294967295

  print_array(array, arr_total);
  printf("---------------------\n");
  // printf("%u\n", calculate_checksum(array, arr_total));

  // for (size_t i = 0; i < n; ++i) {
  //   bubble_sort(array + i * k,
  //               k); // moving and sorting the next subarray each time
  // }

  SharedData data;
  data.array = array;
  data.n = n;
  data.k = k;

  if (t > SIZE_MAX / sizeof(WorkerData)) {
    fprintf(stderr, "Out of the range! ");
    free(array);
    return 1;
  }
  WorkerData *workers = malloc(t * sizeof(WorkerData));
  if (workers == NULL) {
    fprintf(stderr, "Memory allocation failed!\n");
    free(array);
    return 1;
  }

  // workers - threads
  if (t > SIZE_MAX / sizeof(pthread_t)) {
    fprintf(stderr, "Out of the range! ");
    free(array);
    return 1;
  }
  pthread_t *threads = malloc(t * sizeof(pthread_t));
  if (threads == NULL) {
    fprintf(stderr, "Memory allocation failed!\n");
    free(array);
    return 1;
  }

  size_t counter = 0; // counts the number of threads
  for (size_t i = 0; i < t; ++i) {
    workers[i].data = &data;
    workers[i].subarray_index = i;

    int status = pthread_create(&threads[i], NULL, worker, &workers[i]);
    if (status != 0) {
      fprintf(stderr, "Error occurred: %s\n", strerror(status));
      // if one thread has failed, we need to join other that was successfully
      // created
      for (size_t j = 0; j < counter; ++j) {
        int status = pthread_join(threads[j], NULL);
        if (status != 0) {
          fprintf(stderr, "Error occurred: %s\n", strerror(status));
          // if join fails we cannot guarantee that the worker has finished
          // accessing the array
          exit(EXIT_FAILURE);
        }
      }
      free(threads);
      free(array);
      return 1;
    }
    counter++;
  }

  for (size_t i = 0; i < t; ++i) {
    int status = pthread_join(threads[i], NULL);
    if (status != 0) {
      fprintf(stderr, "Error occurred: %s\n", strerror(status));
      exit(EXIT_FAILURE);
    }
  }

  printf("After sorting:\n");
  print_array(array, arr_total);

  printf("Checksum: %u\n", calculate_checksum(array, arr_total));

  printf("Done!\n");

  free(workers);
  free(threads);
  free(array);
}