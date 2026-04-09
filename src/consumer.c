#include "ml_thread.h"
#include <stdio.h>

void *consumer(void *arg) {
  (void)arg;

  /**
   * TODO: Consumer thread logic.
   * * Each consumer is responsible for:
   * 1. Safely retrieving a task from the shared circular buffer.
   * 2. Checking for the termination signal (is_last flag).
   * 3. Performing matrix-vector multiplication.
   * 4. Finding the predicted class.
   * 5. Storing the result in the global 'predictions' array.
   * * Refer to the Lab Writeup for synchronization details and the
   * mathematical definition of the inference task.
   */

  // --- YOUR CODE STARTS HERE ---
  for (;;) {
    InferenceTask task;

    pthread_mutex_lock(&mutex);
    while (count == 0) {
      pthread_cond_wait(&not_empty, &mutex);
    }

    task = queue[head];
    head = (head + 1) % BUFFER_SIZE;
    --count;
    pthread_cond_signal(&not_full);
    pthread_mutex_unlock(&mutex);

    if (task.is_last) {
      break;
    }

    float scores[NUM_CLASSES] = {0};
    for (size_t j = 0; j < NUM_CLASSES; ++j) {
      float sum = 0.0f;
      for (int k = 0; k < IMG_SIZE; ++k) {
        sum += task.pixels[k] * weights[k][j];
      }
      scores[j] = sum;
    }

    int best_class = 0;
    for (size_t j = 1; j < NUM_CLASSES; ++j) {
      if (scores[j] > scores[best_class]) {
        best_class = j;
      }
    }

    predictions[task.image_id] = best_class;
    ground_truth[task.image_id] = task.label;
  }
  // --- YOUR CODE ENDS HERE ---

  return NULL;
}
