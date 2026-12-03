#include <sys/stat.h>

void _exit(int status)
{
    (void)status;
    for (;;) {
    }
}

int _fstat(int file, struct stat *st)
{
    (void)file;
    if (st) {
        st->st_mode = 0;
    }
    return -1;
}

int _isatty(int file)
{
    (void)file;
    return 0;
}

int _kill(int pid, int sig)
{
    (void)pid;
    (void)sig;
    return -1;
}

int _getpid(void)
{
    return 1;
}

int _close(int file)
{
    (void)file;
    return -1;
}

int _lseek(int file, int offset, int whence)
{
    (void)file;
    (void)offset;
    (void)whence;
    return -1;
}

int _read(int file, char *ptr, int len)
{
    (void)file;
    (void)ptr;
    (void)len;
    return -1;
}

int _write(int file, const char *ptr, int len)
{
    (void)file;
    (void)ptr;
    (void)len;
    return -1;
}

int _open(const char *path, int flags, ...)
{
    (void)path;
    (void)flags;
    return -1;
}

char *_sbrk(unsigned int incr)
{
    (void)incr;
    return (char *)-1;
}
