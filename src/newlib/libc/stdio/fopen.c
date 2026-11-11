/* SN ProDG's fopen.c: newlib 1.8.2 libc/stdio/findfp.c and fopen.c in one file, with a static
 * pool of 10 FILEs instead of malloc'd glue, and optional preset buffers (_sn_IO_buf).
 * snstd, _sn_sinit and _cleanup_r were reconstructed by the RE4 decomp (adonis-singh/re4,
 * src/game/fopen.c); the rest is Samurai Jack's build. __sfp and _fopen_r keep address names:
 * SN renamed some of findfp.c's functions, so their names aren't known. */
#include <_ansi.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include "local.h"

FILE _sn_iobf[10];
struct _glue _sn_stat_g;

/* SN Dave's buffer table: a buffer for each pool FILE (stdio.h) */
struct __sbuf _sn_IO_buf[10] = {{0}};
struct __sbuf *_sn_IO_buf_ptr = _sn_IO_buf;
int lbl_803BF3CC = 0; /* unreferenced */

/* Initialises one of the three standard FILEs (stdin/stdout/stderr) on the SN read/write/seek/close hooks. */
static void snstd(FILE *ptr, int flags, int file, struct _reent *data)
{
    ptr->_p = 0;
    ptr->_r = 0;
    ptr->_w = 0;
    ptr->_flags = flags;
    ptr->_file = file;
    ptr->_bf._base = 0;
    ptr->_lbfsize = 0;
    ptr->_cookie = ptr;
    ptr->_read = __sread;
    ptr->_write = __swrite;
    ptr->_seek = __sseek;
    ptr->_close = __sclose;
    ptr->_data = data;
}

/* First-use stdio init (CHECK_INIT): sets up stdin/stdout/stderr and the static 10-FILE pool glue. */
void _sn_sinit(struct _reent *s)
{
    /* make sure we clean up on exit */
    s->__cleanup = _cleanup_r; /* conservative */
    s->__sdidinit = 1;

    snstd(s->__sf + 0, __SRD, 0, s);
    snstd(s->__sf + 1, __SWR | __SLBF, 1, s);
    snstd(s->__sf + 2, __SWR | __SNBF, 2, s);

    s->__sglue._next = &_sn_stat_g;
    s->__sglue._niobs = 3;
    s->__sglue._iobs = s->__sf;
    _sn_stat_g._next = NULL;
    _sn_stat_g._niobs = 10;
    _sn_stat_g._iobs = _sn_iobf;
}

/* Find a free FILE: the pool is never extended, and a FILE gets its preset buffer if it has one. */
FILE *fn_801B7178(struct _reent *d)
{
    FILE *fp;
    int n;
    struct _glue *g;

    if (!d->__sdidinit)
        _sn_sinit(d);
    if (d->__sglue._next == NULL) {
        _sn_stat_g._next = NULL;
        _sn_stat_g._niobs = 10;
        _sn_stat_g._iobs = _sn_iobf;
        d->__sglue._next = &_sn_stat_g;
    }
    for (g = &d->__sglue;; g = g->_next) {
        for (fp = g->_iobs, n = g->_niobs; --n >= 0; fp++)
            if (fp->_flags == 0)
                goto found;
    }
    /* never reached (the loop has no exit), but its string is emitted */
    write(1, "\nfopen error:  **too many open streams**\n", 0x2b);
    return NULL;

found:
    fp->_flags = 1;
    fp->_w = 0;
    fp->_r = 0;
    if (_sn_IO_buf_ptr[9 - n]._size > 0 && _sn_IO_buf_ptr[9 - n]._base != NULL) {
        fp->_bf = _sn_IO_buf_ptr[9 - n];
        fp->_p = _sn_IO_buf_ptr[9 - n]._base;
        fp->_flags = 1 | __SMBF;
    } else {
        fp->_flags |= __SNBF;
        fp->_bf._base = fp->_p = fp->_nbuf;
        fp->_bf._size = 1;
    }
    fp->_lbfsize = 0;
    fp->_file = -1;
    fp->_ub._base = NULL;
    fp->_ub._size = 0;
    fp->_lb._base = NULL;
    fp->_lb._size = 0;
    fp->_data = d;
    return fp;
}

/* newlib's _fopen_r; SN keeps only the unbuffered flag while opening */
FILE *fn_801B72BC(struct _reent *ptr, const char *file, const char *mode)
{
    register FILE *fp;
    register int f;
    int flags, oflags;

    if ((flags = __sflags(ptr, mode, &oflags)) == 0)
        return NULL;
    if ((fp = fn_801B7178(ptr)) == NULL)
        return NULL;

    fp->_flags &= __SNBF;
    if ((f = _open_r(fp->_data, file, oflags, 0666)) < 0) {
        fp->_flags = 0; /* release */
        return NULL;
    }

    fp->_file = f;
    fp->_flags = flags;
    fp->_cookie = (_PTR)fp;
    fp->_read = __sread;
    fp->_write = __swrite;
    fp->_seek = __sseek;
    fp->_close = __sclose;

    if (fp->_flags & __SAPP)
        fseek(fp, 0, SEEK_END);

    return fp;
}

FILE *fopen(const char *file, const char *mode)
{
    return fn_801B72BC(_REENT, file, mode);
}

/* Exit-time stdio cleanup: flushes every open stream. */
void _cleanup_r(struct _reent *ptr)
{
    /* (void) _fwalk(fclose); */
    (void)_fwalk(ptr, fflush); /* `cheating' */
}

void _cleanup(void)
{
    _cleanup_r(_REENT);
}
