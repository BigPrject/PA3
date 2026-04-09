#include "ml_thread.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

InferenceTask queue[BUFFER_SIZE];
int head = 0, tail = 0, count = 0;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t not_full = PTHREAD_COND_INITIALIZER;
pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;

#define IMAGE_PATH "data/images.bin"
#define LABELS_PATH "data/labels.bin"
#define WEIGHTS_PATH "data/weights.bin"
float weights[IMG_SIZE][NUM_CLASSES];
int predictions[TOTAL_IMAGES];
int ground_truth[TOTAL_IMAGES];

int main(int argc, char *argv[]) {
  if (argc != 2) {
    printf("Usage: %s <num_workers>\n", argv[0]);
    return 1;
  }

  printf("Buffer Size: %d\n", BUFFER_SIZE);
  printf("Worker Threads: %s\n", argv[1]);
  int workers = atoi(argv[1]);
  if (workers <= 0) {
    printf("num_workers must be > 0\n");
    return 1;
  }
  /* * TODO:
   * 1. Initialize resources and load data files.
   * 2. Create producer and consumer threads.
   * 3. Implement thread joining and timing.
   * * Please refer to the Lab Writeup for detailed implementation
   * requirements.
   */

  // --- YOUR CODE STARTS HERE ---
  struct timespec start, end;
  clock_gettime(CLOCK_MONOTONIC, &start);

  FILE *weights_f = fopen(WEIGHTS_PATH, "rb");
  if (weights_f == NULL) {
    printf("Failed to open weights file\n");
    return 1;
  }
  if (fread(weights, sizeof(float), IMG_SIZE * NUM_CLASSES, weights_f) !=
      IMG_SIZE * NUM_CLASSES) {
    printf("Failed to read weights file\n");
    fclose(weights_f);
    return 1;
  }
  fclose(weights_f);

  head = 0;
  tail = 0;
  count = 0;

  pthread_t producer_thread;
  pthread_t worker_threads[workers];
  pthread_attr_t pattr;

  pthread_attr_init(&pattr);

  if (pthread_create(&producer_thread, &pattr, producer, &workers) != 0) {
    printf("can't create producer\n");
    pthread_attr_destroy(&pattr);
    return 1;
  }

  for (size_t i = 0; i < (size_t)workers; ++i) {
    if (pthread_create(&worker_threads[i], &pattr, consumer, NULL) != 0) {
      printf("can't create consumer\n");
      pthread_attr_destroy(&pattr);
      return 1;
    }
  }
  pthread_attr_destroy(&pattr);

  if (pthread_join(producer_thread, NULL) != 0) {
    printf("producer thread errored \n");
    return 1;
  }
  for (size_t i = 0; i < (size_t)workers; ++i) {
    if (pthread_join(worker_threads[i], NULL) != 0) {
      printf("consumer thread errored \n");
      return 1;
    }
  }

  clock_gettime(CLOCK_MONOTONIC, &end);
  // --- YOUR CODE ENDS HERE ---

  /* *
   * =========================================================================
   * DO NOT MODIFY THE CODE BELOW THIS LINE
   * =========================================================================
   */

  double elapsed =
      (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

  // Check Output (first 20)
  printf("----- Check your results with expected_20.txt -----\n");
  for (int i = 0; i < 20; i++) {
    printf("Image %d: Prediction = %d\n", i, predictions[i]);
  }

  // Verify Results
  int correct = 0;
  for (int i = 0; i < TOTAL_IMAGES; i++) {
    if (predictions[i] == ground_truth[i])
      correct++;
  }

  printf("\nAccuracy: %.2f%% (%d/%d)\n", (float)correct / TOTAL_IMAGES * 100,
         correct, TOTAL_IMAGES);
  printf("Execution Time: %.4f seconds\n", elapsed);

  return 0;
}
