#include "ml_thread.h"
#include <stdio.h>
#include <stdlib.h>

#define IMAGE_PATH "data/images.bin"
#define LABELS_PATH "data/labels.bin"

void *producer(void *arg) {
  int num_workers = *(int *)arg;
  /**
   * TODO: Producer thread logic.
   * * The producer is responsible for:
   * 1. Opening the image and label binary files.
   * 2. Reading image data and labels into InferenceTask structures.
   * 3. Safely adding tasks to the shared circular buffer (handling full
   * buffer).
   * 4. Sending a termination signal to each worker thread.
   * * Please refer to the Lab Writeup for details on circular buffer management
   * and thread synchronization using mutex/condition variables.
   */

  // --- YOUR CODE STARTS HERE ---
  FILE *images_file = fopen(IMAGE_PATH, "rb");
  if (images_file == NULL) {
    return NULL;
  }
  FILE *labels_file = fopen(LABELS_PATH, "rb");
  if (labels_file == NULL) {
    fclose(images_file);
    return NULL;
  }

  InferenceTask *buff = calloc(TOTAL_IMAGES, sizeof(InferenceTask));

  if (buff == NULL) {
    fclose(images_file);
    fclose(labels_file);
    return NULL;
  }

  for (size_t i = 0; i < TOTAL_IMAGES; ++i) {
    if (fread(&buff[i].pixels, sizeof(float), IMG_SIZE, images_file) !=
            IMG_SIZE ||
        fread(&buff[i].label, sizeof(int), 1, labels_file) != 1) {
      free(buff);
      fclose(images_file);
      fclose(labels_file);
      return NULL;
    }
    buff[i].image_id = i;
    buff[i].is_last = 0;

    pthread_mutex_lock(&mutex);
    while ((count == BUFFER_SIZE)) {
      pthread_cond_wait(&not_full, &mutex);
    }

    queue[tail] = buff[i];
    ++count;

    tail = (tail + 1) % BUFFER_SIZE;
    pthread_cond_signal(&not_empty);
    pthread_mutex_unlock(&mutex);
  }
  for (int i = 0; i < num_workers; ++i) {
    InferenceTask stop = {0};
    stop.is_last = 1;
    pthread_mutex_lock(&mutex);
    while (count == BUFFER_SIZE) {
      pthread_cond_wait(&not_full, &mutex);
    }
    queue[tail] = stop;
    ++count;
    tail = (tail + 1) % BUFFER_SIZE;
    pthread_cond_signal(&not_empty);
    pthread_mutex_unlock(&mutex);
  }

  free(buff);
  fclose(images_file);
  fclose(labels_file);

  return NULL;
}
