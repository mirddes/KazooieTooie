// Runs a function and comes back even if it reads or writes where there is no
// memory, or divides by zero. It can't help with a loop that never ends.
#ifdef _WIN32
#include <stdio.h>
#include <windows.h>
#else
#include <execinfo.h>
#include <setjmp.h>
#include <signal.h>
#include <string.h>
#endif

static int s_depth;

#ifdef _WIN32

// Where it went wrong goes in the log. The program's .map file says what is there.
static int is_ours(EXCEPTION_POINTERS *what) {
    EXCEPTION_RECORD *record = what->ExceptionRecord;
    DWORD code = record->ExceptionCode;
    if (code != EXCEPTION_ACCESS_VIOLATION && code != EXCEPTION_INT_DIVIDE_BY_ZERO) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    fprintf(stderr, "[enemies] fault 0x%lX at program + 0x%llX, memory 0x%llX\n",
            (unsigned long)code,
            (unsigned long long)((char *)record->ExceptionAddress -
                                 (char *)GetModuleHandleW(NULL)),
            record->NumberParameters > 1
                ? (unsigned long long)record->ExceptionInformation[1]
                : 0ULL);
    return EXCEPTION_EXECUTE_HANDLER;
}

int kz_try(void (*work)(void *), void *with) {
    int depth = s_depth;
    if (depth != 0) { // the outermost one catches it
        work(with);
        return 1;
    }
    s_depth = 1;
    __try {
        work(with);
    } __except (is_ours(GetExceptionInformation())) {
        s_depth = 0;
        return 0;
    }
    s_depth = 0;
    return 1;
}

#else

static __thread sigjmp_buf *s_back;
static struct sigaction s_before[3];
static const int s_signals[3] = {SIGSEGV, SIGBUS, SIGFPE};

static void caught(int number, siginfo_t *info, void *context) {
    void *calls[24];
    int i;
    if (s_back != NULL) {
        backtrace_symbols_fd(calls, backtrace(calls, 24), 2);
        siglongjmp(*s_back, 1);
    }
    for (i = 0; i < 3; i++) {
        if (s_signals[i] == number) sigaction(number, &s_before[i], NULL);
    }
}

int kz_try(void (*work)(void *), void *with) {
    static int ready;
    sigjmp_buf here;
    int i;

    if (s_depth != 0) {
        work(with);
        return 1;
    }
    if (!ready) {
        struct sigaction action;
        memset(&action, 0, sizeof(action));
        action.sa_sigaction = caught;
        action.sa_flags = SA_SIGINFO;
        for (i = 0; i < 3; i++) sigaction(s_signals[i], &action, &s_before[i]);
        ready = 1;
    }
    if (sigsetjmp(here, 1) != 0) {
        s_back = NULL;
        s_depth = 0;
        return 0;
    }
    s_back = &here;
    s_depth = 1;
    work(with);
    s_depth = 0;
    s_back = NULL;
    return 1;
}

#endif
