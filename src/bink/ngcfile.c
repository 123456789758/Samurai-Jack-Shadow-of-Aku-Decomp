#include "ngcsdk.h"
#include "binkio.h"
#include "binkngc.h"

void* memmove(void* dest, const void* src, u32 n);

typedef struct NGCFILE {
    DVDFileInfo fi;
    volatile u32 filepos;
    u32 skip;
    u32 bufpos;
    u8* bufhead;
    volatile u32 bufempty;
    u8* buf;
    u8* bufend;
    u8* buftail;
    u32 dontclose;
    u32 startofs;
    u32 filesize;
    u32 simulate;
    s32 simtime;
    volatile u32 cancelling;
    u32 wasworking;
    u32 readstart;
    BinkIO* io;
} NGCFILE;

#define N ((NGCFILE*)io->priv)

static void intelendian(void* p, u32 bytes)
{
    u32* d = (u32*)p;
    u32 n = (bytes + 3) >> 2;

    while (n--)
    {
        u32 v;
        __asm__("lwbrx %0,%1,%2" : "=r"(v) : "b"(0), "r"(d));
        *d++ = v;
    }
}

static u32 radreadngc(DVDFileInfo* fi, u32 offset, void* dest, u32 size)
{
    u8 tmp[1024 + 31];
    u8* buf = (u8*)(((u32)tmp + 31) & ~31);
    u32 avail = ((u32)tmp + sizeof(tmp) - (u32)buf) & ~31;
    u8* d = (u8*)dest;
    u32 total = 0;

    while (size)
    {
        u32 amt;

        if (size >= avail)
            amt = avail;
        else
            amt = (size + 31) & ~31;

        DVDReadAsyncPrio(fi, buf, amt, offset, 0, 0);

        for (;;)
        {
            switch (DVDGetDriveStatus())
            {
            case 0:
                goto done;
            case -1:
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
                return 0;
            }
        }
    done:
        if (amt > size)
            amt = size;
        memcpy(d, buf, amt);
        d += amt;
        total += amt;
        offset += amt;
        size -= amt;
    }

    return total;
}

static u32 BinkFileReadHeader(BinkIO* io, s32 offset, void* dest, u32 size)
{
    u32 amt;

    if (offset != -1)
    {
        if (N->filepos != offset)
            N->filepos = offset;
    }

    amt = radreadngc(&N->fi, N->filepos + N->startofs, dest, size);
    N->filepos += amt;
    N->bufpos = N->filepos;

    io->cur_size = (N->filesize - N->bufpos < io->buf_size) ? N->filesize - N->bufpos : io->buf_size;

    intelendian(dest, amt);
    return amt;
}

static void dosimulate(BinkIO* io, u32 amt, u32 start)
{
    u32 t = mult64anddiv(amt, 1000, N->simulate);
    u32 now = RADTimerRead();

    N->simtime += t - (now - start);
    while (N->simtime > 0)
    {
        do
        {
            t = RADTimerRead();
        } while ((s32)(t - now) < N->simtime);
        N->simtime -= t - now;
        now = t;
    }
}

static void ReadKickoff(BinkIO* io);

static void DVDReadCallback(s32 result, DVDFileInfo* fi)
{
    BinkIO* io = ((NGCFILE*)fi)->io;

    if (N->cancelling)
        return;

    if (result != 4096 && (s32)(N->filesize - N->filepos + N->skip) != result)
    {
        io->reading = 0;
        io->error = 1;
        return;
    }

    if (N->skip)
    {
        memmove(N->buftail, N->buftail + N->skip, N->filesize - N->filepos);
        result -= N->skip;
        N->skip = 0;
    }

    io->bytes_read += result;
    N->buftail += result;
    N->filepos += result;
    if (N->buftail >= N->bufend)
        N->buftail = N->buf;
    N->bufempty -= result;
    io->cur_used += result;
    if (io->cur_used > io->buf_peak)
        io->buf_peak = io->cur_used;

    if (N->simulate)
        dosimulate(io, result, N->readstart);

    N->readstart = RADTimerRead() - N->readstart;
    io->total_time += N->readstart;
    if (N->wasworking || io->busy)
        io->bg_time += N->readstart;
    else
        io->idle_time += N->readstart;

    io->reading = 0;
    ReadKickoff(io);
}

static void ReadKickoff(BinkIO* io)
{
    s32 status = DVDGetDriveStatus();
    u32 left = N->filesize - N->filepos;

    switch (status)
    {
    case -1:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 11:
        io->error = 1;
        return;
    }

    if (N->cancelling)
        return;

    if (status != 0 && status != 10)
        return;

    if (N->bufempty >= 4096 && left)
    {
        N->wasworking = io->busy;
        N->readstart = RADTimerRead();
        io->reading = 1;

        if (left > 4096)
            left = 4096;
        else if (left & 31)
        {
            N->skip = -left & 31;
            left += N->skip;
        }

        DVDReadAsyncPrio(&N->fi, N->buftail, left, N->filepos - N->skip + N->startofs, DVDReadCallback, 0);
    }
    else
    {
        io->cur_size = io->cur_used;
    }
}

