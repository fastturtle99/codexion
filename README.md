_This project has been created as part of the 42 curriculum by anasufi._

# Codexion

## Description

Codexion is a multithreaded C simulation in which programmers (coders) share a limited number of USB dongles.

Each coder needs two neighboring dongles to compile quantum code. After compiling, the coder releases both dongles, debugs, refactors, and attempts to compile again.

The challenge is to coordinate access to shared resources while preventing deadlocks, avoiding starvation, and detecting burnout.

The project implements two scheduling policies:

- **FIFO (First In, First Out):** Gives priority to requests in arrival order.
- **EDF (Earliest Deadline First):** Gives priority to requests with the earliest burnout deadline.

A custom min-heap priority queue manages requests according to the selected scheduling policy.

## Instructions

### Compilation

From the repository root:

```bash
make
```

The executable is created as `codexion`.

### Execution

```bash
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

Example:

```bash
./codexion 5 800 200 200 100 3 50 edf
```

All time values are expressed in milliseconds. The scheduler must be either `fifo` or `edf`.

The simulation finishes when every coder completes the required number of compilations or when a coder burns out.

### Makefile commands

- `make` — Compile the project.
- `make clean` — Remove object files.
- `make fclean` — Remove object files and executable.
- `make re` — Rebuild the project.

## Blocking cases handled

**Deadlock prevention**

The scheduler grants both required dongles together using coordinator-managed reservations. Coders then lock their dongle mutexes in a consistent index order and release them after compilation.

This addresses circular waiting, one of Coffman's four necessary conditions for deadlock, and avoids partially reserving resources while waiting for the second dongle.

**Starvation prevention**

The scheduler uses FIFO or EDF priorities to arbitrate competing requests. EDF considers each coder's burnout deadline when selecting eligible requests.

The implementation also protects higher-priority requests waiting for dongle cooldown when both required dongles are unoccupied. These mechanisms aim to reduce starvation, although a universal liveness guarantee has not been formally established.

**Dongle cooldown**

After compilation, both dongles are released and receive a cooldown timestamp. The scheduler cannot grant them again until their cooldown has expired.

**Precise burnout detection**

A separate monitor thread repeatedly checks coder deadlines. If a coder exceeds its burnout interval, the monitor stops the simulation and logs the burnout event.

**Log serialization**

State messages are printed while holding the coordinator mutex. This prevents different threads from interleaving output and suppresses further activity messages after shutdown.

**Single-coder case**

When there is only one coder, only one dongle exists. The coder can acquire it but cannot compile without a second dongle, so burnout eventually occurs.

## Thread synchronization mechanisms

Codexion uses POSIX threads and synchronization primitives.

**pthread_create and pthread_join**

Each coder runs in its own thread. A separate monitor thread checks burnout and completion conditions. Threads are joined before simulation resources are destroyed.

**pthread_mutex_t**

Each dongle has its own mutex to protect exclusive ownership during compilation.

The coordinator has an additional mutex protecting shared scheduling state, including:

- The waiting request heap.
- Dongle reservation flags and cooldown timestamps.
- Coder compilation counters and deadlines.
- The simulation stop flag.
- Serialized logging.

**pthread_cond_t**

A condition variable notifies waiting coders when reservations change or the simulation stops.

Coders can use `pthread_cond_timedwait()` to temporarily release the coordinator mutex while waiting and reacquire it before checking shared state again.

**Race-condition prevention**

The monitor and coder threads synchronize access to compilation progress using the coordinator mutex. Scheduler operations also use the same mutex when inserting, selecting, or removing requests from the heap.

## Resources

Reference documentation relevant to this project:

- [What is Posix? - David Feynman](https://www.youtube.com/watch?v=vW88MBRACNk)
- [What is a mutex in C? (pthread_mutex) - CodeVault](https://www.youtube.com/watch?v=oq29KUy29iQ)
- [The dining Philosophers in C - Oceano](https://www.youtube.com/watch?v=zOpzGHwJ3MU)
- [POSIX threads — Linux manual pages](https://man7.org/linux/man-pages/man7/pthreads.7.html)
- [pthread_mutex_lock — POSIX documentation](https://man7.org/linux/man-pages/man3/pthread_mutex_lock.3p.html)
- [pthread_cond_wait — POSIX documentation](https://man7.org/linux/man-pages/man3/pthread_cond_wait.3p.html)
- Codexion project subject provided by 42.

**AI usage**

ChatGPT was used as a learning and development assistant to explain POSIX threads, mutexes, condition variables, scheduling algorithms, and priority queues.

It also assisted with reviewing implementation ideas, identifying potential synchronization issues, suggesting code modifications, and designing test cases for FIFO, EDF, burnout, memory safety, and thread safety and also assisted with structuring, writing, and proofreading the README documentation.

## Testing and Evaluation

All commands should be executed from the repository root (`Codexion/`).

### 1. Clean compilation and Makefile

```bash
make fclean && make
make
```

The second `make` should not rebuild or relink the executable.

### 2. Basic functionality

**Single coder — expected burnout:**

```bash
timeout 5s ./codexion 1 800 200 200 100 3 50 fifo
echo $?
```

Expected: One dongle acquisition, burnout around 800 ms, exit code `1`.

**Two coders — FIFO:**

```bash
timeout 8s ./codexion 2 5000 200 100 100 2 50 fifo
echo $?
```

**Two coders — EDF:**

```bash
timeout 8s ./codexion 2 5000 200 100 100 2 50 edf
echo $?
```

Expected: Four compilations and exit code `0` for each two-coder test.

### 3. EDF stress testing

Five coders compete for dongles. Each must complete three compilations.

**Test A — Single execution**

```bash
timeout 15s ./codexion 5 10000 200 100 100 3 50 edf
echo $?
```

Expected: 15 compilations, no burnout, exit code `0`.

**Test B — 15 repetitions**

```bash
for i in {1..15}; do
    timeout 15s ./codexion 5 10000 200 100 100 3 50 edf \
        > /tmp/codexion_edf.log
    result=$?
    compiles=$(grep -c 'is compiling$' /tmp/codexion_edf.log)
    burnouts=$(grep -c 'burned out$' /tmp/codexion_edf.log)

    if [ "$result" -eq 0 ] && [ "$compiles" -eq 15 ] \
        && [ "$burnouts" -eq 0 ]; then
        echo "Test $i: PASS"
    else
        echo "Test $i: FAIL (exit=$result, compiles=$compiles)"
        cat /tmp/codexion_edf.log
        break
    fi
