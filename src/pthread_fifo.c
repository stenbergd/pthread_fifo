/**
 * @brief	Source code file of thread-safe FIFO queue using POSIX pthread and semaphore
 * 			implemented as a memory ring buffer
 */

/* Includes -------------------------------------------------*/
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include <sys/time.h>

#include "pthread_fifo.h"

/**
 * @brief	Creates a new FIFO queue, dynamically allocating necessary memory and resources
 * @param queue : Pointer to FIFO queue to be created
 * @param max_nbr_items : Sets maximum number of FIFO queue items
 * @param item_size : Size of each FIFO queue item
 * @retval	0 if OK, else error
 */
int pthread_fifo_create(struct pthread_fifo *queue, size_t max_nbr_items, size_t item_size)
{
	int status = PQUEUE_OK;
	int retval = 0;

	if (NULL == queue || 0 == max_nbr_items || 0 == item_size) {
		status = PQUEUE_ERR;
		goto out;
	}

	memset(queue, 0, sizeof(struct pthread_fifo));

	retval = sem_init(&queue->sem, 0, 0);
	if (0 != retval) {
		status = PQUEUE_ERR;
		goto out;
	}
	queue->semaphore_initialized = 1;

	retval = pthread_mutex_init(&queue->mutex, NULL);
	if (0 != retval) {
		status = PQUEUE_ERR;
		goto out;
	}
	queue->mutex_initialized = 1;

	queue->buffer = malloc(item_size * max_nbr_items);
	if (NULL == queue->buffer) {
		status = PQUEUE_ERR;
		goto out;
	}

	queue->front = 0;
	queue->back = 0;
	queue->count = 0;

	queue->max_nbr_items = max_nbr_items;
	queue->item_size = item_size;

out:
	if (PQUEUE_OK != status) {
		if (0 != queue->mutex_initialized) {
			pthread_mutex_destroy(&queue->mutex);
		}

		if (0 != queue->semaphore_initialized) {
			sem_destroy(&queue->sem);
		}

		if (NULL != queue->buffer) {
			free(queue->buffer);
			queue->buffer = NULL;
		}
	}

	return status;
}

/**
 * @brief	Sends a new FIFO queue item by copying the data of it to the FIFO queue ring buffer
 * @param queue : Pointer to FIFO queue definition
 * @param item : Pointer to data buffer to be copied to FIFO queue
 * @retval	0 if OK
 * @retval	PQUEUE_ERR if an error occurred
 * @retval	PQUEUE_ERR_QUEUE_FULL if the queue is full
 */
int pthread_fifo_enqueue(struct pthread_fifo *queue, const uint8_t *item)
{
	int status = PQUEUE_OK;
	int retval = 0;

	if (NULL == queue || NULL == item) {
		status = PQUEUE_ERR;
		goto out;
	}

	retval = pthread_mutex_lock(&queue->mutex);
	if (0 != retval) {
		status = PQUEUE_ERR;
		goto out;
	}

	if (queue->count >= queue->max_nbr_items) {
		status = PQUEUE_ERR_QUEUE_FULL;
		goto out_unlock;
	}

	size_t offset = queue->item_size * queue->back;
	memcpy(&queue->buffer[offset], item, queue->item_size);

	queue->back = (queue->back + 1) % queue->max_nbr_items;
	queue->count++;

out_unlock:
	retval = pthread_mutex_unlock(&queue->mutex);
	if (0 != retval) {
		status = PQUEUE_ERR;
	}

	// If everything went OK, post the semaphore to notify waiting threads that a new item is available
	if (PQUEUE_OK == status) {
		retval = sem_post(&queue->sem);
		if (0 != retval) {
			status = PQUEUE_ERR;
		}
	}

out:
	return status;
}

/**
 * @brief	Fetches the next FIFO queue item. Function call is blocking with an optional timeout.
 * @param queue : Pointer to FIFO queue definition
 * @param item : Pointer to item data buffer to which data will be copied to from the FIFO queue buffer
 * @param timeout : Timespec struct defining max blocking time. If set to NULL call will block until new queue item becomes available.
 * @retval	0 if OK, else error
 */
int pthread_fifo_dequeue(struct pthread_fifo *queue, uint8_t *item, const struct timespec *timeout)
{
	int status = PQUEUE_OK;
	int retval = 0;

	if (NULL == queue || NULL == item) {
		status = PQUEUE_ERR;
		goto out;
	}

	if (NULL != timeout) {
		// Validate timeout fields for non-negative values
		if (timeout->tv_sec < 0 || timeout->tv_nsec < 0 || timeout->tv_nsec >= 1000000000) {
			status = PQUEUE_ERR;
			goto out;
		}

		struct timespec abstimeout;

		retval = clock_gettime(CLOCK_REALTIME, &abstimeout); // CLOCK_REALTIME is not ideal for this as it is affected by system time changes, but it is the only POSIX standard clock available on all platforms and for the sem_timedwait() function. CLOCK_MONOTONIC would be better, but it is not available on all platforms and not supported by sem_timedwait() on all platforms.
		if (0 != retval) {
			status = PQUEUE_ERR;
			goto out;
		}

		abstimeout.tv_sec += timeout->tv_sec;
		abstimeout.tv_nsec += timeout->tv_nsec;

		if (abstimeout.tv_nsec >= 1000000000) {
			abstimeout.tv_sec++;
			abstimeout.tv_nsec -= 1000000000;
		}

		retval = sem_timedwait(&queue->sem, &abstimeout);
		if (0 != retval) {
			if (errno == ETIMEDOUT) {
				status = PQUEUE_ERR_TIMEOUT;
			} else {
				status = PQUEUE_ERR;
			}
			goto out;
		}
	} else {
		retval = sem_wait(&queue->sem);
		if (0 != retval) {
			status = PQUEUE_ERR;
			goto out;
		}
	}

	retval = pthread_mutex_lock(&queue->mutex);
	if (0 != retval) {
		status = PQUEUE_ERR;
		goto out;
	}

	if (queue->item_size > 0) {
		memcpy(item, &queue->buffer[queue->item_size*queue->front], queue->item_size);
	}

	queue->front = (queue->front + 1) % queue->max_nbr_items;
	queue->count--;

	retval = pthread_mutex_unlock(&queue->mutex);
	if (0 != retval) {
		status = PQUEUE_ERR;
		goto out;
	}

out:
	return status;
}

/**
 * @brief	Frees up FIFO queue allocated memory and destroys associated mutex and semaphore
 * @param queue : Pointer to FIFO queue definition
 * @retval	0 if OK, else error
 */
int pthread_fifo_destroy(struct pthread_fifo *queue)
{
	int status = PQUEUE_OK;
	int retval = 0;

	if (NULL == queue) {
		status = PQUEUE_ERR;
		goto out;
	}

	// Attempt to lock the mutex only if it looks initialized
	if (0 != queue->mutex_initialized) {
		retval = pthread_mutex_lock(&queue->mutex);
		if (0 != retval) {
			status = PQUEUE_ERR;
			goto out;
		}
	}

	if (queue->buffer != NULL) {
		free(queue->buffer);
		queue->buffer = NULL;
	}

	if (0 != queue->mutex_initialized) {
		retval = pthread_mutex_unlock(&queue->mutex);
		if (0 != retval) {
			status = PQUEUE_ERR;
			goto out;
		}
	}

out:
	if (0 != queue->mutex_initialized) {
		pthread_mutex_destroy(&queue->mutex);
	}

	if (0 != queue->semaphore_initialized) {
		sem_destroy(&queue->sem);
	}

	return status;
}