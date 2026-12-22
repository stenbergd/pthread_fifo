# pthread_fifo

Simple FIFO queue implementation based on POSIX semaphore `sem_t` and mutex `pthread_mutex_t`.

## Examples

The project contains the following examples:

* Example 1: Simple producer and consumer pthreads exchanging integer data values
* Example 2: Demonstrates timeout waiting on the consumer side
* Example 3: Sends a struct including members with different data types
* Example 4: Demonstrates multiple producer and consumer threads sharing a pqueue

## Getting Started

### Prerequisites

In Linux, the following tools are needed:

* GCC
* Make
* AR

If on Ubuntu or equivalent Linux distribution, everything you need is provided by the `build-essential` package which can be installed by running the following command.

`sudo apt install build-essential`

### Build Library

Navigating to the project directory, run the following `make` command to build the library static archive file.

`make all`

### Build Examples

Navigating to the project directory, run the following `make` command to build the example program. This also rebuilds the library static archive file to which the programs are linked.

`make examples`

### Run Examples

Navigating to the project directory, simply execute the built binary from the command line.

For example: `./build/example1`