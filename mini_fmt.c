#include <stdarg.h>
#include <stddef.h>

static void put(char *out, unsigned cap, unsigned *n, char c)
{
    if (*n + 1 < cap) {
        out[*n] = c;
    }
    (*n)++;
}

static void num(char *out, unsigned cap, unsigned *n, unsigned long long v, int base, int upper)
{
    char tmp[24];
    int k = 0;
    const char *digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    if (!v) {
        put(out, cap, n, '0');
        return;
    }
    while (v && k < 24) {
        tmp[k++] = digits[v % (unsigned)base];
        v /= (unsigned)base;
    }
    while (k) {
        put(out, cap, n, tmp[--k]);
    }
}

int md_vformat(char *out, unsigned cap, const char *fmt, va_list ap)
{
    unsigned n = 0;
    const char *p = fmt;
    while (*p) {
        if (*p != '%') {
            put(out, cap, &n, *p++);
            continue;
        }
        p++;
        if (!*p) {
            break;
        }
        if (*p == '%') {
            put(out, cap, &n, '%');
            p++;
        } else if (*p == 's') {
            const char *s = va_arg(ap, const char *);
            if (!s) {
                s = "(null)";
            }
            while (*s) {
                put(out, cap, &n, *s++);
            }
            p++;
        } else if (*p == 'd' || *p == 'i') {
            int v = va_arg(ap, int);
            if (v < 0) {
                put(out, cap, &n, '-');
                num(out, cap, &n, (unsigned long long)(-(long long)v), 10, 0);
            } else {
                num(out, cap, &n, (unsigned long long)v, 10, 0);
            }
            p++;
        } else if (*p == 'u') {
            num(out, cap, &n, (unsigned long long)va_arg(ap, unsigned int), 10, 0);
            p++;
        } else if (*p == 'x') {
            num(out, cap, &n, (unsigned long long)va_arg(ap, unsigned int), 16, 0);
            p++;
        } else if (*p == 'X') {
            num(out, cap, &n, (unsigned long long)va_arg(ap, unsigned int), 16, 1);
            p++;
        } else {
            put(out, cap, &n, *p++);
        }
    }
    if (cap) {
        out[n < cap - 1 ? n : cap - 1] = 0;
    }
    return (int)n;
}

int md_format(char *out, unsigned cap, const char *fmt, ...)
{
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = md_vformat(out, cap, fmt, ap);
    va_end(ap);
    return n;
}
