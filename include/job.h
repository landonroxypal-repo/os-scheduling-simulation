#ifndef JOB
#define JOB

#define NUM_PHASES 10

enum JobPhase {
    CPU,
    IO,
};

typedef struct Job {
    int id;
    int current_phase;
    int is_completed;
    int phase_and_duration[2][NUM_PHASES]; // Array 0 is the phase type where 0 = CPU and 1 = IO, Array 1 is the duration of the given phase
} Job;

#endif