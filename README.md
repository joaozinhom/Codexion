*This project has been created as part of the 42 curriculum by joamoren.*

# Codexion

## Description

Codexion is a concurrency simulator written in C using POSIX threads. It is a variation of the classic Dining Philosophers problem, set in a co-working hub: N coders sit in a circle around a shared Quantum Compiler, with one USB dongle on the table between each pair of coders (and exactly one dongle when n = 1).

Each coder loops through four phases: request two dongles, compile (holding both dongles for `time_to_compile` ms), debug (`time_to_debug` ms) and refactor (`time_to_refactor` ms), then immediately request the dongles again. A dongle that has just been released stays unavailable for `dongle_cooldown` ms. If a coder does not start a compile within `time_to_burnout` ms since the beginning of their last compile (or since the start of the simulation), they burn out and the simulation stops. If every coder completes at least `number_of_compiles_required` compiles, the simulation stops cleanly instead.

Access to dongles is arbitrated by a scheduling policy selected at runtime:

- `fifo`: requests are served in arrival order.
- `edf`: the request with the earliest burnout deadline (`last_compile_start + time_to_burnout`) wins, with a deterministic tie-breaker (arrival sequence) for equal deadlines.

## Instructions

Build at the repository root:

```
make
```

This produces the `codexion` binary. `make clean`, `make fclean` and `make re` are also available. The project compiles with `cc -Wall -Wextra -Werror -pthread` and has no dependencies beyond POSIX threads.

Usage:

```
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug \
    time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

All arguments are mandatory. Times are in milliseconds, `scheduler` must be exactly `fifo` or `edf`, and invalid input (non-integers, negative values, unknown scheduler) is rejected.

Example:

```
./codexion 4 3000 200 200 200 3 50 fifo
```

```
0 1 has taken a dongle
5 1 has taken a dongle
6 1 is compiling
207 1 is debugging
407 1 is refactoring
...
443 2 burned out
```

## Blocking cases handled

- **Deadlock prevention**: coder threads never take dongles themselves. A single scheduler thread locks both dongle mutexes atomically for one candidate request, so circular wait (Coffman's condition) cannot occur: no coder ever holds one dongle while waiting for the other. Only when both dongles are simultaneously free and past their cooldown are they granted, as one atomic operation.
- **Starvation / fair arbitration**: every request is enqueued in a custom binary heap ordered by the active policy. With `fifo`, arrival order is strict. With `edf`, the coder closest to their burnout deadline is served first, so distant-deadline coders yield to at-risk ones; the arrival sequence is the deterministic tie-breaker, making the policy fully reproducible.
- **Cooldown handling**: each dongle records a cooldown deadline timestamp at release. A grant is only issued when the current time is past both cooldown deadlines, so a dongle can never be reused before `dongle_cooldown` ms have elapsed.
- **Precise burnout detection**: a dedicated monitor thread (which never touches dongles) computes the nearest upcoming deadline across all coders and sleeps with `pthread_cond_timedwait` until exactly that instant. When the deadline passes, the burnout message is printed at the deadline timestamp, well within the required 10 ms window.
- **Log serialization**: all state-change messages go through a single `log_mutex`, so `printf` calls from different threads can never interleave on the same line.
- **Single-coder edge case**: with one coder there is only one dongle on the table, so a compile can never happen and the coder burns out exactly at `time_to_burnout`.

## Thread synchronization mechanisms

The program runs N coder threads, one scheduler thread and one monitor thread:

- **`pthread_mutex_t` per dongle**: guards the dongle's `in_use` flag and cooldown timestamp. The mutex is a state guard, not a possession token: only the scheduler thread mutates `in_use`, so no coder can duplicate a dongle.
- **Scheduler queue mutex + `pthread_cond_t`**: the request heap is protected by its own mutex. Coders push requests and signal the condition; the scheduler either grants immediately, waits for the nearest cooldown instant with `pthread_cond_timedwait`, or blocks in `pthread_cond_wait` until a new request or a dongle release is signalled.
- **Per-coder `pthread_cond_t`**: after enqueuing a request, a coder sleeps on its own condition variable. The scheduler flips `granted` under the coder's mutex and signals exactly that coder, so there are no spurious cross-wakeups.
- **Shared state mutex + `pthread_cond_t` (`state_changed`)**: every mutation of shared simulation state (compile counters, last compile start, started/stopped flags, burnout id) happens under this mutex and broadcasts the condition. The monitor thread reacts to these broadcasts, which is what lets it print a burnout at the exact deadline instead of polling on a fixed interval.
- **Start barrier**: all threads wait on `state_changed` until the main thread stamps `start_time_ms` and flips `started`, so every timeline shares the same t = 0 regardless of thread scheduling order.
- **Stop broadcast**: `simulation_signal_stop` wakes the scheduler and every coder, so threads parked on any condition variable exit promptly instead of sleeping through the end of the simulation.

Race condition example: the monitor reads `last_compile_start_ms` while coders rewrite it after every granted compile. Because both sides go through `state_mutex` and coders broadcast `state_changed` after writing, the monitor always re-evaluates deadlines on fresh data and can never observe a torn or stale value.

## Resources

- POSIX threads man pages: `pthread_create`, `pthread_join`, `pthread_mutex_*`, `pthread_cond_*`, `pthread_cond_timedwait`.
- *The Dining Philosophers Problem*, E. W. Dijkstra (the classic formulation this project varies).
- Modern Operating Systems, Andrew S. Tanenbaum (deadlock, Coffman conditions, monitors and condition variables).
- man pages for `gettimeofday` and `usleep` for the timing model allowed by the subject.

### AI usage

An LLM-based assistant (Hermes Agent) was used: (1) to write the initial full draft of this simulation, including the central scheduler + monitor architecture and the binary heap; (2) to perform the norminette compliance refactor (42 headers, function and file splitting, declaration alignment); and (3) to review the result against the subject's allowed-function and format rules. All generated code was reviewed, tested and is maintained by me, and I can explain and defend every part of it.