static u32 BinkFileIdle(BinkIO* io)
{
    if (io->error)
        return 0;

    switch (DVDGetDriveStatus())
    {
    case 0:
        ReadKickoff(io);
        break;
    case -1:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 11:
        io->error = 1;
        break;
    case 1:
    case 2:
    case 10:
        break;
    }

    return io->reading;
}

static void CancelReadRequests(BinkIO* io)
{
    s32 status;

    N->cancelling = 1;
    DVDCancel(&N->fi.cb);
    do
    {
        status = DVDGetDriveStatus();
    } while (status == 1 || status == 2);
    N->cancelling = 0;
    io->reading = 0;
}

static u32 BinkFileReadFrame(BinkIO* io, u32 frame, s32 offset, void* dest, u32 size)
{
    void* orig = dest;
    u32 amt = 0;
    u32 start, t, avail, chunk, x;
    BOOL enabled;

    if (io->error)
        return 0;

    start = RADTimerRead();

    if (offset != -1 && N->bufpos != offset)
    {
        if ((u32)offset > N->bufpos && (u32)offset <= N->filepos)
        {
            u8* h;

            enabled = OSDisableInterrupts();
            x = offset - N->bufpos;
            N->bufempty += x;
            N->bufpos = offset;
            h = N->bufhead + x;
            N->bufhead = h;
            io->cur_used -= x;
            if (h > N->bufend)
                N->bufhead = h - io->buf_size;
            OSRestoreInterrupts(enabled);
        }
        else
        {
            CancelReadRequests(io);
            enabled = OSDisableInterrupts();
            N->filepos = offset;
            N->bufpos = offset;
            N->bufempty = io->buf_size;
            io->cur_used = 0;
            N->bufhead = N->buf;
            N->buftail = N->buf;
            OSRestoreInterrupts(enabled);
        }
    }

    if (N->buf == 0)
    {
        t = RADTimerRead();
        x = radreadngc(&N->fi, N->filepos, dest, size);
        if (x < size)
            io->error = 1;
        N->filepos += x;
        N->bufpos += x;
        io->bytes_read += x;
        amt = x;
        if (N->simulate)
            dosimulate(io, amt, t);
        x = RADTimerRead();
        io->total_time += x - t;
        io->fg_time += x - start;
    }
    else
    {
        while (size && !io->error)
        {
            ReadKickoff(io);
            avail = io->cur_used;
            if (avail == 0)
                continue;

            if (avail > size)
                avail = size;
            N->bufpos += avail;
            size -= avail;
            amt += avail;

            chunk = N->bufend - N->bufhead;
            if (chunk <= avail)
            {
                memcpy(dest, N->bufhead, chunk);
                dest = (u8*)dest + chunk;
                avail -= chunk;
                N->bufhead = N->buf;
                enabled = OSDisableInterrupts();
                io->cur_used -= chunk;
                N->bufempty += chunk;
                OSRestoreInterrupts(enabled);
            }

            if (avail)
            {
                memcpy(dest, N->bufhead, avail);
                dest = (u8*)dest + avail;
                N->bufhead += avail;
                enabled = OSDisableInterrupts();
                io->cur_used -= avail;
                N->bufempty += avail;
                OSRestoreInterrupts(enabled);
            }
        }
        io->fg_time += RADTimerRead() - start;
    }

    x = N->filesize - N->bufpos;
    io->cur_size = (x < io->buf_size) ? x : io->buf_size;
    if (io->cur_used + 4096 > io->cur_size)
        io->cur_size = io->cur_used;

    intelendian(orig, amt);
    return amt;
}

static u32 BinkFileGetBufferSize(BinkIO* io, u32 size)
{
    return (size + 4095) & ~4095;
}

static void BinkFileSetInfo(BinkIO* io, void* buf, u32 size, u32 filesize, u32 simulate)
{
    BOOL enabled = OSDisableInterrupts();

    N->bufempty = size & ~4095;
    io->buf_size = size & ~4095;
    N->filesize = filesize;
    N->simulate = simulate;
    N->io = io;
    N->buf = (u8*)buf;
    N->bufhead = (u8*)buf;
    N->buftail = (u8*)buf;
    io->cur_used = 0;
    N->bufend = (u8*)buf + (size & ~4095);
    OSRestoreInterrupts(enabled);
}

static void BinkFileClose(BinkIO* io)
{
    CancelReadRequests(io);
    if (!N->dontclose)
        DVDClose(&N->fi);
}

s32 BinkFileOpen(BinkIO* io, const char* name, u32 flags)
{
    memset(io, 0, sizeof(BinkIO));

    if (flags & 0x800000)
    {
        N->fi = *(DVDFileInfo*)name;
        N->dontclose = 1;
        N->startofs = (u32)N->fi.cb.userData;
    }
    else
    {
        s32 entry = DVDConvertPathToEntrynum((char*)name);
        if (entry == -1 || !DVDFastOpen(entry, &N->fi))
            return 0;
    }

    io->read_header = BinkFileReadHeader;
    io->read_frame = BinkFileReadFrame;
    io->get_buffer_size = BinkFileGetBufferSize;
    io->set_info = BinkFileSetInfo;
    io->idle = BinkFileIdle;
    io->close = BinkFileClose;
    return 1;
}
