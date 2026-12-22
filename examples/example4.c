/**
 * @brief	pthread_fifo Example 1
 * 			Example of a producer and consumer using the pthread_fifo queue exchanhing data of type uint8_t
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
typedef struct my_thread_struct
{
	unsigned int id;
	pthread_fifo_t *queue;
} my_thread_struct_t;

typedef struct my_msg_struct
{
	unsigned int producer_id;
	uint8_t nbr;
} my_msg_struct_t;

void *producer(void *arg)
{
	int status = 0;
	unsigned int id = 0;
	pthread_fifo_t *queue = NULL;
	my_thread_struct_t *data = NULL;
	my_msg_struct_t msg = {0, 0};

	data = (my_thread_struct_t *) arg;
	id = data->id;
	queue = data->queue;

	msg.producer_id = id;

	while (1) {
		printf("[Producer %d] Sending: %u\n", id, msg.nbr);

		status = pthread_fifo_enqueue(queue, (const uint8_t *) &msg);
		if (PQUEUE_OK != status) {
			fprintf(stderr, "[Producer %d] Failed to send to queue\n", id);
		}

		msg.nbr++;

		sleep(1);
	}
}

void *consumer(void *arg)
{
	int status = 0;
	unsigned int id = 0;
	pthread_fifo_t *queue = NULL;
	my_thread_struct_t *data = NULL;
	my_msg_struct_t msg = {0, 0};

	data = (my_thread_struct_t *) arg;
	id = data->id;
	queue = data->queue;

	while (1) {
		status = pthread_fifo_dequeue(queue, (uint8_t *) &msg, NULL);
		if (PQUEUE_OK != status) {
			fprintf(stderr, "[Consumer %d] Failed to receive from queue\n", id);
		} else {
			printf("[Consumer %d] Received: %u from Producer %u\n", id, msg.nbr, msg.producer_id);
		}
	}
}

int main(void)
{
	int status = 0;

	pthread_t producer_thread_1;
	pthread_t producer_thread_2;
	pthread_t producer_thread_3;
	pthread_t consumer_thread_1;
	pthread_t consumer_thread_2;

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

	status = pthread_fifo_create(&queue, QUEUE_LEN, sizeof(my_msg_struct_t));
	if (PQUEUE_OK != status) {
		fprintf(stderr, "Failed to create queue\n");
		goto out;
	}

	my_thread_struct_t producer_data_1 = {1, &queue};
	status = pthread_create(&producer_thread_1, &thread_attr, producer, (void *) &producer_data_1);
	if (0 != status) {
		fprintf(stderr, "Failed to create producer thread 1\n");
		goto out;
	}

	my_thread_struct_t producer_data_2 = {2, &queue};
	status = pthread_create(&producer_thread_2, &thread_attr, producer, (void *) &producer_data_2);
	if (0 != status) {
		fprintf(stderr, "Failed to create producer thread 2\n");
		goto out;
	}

	my_thread_struct_t producer_data_3 = {3, &queue};
	status = pthread_create(&producer_thread_3, &thread_attr, producer, (void *) &producer_data_3);
	if (0 != status) {
		fprintf(stderr, "Failed to create producer thread 3\n");
		goto out;
	}

	my_thread_struct_t consumer_data_1 = {1, &queue};
	status = pthread_create(&consumer_thread_1, &thread_attr, consumer, (void *) &consumer_data_1);
	if (0 != status) {
		fprintf(stderr, "Failed to create consumer thread 1\n");
		goto out;
	}

	my_thread_struct_t consumer_data_2 = {2, &queue};
	status = pthread_create(&consumer_thread_2, &thread_attr, consumer, (void *) &consumer_data_2);
	if (0 != status) {
		fprintf(stderr, "Failed to create consumer thread 2\n");
		goto out;
	}

	pthread_join(producer_thread_1, NULL);
	pthread_join(producer_thread_2, NULL);
	pthread_join(producer_thread_3, NULL);
	pthread_join(consumer_thread_1, NULL);
	pthread_join(consumer_thread_2, NULL);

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
