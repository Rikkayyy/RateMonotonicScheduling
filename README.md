# Rate Monotonic Scheduling

A series of C++ programming assignments implementing the **Rate Monotonic Scheduling (RMS)** algorithm, progressively adding concurrency, networking, and synchronization concepts.

## Overview

Each assignment simulates RMS for one or more CPUs. Each CPU receives a set of periodic tasks defined by a name, Worst Case Execution Time (WCET), and period. The scheduler assigns priorities by period length — shorter period = higher priority — and produces a scheduling diagram over the hyperperiod.

Schedulability is determined using the RM utilization bound:

```
U ≤ n * (2^(1/n) - 1)
```

where `n` is the number of tasks and `U` is the total CPU utilization.

---

## Assignments

### PA1 — Multithreaded RMS Simulator

Each line of input represents one CPU's task set. The program spawns one POSIX thread per CPU to compute utilization, hyperperiod, schedulability, and the scheduling diagram concurrently.

**Build:**
```bash
g++ -o main main.cpp -lpthread
```

**Run:**
```bash
./main < input.txt
```

**Input format** (one CPU per line, tasks space-separated):
```
T1 1 4 T2 2 6 T3 3 12
T1 2 3 T2 3 5
```

**Sample output:**
```
CPU 1
Task scheduling information: T1 (WCET: 1, Period: 4), T2 (WCET: 2, Period: 6), T3 (WCET: 3, Period: 12)
Task set utilization: 0.92
Hyperperiod: 12
Rate Monotonic Algorithm execution for CPU1:
Scheduling Diagram for CPU 1: T1(1), T2(2), T3(3), T1(1), T2(2), Idle(3)
```

---

### PA2 — Client-Server RMS

Offloads scheduling computation to a remote server over TCP. The client reads task sets from stdin, spawns one thread per CPU, and each thread sends its task data to the server. The server forks a child process per connection, runs the RMS algorithm, and returns the formatted result.

**Build:**
```bash
# Server
g++ -o server server.cpp -lpthread

# Client
g++ -o client client.cpp -lpthread
```

**Run:**
```bash
# Start the server on a port
./server <port>

# Run the client pointing at the server
./client <hostname> <port> < input.txt
```

**Input format:** Same as PA1.

---

### PA3 — Synchronized Output with Mutex & Condition Variables

Extends the multithreaded approach with POSIX mutex and condition variables to guarantee that CPU results are printed **in order** (CPU 1 before CPU 2, etc.), regardless of which thread finishes first.

**Build:**
```bash
g++ -o main main.cpp -lpthread
```

**Run:**
```bash
./main < input.txt
```

**Input format:** Same as PA1.

---

## Concepts Covered

- Rate Monotonic Scheduling algorithm
- POSIX threads (`pthread_create`, `pthread_join`)
- TCP client-server communication with sockets
- Process forking (`fork`) for concurrent server connections
- Mutex locks and condition variables for ordered output

## Requirements

- C++11 or later
- POSIX-compliant system (Linux/macOS)
- `g++` with `-lpthread`
