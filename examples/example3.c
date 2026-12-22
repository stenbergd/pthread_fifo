/**
 * @brief	pthread_fifo Example 3
 * 			Example of a producer and consumer using the pthread_fifo queue exchanging data of type uint8_t
 */

/* Includes -------------------------------------------------*/

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <pthread_fifo.h>
#include <unistd.h>

/* Private defines ------------------------------------------*/
#define QUEUE_LEN	5

/* Private types --------------------------------------------*/
typedef struct my_struct
{
	int my_int;
	float my_float;
	char my_string[16];
} my_struct_t;

void *producer(void *arg)
{
	int status = 0;
	my_struct_t the_struct = {0, 0.0f, ""};
	pthread_fifo_t *queue = NULL;

	queue = (pthread_fifo_t *) arg;

	while (1) {
		snprintf(the_struct.my_string, sizeof(the_struct.my_string), "Hello %d", the_struct.my_int % 10);
		
		printf("[Producer] Sending:\n\tmy_int: %d\n\tmy_float: %.2f\n\tmy_string: %s\n", the_struct.my_int, the_struct.my_float, the_struct.my_string);

		status = pthread_fifo_enqueue(queue, (const uint8_t *) &the_struct);
		if (PQUEUE_OK != status) {
			fprintf(stderr, "[Producer] Failed to send to queue\n");
		}

		the_struct.my_int++;
		the_struct.my_float += 0.1f;

		sleep(1);
	}
}

void *consumer(void *arg)
{
	int status = 0;
	my_struct_t the_struct = {0, 0.0f, ""};
	pthread_fifo_t *queue = NULL;

	queue = (pthread_fifo_t *) arg;

	while (1) {
		status = pthread_fifo_dequeue(queue, (uint8_t *) &the_struct, NULL);
		if (PQUEUE_OK != status) {
			fprintf(stderr, "[Consumer] Failed to receive from queue\n");
		} else {
			printf("[Consumer] Received:\n \tmy_int: %d\n \tmy_float: %.2f\n \tmy_string: %s\n", the_struct.my_int, the_struct.my_float, the_struct.my_string);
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

	status = pthread_fifo_create(&queue, QUEUE_LEN, sizeof(my_struct_t));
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
