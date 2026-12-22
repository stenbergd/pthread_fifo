/**
 * @brief	pthread_fifo Example 2
 * 			Example of a producer and consumer using the pthread_fifo queue exchanging data of type unsigned int
 * 			This example demonstrates the use of a timeout for the consumer thread when trying to dequeue an item from the queue.
 */

/* Includes -------------------------------------------------*/

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <pthread_fifo.h>
#include <unistd.h>

/* Private defines ------------------------------------------*/
#define QUEUE_LEN	5

void *producer(void *arg)
{
	int status = 0;
	uint8_t nbr = 0;
	pthread_fifo_t *queue = NULL;
	int sleep_time = 1;

	queue = (pthread_fifo_t *) arg;

	while (1) {
		printf("[Producer] Sending: %u\n", nbr);

		status = pthread_fifo_enqueue(queue, &nbr);
		if (PQUEUE_OK != status) {
			fprintf(stderr, "[Producer] Failed to send to queue\n");
		}

		nbr++;

		sleep_time = (rand() % 5) + 1; // Generate a random sleep time between 1 and 5 seconds

		sleep(sleep_time);
	}
}

void *consumer(void *arg)
{
	int status = 0;
	uint8_t nbr;
	pthread_fifo_t *queue = NULL;
	struct timespec abstimeout = {4, 0}; // Set a timeout of 4 seconds for the dequeue operation

	queue = (pthread_fifo_t *) arg;

	while (1) {
		status = pthread_fifo_dequeue(queue, &nbr, &abstimeout);
		if (PQUEUE_ERR_TIMEOUT == status) {
			fprintf(stderr, "[Consumer] Timeout while waiting for item from queue\n");
		} else if (PQUEUE_OK != status) {
			fprintf(stderr, "[Consumer] Failed to receive from queue\n");
		} else {
			printf("[Consumer] Received: %u\n", nbr);
		}
	}
}

int main(void)
{
	int status = 0;

	pthread_t producer_thread;
	pthread_t consumer_thread;
	pthread_attr_t thread_attr;

	pthread_fifo_t queue;

	status = pthread_attr_init(&thread_attr);
	if (0 != status) {
		fprintf(stderr, "Failed to init thread attributes\n");
		goto out;
	}

	status = pthread_attr_setdetachstate(&thread_attr, PTHREAD_CREATE_JOINABLE);
	if (0 != status) {
		fprintf(stderr, "Failed to set thread detach state attributes\n");
		goto out;
	}

	status = pthread_fifo_create(&queue, QUEUE_LEN, sizeof(uint8_t));
	if (PQUEUE_OK != status) {
		fprintf(stderr, "Failed to create queue\n");
		goto out;
	}

	status = pthread_create(&producer_thread, &thread_attr, producer, (void *) &queue);
	if (0 != status) {
		fprintf(stderr, "Failed to create producer thread\n");
		goto out;
	}

	status = pthread_create(&consumer_thread, &thread_attr, consumer, (void *) &queue);
	if (0 != status) {
		fprintf(stderr, "Failed to create consumer thread\n");
		goto out;
	}

	pthread_join(producer_thread, NULL);
	pthread_join(consumer_thread, NULL);

out:
	status = pthread_fifo_destroy(&queue);
	if (PQUEUE_OK != status) {
		fprintf(stderr, "Failed to free queue\n");
	}

	status = pthread_attr_destroy(&thread_attr);
	if (0 != status) {
		fprintf(stderr, "Failed to destroy thread attributes\n");
	}

	return status;
}
