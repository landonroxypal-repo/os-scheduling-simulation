# OS Scheduling Simulation

A multithreaded simulation of operating system job scheduling, written in C with POSIX threads. Jobs move between CPU and I/O worker threads through shared, mutex-protected queues.

## How it works

Each job has 10 phases, each randomly CPU or I/O (the first is always CPU) and lasting 1–1000 ms. Work is simulated by sleeping.

| Threads | Count | Role |
| --- | --- | --- |
| Submitter | 4 | Each creates 10 jobs, one every 2–3 seconds, then frees them once finished |
| CPU | 8 | Run CPU phases from the ready queue |
| I/O | 4 | Run I/O phases from the I/O queue |

After each phase, a job goes to the ready queue, the I/O queue, or, if it has no phases left, the finished queue. The program exits once all 40 jobs are freed.

Queues are first-in, first-out circular buffers holding up to 99 jobs.

## Getting started

You'll need GCC or Clang, `make`, and pthreads. On Windows, use a Unix-like shell such as MSYS2, since the Makefile relies on tools like `mkdir -p` and `rm`.

| Command | Description |
| --- | --- |
| `make` | Build the simulation into `bin/` |
| `make run` | Build and run the simulation |
| `make redirect` | Build and run, saving the log to `output.txt` |
| `make test` | Build and run the queue unit tests |
| `make clean` | Remove `bin/` and `obj/` |

Event order varies between runs. See `output.txt` for a sample log.

## Project structure

- `src/main.c`: thread logic and simulation setup
- `src/job_queue.c`: thread-safe queue
- `include/`: job and queue definitions, plus test macros
- `tests/`: queue unit tests

To change the thread counts, jobs per submitter, or maximum phase length, edit the constants at the top of `src/main.c`.

## License

[MIT](LICENSE)
