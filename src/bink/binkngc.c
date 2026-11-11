#include "ngcsdk.h"
#include "radmem.h"

#define CNTLZW(x) ({ u32 _r; __asm__("cntlzw %0,%1" : "=r"(_r) : "r"(x)); _r; })

#define SUBMUL64(hi, lo, q, d) __asm__("mulhwu %1,%4,%5\n\tmullw %0,%4,%5\n\tsubfc %3,%0,%3\n\tsubfe %2,%1,%2" : "=&r"(_pl), "=&r"(_ph), "+r"(hi), "+r"(lo) : "r"(q), "r"(d))

inline u32 div64(u32 hi, u32 lo, u32 d)
{
    u32 inv, q, dh, s, t;
    u32 _pl, _ph;
    int sh, m;

    if ((d & (d - 1)) == 0)
    {
        u32 s = CNTLZW(d);
        return (lo >> (31 - s)) | (hi << (s + 1));
    }

    inv = 0xFFFFFFFF / d;
    dh = (d + 0xFFFF) >> 16;
    q = 0;
    if (dh)
    {
        s = CNTLZW(hi);
        q = (hi << s) / dh;
        sh = 16 - s;
        m = sh >> 31;
        q >>= -sh & m;
        q <<= sh & ~m;
        SUBMUL64(hi, lo, q, d);
    }

    while (hi)
    {
        t = inv * hi;
        SUBMUL64(hi, lo, t, d);
        q += t;
    }

    return q + lo / d;
}

inline void ReadTimeBase(u64* t)
{
    u32 hi, lo, hi2;

    do
    {
        __asm__ volatile("mftbu %0" : "=r"(hi));
        __asm__ volatile("mftb %0" : "=r"(lo));
        __asm__ volatile("mftbu %0" : "=r"(hi2));
        // FAKEMATCH: lo++; lo--; is a no-op that adds references to lo so ProDG gives lo priority over hi in register allocation; real form believed to be the loop without it.
        lo++; lo--;
    } while (hi != hi2);

    ((u32*)t)[1] = lo;
    ((u32*)t)[0] = hi;
}

u32 mult64anddiv(u32 a, u32 b, u32 d)
{
    u32 hi, lo;
    __asm__("mulhwu %1,%2,%3\n\tmullw %0,%2,%3" : "=&r"(lo), "=&r"(hi) : "r"(a), "r"(b));
    return div64(hi, lo, d);
}

u32 mult64andshift(u32 a, u32 b, u32 s)
{
    u32 hi, lo;
    __asm__("mulhwu %1,%2,%3\n\tmullw %0,%2,%3" : "=&r"(lo), "=&r"(hi) : "r"(a), "r"(b));
    return (lo >> s) | (hi << (32 - s));
}

void radmemset16(void* dest, u16 value, u32 count)
{
    u32 n = count >> 1;
    u32 v = (value << 16) | value;
    u32* d = (u32*)dest;

    while (n--)
        *d++ = v;

    if (count & 1)
        *(u16*)d = value;
}

u32 RADTimerRead(void)
{
    static u64 starttime = 0;
    u64 t = OSGetTime();
    u32 q;

    if (starttime == 0)
        starttime = t;

    t -= starttime;
    q = (u32)((t >> 32) * 106048);
    t -= (u64)q * 40500;
    return q + (u32)((t * 0xCF2049A1) >> 47);
}

void RADCycleTimerStartAddr(u32* addr)
{
    u64 t;
    u32* p = (u32*)&t;
    u32 hi, lo, hi2;

    // FAKEMATCH: the time base read loop is written out here instead of calling ReadTimeBase, so this caller gets its own register ranking; real form believed to be ReadTimeBase(&t); *addr = (u32)t;
    do
    {
        // FAKEMATCH: "=b" outputs and unused "r"(p) and "r"(hi2) inputs keep hi2 out of r0 and rank the registers as the target does; real form believed to be "=r" outputs with no inputs
        __asm__ volatile("mftbu %0" : "=b"(hi) : "r"(p), "r"(hi2));
        __asm__ volatile("mftb %0" : "=b"(lo) : "r"(p), "r"(hi2));
        __asm__ volatile("mftbu %0" : "=b"(hi2) : "r"(p));
        // FAKEMATCH: lo++; lo--; is a no-op that adds references to lo; real form believed to be the loop without it
        lo++; lo--;
    } while (hi != hi2);

    // FAKEMATCH: volatile stores keep the reload of p[1] below; real form believed to be plain stores
    ((volatile u32*)p)[0] = hi;
    ((volatile u32*)p)[1] = lo;
    *addr = p[1];
}

u32 RADCycleTimerDeltaAddr(u32* addr)
{
    u64 t;
    u32* p = (u32*)&t;
    u32 hi, lo, hi2;

    // FAKEMATCH: the time base read loop is written out here instead of calling ReadTimeBase, so this caller gets its own register ranking; real form believed to be ReadTimeBase(&t); return *addr = (u32)t - *addr;
    do
    {
        // FAKEMATCH: unused "r"(p) and "r"(addr) inputs, with "r"(addr) passed twice on this first read, rank addr above lo and hi as the target does; real form believed to be the reads with no inputs
        __asm__ volatile("mftbu %0" : "=r"(hi) : "r"(p), "r"(addr), "r"(addr));
        __asm__ volatile("mftb %0" : "=r"(lo) : "r"(p), "r"(addr));
        __asm__ volatile("mftbu %0" : "=r"(hi2) : "r"(addr));
        // FAKEMATCH: lo++; lo--; is a no-op that adds references to lo; real form believed to be the loop without it
        lo++; lo--;
    } while (hi != hi2);

    // FAKEMATCH: volatile stores keep the reload of p[1] below; real form believed to be plain stores
    ((volatile u32*)p)[0] = hi;
    ((volatile u32*)p)[1] = lo;
    // FAKEMATCH: the volatile read keeps the *addr load after the p[1] load; real form believed to be a plain *addr
    return *addr = p[1] - *(volatile u32*)addr;
}

void RADCycleTimerStartAddr64(u64* addr)
{
    ReadTimeBase(addr);
}

void RADCycleTimerDeltaAddr64(u64* addr)
{
    u64 t;
    u64 old;
    u32* p = (u32*)&t;
    u32 hi, lo, hi2;

    // FAKEMATCH: the time base read loop is written out here instead of calling ReadTimeBase, and *addr is read into old, so this caller gets its own register ranking; real form believed to be ReadTimeBase(&t); *addr = t - *addr;
    do
    {
        // FAKEMATCH: unused "r"(p) inputs, and an unused "r"(old) input that keeps old live through the loop so it is allocated after the subtract's registers; real form believed to be the reads with no inputs
        __asm__ volatile("mftbu %0" : "=r"(hi) : "r"(p));
        __asm__ volatile("mftb %0" : "=r"(lo) : "r"(p));
        __asm__ volatile("mftbu %0" : "=r"(hi2) : "r"(p), "r"(old));
        // FAKEMATCH: lo++; lo--; is a no-op that adds references to lo; real form believed to be the loop without it
        lo++; lo--;
    } while (hi != hi2);

    // FAKEMATCH: volatile stores keep t's reload below; real form believed to be plain stores
    ((volatile u32*)p)[0] = hi;
    ((volatile u32*)p)[1] = lo;
    // FAKEMATCH: *addr is read into the local old (kept live by the "r"(old) input); real form believed to be *addr = t - *addr;
    old = *addr;
    *addr = t - old;
}