done
```

Expected: 15 successful runs.

### 4. Forced burnout testing

The burnout interval is 100 ms, while compilation takes 300 ms.

**Test A — Single execution**

```bash
timeout 5s ./codexion 5 100 300 200 100 3 50 edf
echo $?
```

Expected: Exactly one burnout message around 100 ms, exit code `1`.

**Test B — 15 repetitions**

```bash
for i in {1..15}; do
    timeout 5s ./codexion 5 100 300 200 100 3 50 edf \
        > /tmp/codexion_burnout.log
    result=$?
    burnouts=$(grep -c 'burned out$' /tmp/codexion_burnout.log)

    if [ "$result" -eq 1 ] && [ "$burnouts" -eq 1 ]; then
        echo "Test $i: PASS"
    else
        echo "Test $i: FAIL (exit=$result, burnouts=$burnouts)"
        cat /tmp/codexion_burnout.log
        break
    fi
done
```

Expected: 15 successful forced-burnout runs, without hanging.

Exit code `124` indicates that `timeout` terminated the program.

### 5. Tight-deadline EDF test

A more demanding scheduling test with five coders and a 3,500 ms burnout limit.

```bash
timeout 15s ./codexion 5 3500 1000 100 100 3 50 edf
echo $?
```

This diagnostic test examines EDF priority decisions and starvation under sustained contention. Results may depend on scheduling timing.

### 6. Invalid argument testing

```bash
./codexion 0 800 200 200 100 3 50 fifo
./codexion -2 800 200 200 100 3 50 fifo
./codexion abc 800 200 200 100 3 50 fifo
./codexion 999999999999999999 800 200 200 100 3 50 fifo
./codexion 2 800 200 200 100 3 50 random
./codexion 2 800 200 200 100 3 50
./codexion 2 800 200 200 100 3 50 fifo extra
```

Expected: All commands reject invalid input and exit with a nonzero status.

### 7. Memory testing — Valgrind Memcheck

```bash
timeout 30s valgrind \
    --leak-check=full \
    --show-leak-kinds=all \
    --error-exitcode=42 \
    ./codexion 2 60000 100 50 50 2 0 fifo
echo $?
```

Expected: No reported memory errors or memory leaks, exit code `0`.

### 8. Thread-safety testing — Valgrind Helgrind

```bash
timeout 30s valgrind \
    --tool=helgrind \
    --error-exitcode=42 \
    ./codexion 5 60000 100 50 50 2 0 edf
echo $?
```

Expected: Zero unsuppressed thread errors, exit code `0`.

Helgrind can identify data races and some synchronization errors, but successful tests do not prove complete race freedom.

### Test scheduler priority

This test verifies that FIFO prioritizes arrival order, while EDF prioritizes the earliest deadline.

```bash
cat > /tmp/codexion_priority_test.c <<'EOF'
#include "codexion.h"
#include <stdio.h>

int main(void)
{
    t_request a = {0};
    t_request b = {0};

    a.coder_id = 1;
    a.arrival_order = 1;
    a.deadline = 5000;

    b.coder_id = 2;
    b.arrival_order = 2;
    b.deadline = 3000;

    printf("FIFO: Coder %d has priority\n",
        request_before(a, b, SCHEDULER_FIFO) ? 1 : 2);
    printf("EDF:  Coder %d has priority\n",
        request_before(a, b, SCHEDULER_EDF) ? 1 : 2);
    return (0);
}
EOF

cc -Wall -Wextra -Werror -pthread -I coders \
    /tmp/codexion_priority_test.c coders/scheduler.c \
    -o /tmp/codexion_priority_test

/tmp/codexion_priority_test
```

**Expected output:**

```text
FIFO: Coder 1 has priority
EDF:  Coder 2 has priority
```

This test verifies the priority comparison functions independently. It does not prove that the complete scheduler always grants dongles according to those priorities under contention.
