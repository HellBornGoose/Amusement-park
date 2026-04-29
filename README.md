# Amusement Park Simulation

## Project Overview
This project is a concurrent programming implementation in C that simulates the operation of an amusement park ride (like a Roller Coaster). It focuses on the synchronization of multiple independent processes representing a car generator, individual cars, and visitors.

The simulation ensures that:
- Visitors wait in a queue to board.
- Cars arrive at the station and wait for visitors.
- Boarding and unboarding processes are strictly synchronized using POSIX semaphores.
- Shared memory is used for communication between forked processes.

## Features
- **Process-based Concurrency**: Uses `fork()` to create separate processes for cars and visitors.
- **Synchronization**: Implements POSIX semaphores (`sem_t`) to prevent race conditions and manage the flow of the ride.
- **Shared Memory**: Utilizes `mmap` for cross-process data sharing.
- **Parametric Control**: Custom wait times, number of cars, visitors, and car capacity via command-line arguments.

## Parameters
The program accepts 6 command-line arguments:
1. `V`: Number of cars (0 < V < 10)
2. `N`: Number of visitors (0 < N < 10000)
3. `K`: Capacity of a single car (4 <= K <= 40)
4. `TV`: Max time (ms) for a ride (0 <= TV <= 1000)
5. `TN`: Max time (ms) a visitor waits before joining the queue (0 <= TN <= 1000)
6. `O`: Max time (ms) between car arrivals at the station (0 < O <= 100)

## How to Run

### Compilation
Use `gcc` with the `-pthread` and `-lrt` flags:

```bash
gcc -std=gnu99 -Wall -Wextra -Werror -pedantic 2_proj.c -o proj2 -lpthread -lrt
```

### Execution

```bash
./proj2 2 10 4 100 100 20
```

The simulation output will be written to a file named `proj2.out`.

## Synchronization Logic
The project uses several semaphores to coordinate the "Car-Visitor" interaction:
- `print_mutex`: Ensures that the output file remains consistent and lines don't overlap.
- `can_start`: Signals a car that it can proceed to the boarding station.
- `start_board` & `board_finished`: Handle the visitor boarding handshake.
- `leave_ended`: Ensures the car waits until all passengers have safely unboarded.
- `station_mutex`: Protects the boarding station area so only one car loads at a time.

## Author
Illia Kuzmichov