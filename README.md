# pthread_fifo
Simple FIFO queue implementation based on pthread and semaphore.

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

`./build/example1`