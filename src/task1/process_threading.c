#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/wait.h>
#endif

typedef struct {
    int balance;
    pthread_mutex_t mutex;
} shared_account_t;

typedef struct {
    const char *name;
    const int *transactions;
    size_t transaction_count;
    shared_account_t *account;
    sem_t *worker_limit;
} worker_args_t;

typedef struct {
    const char *pid;
    int burst_time;
    int remaining_time;
    int waiting_time;
    int turnaround_time;
} pcb_t;

typedef struct {
    const char *name;
    int rank;
    pthread_mutex_t mutex;
} ranked_lock_t;

static void *transaction_worker(void *arg) {
    worker_args_t *args = (worker_args_t *)arg;
    for (size_t i = 0; i < args->transaction_count; i++) {
        sem_wait(args->worker_limit);
        pthread_mutex_lock(&args->account->mutex);

        int before = args->account->balance;
        int amount = args->transactions[i];
        args->account->balance = before + amount;
        printf("%s applied %+d: %d -> %d\n", args->name, amount, before, args->account->balance);

        pthread_mutex_unlock(&args->account->mutex);
        sem_post(args->worker_limit);
    }
    return NULL;
}

static void demonstrate_process_creation(void) {
    printf("Process creation demo\n");
#ifdef _WIN32
    char exe_path[MAX_PATH];
    char command[MAX_PATH + 32];
    STARTUPINFOA startup;
    PROCESS_INFORMATION process;

    GetModuleFileNameA(NULL, exe_path, sizeof(exe_path));
    snprintf(command, sizeof(command), "\"%s\" --child-process", exe_path);
    ZeroMemory(&startup, sizeof(startup));
    ZeroMemory(&process, sizeof(process));
    startup.cb = sizeof(startup);
    if (!CreateProcessA(NULL, command, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &process)) {
        fprintf(stderr, "CreateProcess failed: %lu\n", GetLastError());
        exit(EXIT_FAILURE);
    }
    WaitForSingleObject(process.hProcess, INFINITE);
    DWORD exit_code = 0;
    GetExitCodeProcess(process.hProcess, &exit_code);
    printf("parent process: windows_child_pid=%lu child_exit=%lu\n\n", process.dwProcessId, exit_code);
    CloseHandle(process.hProcess);
    CloseHandle(process.hThread);
#else
    pid_t child = fork();
    if (child < 0) {
        perror("fork");
        exit(EXIT_FAILURE);
    }
    if (child == 0) {
        printf("child process created: pid=%ld parent=%ld\n", (long)getpid(), (long)getppid());
        _exit(EXIT_SUCCESS);
    }
    int status = 0;
    waitpid(child, &status, 0);
    printf("parent process: pid=%ld child_exit=%d\n\n", (long)getpid(), WEXITSTATUS(status));
#endif
}

