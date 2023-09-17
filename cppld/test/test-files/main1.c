#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

int fl = FLT_RADIX;
int ch = CHAR_BIT;
bool b = false;

void* threadfunc(void* vargp) {
    int* arg = (int*) vargp;
    unsigned long idtest = (unsigned long) *arg;
    void* ptr = malloc(idtest);
    free(ptr);
    const char* str = "meow";
    char* str1 = "meow";
    char str2[5];
    memcpy(str2, str1, 5);
    double a = idtest;
    double b = atan(a);
    time_t sec = time(NULL);
}

int main(int argc, char* argv[]) {
    assert(argc == 2);
    int var = 'd';
    int al = isalnum(var);
    size_t count = atoi(argv[1]);
    const char* str = "meow";
    pthread_t threads[count];
    for (size_t i = 0; i < count; ++i) {
        pthread_t thread_id;
        int args = 5000;
        threads[i] = thread_id;
        errno = i;
        pthread_create(&threads[i], NULL, threadfunc, (void*) &args);
    }
    for (size_t i = 0; i < count; ++i) {
        pthread_join(threads[i], NULL);
    }
    return 0;
}