static void demonstrate_threads(void) {
    printf("Thread synchronization demo\n");
    shared_account_t account = {.balance = 1000, .mutex = PTHREAD_MUTEX_INITIALIZER};
    sem_t worker_limit;
    sem_init(&worker_limit, 0, 2);

    const int deposits[] = {50, 75, 25, 100};
    const int withdrawals[] = {-30, -60, -40, -20};
    const int adjustments[] = {10, -5, 15, -10};

    worker_args_t args[] = {
        {"deposit-thread", deposits, 4, &account, &worker_limit},
        {"withdraw-thread", withdrawals, 4, &account, &worker_limit},
        {"audit-adjust-thread", adjustments, 4, &account, &worker_limit},
    };

    pthread_t threads[3];
    for (size_t i = 0; i < 3; i++) {
        pthread_create(&threads[i], NULL, transaction_worker, &args[i]);
    }
    for (size_t i = 0; i < 3; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("final synchronized balance=%d\n", account.balance);
    printf("expected balance=1110\n\n");
    sem_destroy(&worker_limit);
    pthread_mutex_destroy(&account.mutex);
}

static void round_robin_scheduler(pcb_t *processes, size_t count, int quantum) {
    printf("Round-robin scheduler demo, quantum=%d\n", quantum);
    int completed = 0;
    int time = 0;
    while (completed < (int)count) {
        for (size_t i = 0; i < count; i++) {
            if (processes[i].remaining_time <= 0) {
                continue;
            }
            int run_time = processes[i].remaining_time < quantum ? processes[i].remaining_time : quantum;
            int start = time;
            time += run_time;
            processes[i].remaining_time -= run_time;
            printf("%s executes %d -> %d\n", processes[i].pid, start, time);
            if (processes[i].remaining_time == 0) {
                completed++;
                processes[i].turnaround_time = time;
                processes[i].waiting_time = processes[i].turnaround_time - processes[i].burst_time;
            }
        }
    }

    double total_wait = 0.0;
    double total_turnaround = 0.0;
    for (size_t i = 0; i < count; i++) {
        total_wait += processes[i].waiting_time;
        total_turnaround += processes[i].turnaround_time;
        printf("%s waiting=%d turnaround=%d\n", processes[i].pid, processes[i].waiting_time, processes[i].turnaround_time);
    }
    printf("average waiting=%.2f\n", total_wait / (double)count);
    printf("average turnaround=%.2f\n\n", total_turnaround / (double)count);
}

static void lock_pair_in_rank_order(ranked_lock_t *first, ranked_lock_t *second, const char *worker) {
    ranked_lock_t *left = first->rank < second->rank ? first : second;
    ranked_lock_t *right = first->rank < second->rank ? second : first;

    pthread_mutex_lock(&left->mutex);
    printf("%s acquired %s\n", worker, left->name);
    pthread_mutex_lock(&right->mutex);
    printf("%s acquired %s\n", worker, right->name);
    printf("%s completed without circular wait\n", worker);
    pthread_mutex_unlock(&right->mutex);
    pthread_mutex_unlock(&left->mutex);
}

typedef struct {
    ranked_lock_t *first;
    ranked_lock_t *second;
    const char *name;
} deadlock_args_t;

static void *deadlock_safe_worker(void *arg) {
    deadlock_args_t *args = (deadlock_args_t *)arg;
    lock_pair_in_rank_order(args->first, args->second, args->name);
    return NULL;
}

static void demonstrate_deadlock_prevention(void) {
    printf("Deadlock prevention demo\n");
    ranked_lock_t resource_a = {"resource-A", 1, PTHREAD_MUTEX_INITIALIZER};
    ranked_lock_t resource_b = {"resource-B", 2, PTHREAD_MUTEX_INITIALIZER};
    deadlock_args_t first = {&resource_a, &resource_b, "worker-1"};
    deadlock_args_t second = {&resource_b, &resource_a, "worker-2"};
    pthread_t threads[2];

    pthread_create(&threads[0], NULL, deadlock_safe_worker, &first);
    pthread_create(&threads[1], NULL, deadlock_safe_worker, &second);
    pthread_join(threads[0], NULL);
    pthread_join(threads[1], NULL);
    printf("deadlock_prevented=true\n");
}

int main(int argc, char **argv) {
    if (argc > 1 && strcmp(argv[1], "--child-process") == 0) {
#ifdef _WIN32
        printf("child process created with CreateProcess: pid=%lu\n", GetCurrentProcessId());
#else
        printf("child process created: pid=%ld parent=%ld\n", (long)getpid(), (long)getppid());
#endif
        return EXIT_SUCCESS;
    }
    demonstrate_process_creation();
    demonstrate_threads();

    pcb_t processes[] = {
        {"P1", 8, 8, 0, 0},
        {"P2", 4, 4, 0, 0},
        {"P3", 9, 9, 0, 0},
        {"P4", 5, 5, 0, 0},
    };
    round_robin_scheduler(processes, sizeof(processes) / sizeof(processes[0]), 3);
    demonstrate_deadlock_prevention();
    return EXIT_SUCCESS;
}
