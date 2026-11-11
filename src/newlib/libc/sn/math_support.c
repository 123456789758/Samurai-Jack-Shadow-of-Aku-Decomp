/* SN ProDG libc: floor/fmod/log/log10 for vfprintf's floating-point conversion, built from the
 * fdlibm sources (newlib 1.8.2 libm) under sn_ names so that printf does not pull in libm.
 * Reconstructed by the RE4 decomp (adonis-singh/re4, src/game/math_support.c).
 *
 * Samurai Jack: the constants show that SN's copy is one file, not the four sources included
 * as they are: e_log10 shares e_log's two54 and zero, and has one more (unused) constant,
 * +infinity, where its own zero would be. Unused static constants are all emitted (.sdata2). */
#define floor sn_floor
#define __ieee754_fmod sn_fmod
#define __ieee754_log sn_log

#include "../../../sn/fdlibm/s_floor.c"
#include "../../../sn/fdlibm/e_fmod.c"
#include "../../../sn/fdlibm/e_log.c"

/* fdlibm e_log10.c, with e_log.c's two54 and zero */
static const double
ivln10     =  4.34294481903251816668e-01, /* 0x3FDBCB7B, 0x1526E50E */
log10_2hi  =  3.01029995663611771306e-01, /* 0x3FD34413, 0x509F6000 */
log10_2lo  =  3.69423907715893078616e-13; /* 0x3D59FEF3, 0x11F12B36 */

static const double inf = 1.0e999; /* 0x7FF00000, 0x00000000 */

double sn_log10(double x)
{
	double y,z;
	__int32_t i,k,hx;
	__uint32_t lx;

	EXTRACT_WORDS(hx,lx,x);

        k=0;
        if (hx < 0x00100000) {                  /* x < 2**-1022  */
            if (((hx&0x7fffffff)|lx)==0)
                return -two54/zero;             /* log(+-0)=-inf */
            if (hx<0) return (x-x)/zero;        /* log(-#) = NaN */
            k -= 54; x *= two54; /* subnormal number, scale up x */
	    GET_HIGH_WORD(hx,x);
        }
	if (hx >= 0x7ff00000) return x+x;
	k += (hx>>20)-1023;
	i  = ((__uint32_t)k&0x80000000)>>31;
        hx = (hx&0x000fffff)|((0x3ff-i)<<20);
        y  = (double)(k+i);
	SET_HIGH_WORD(x,hx);
	z  = y*log10_2lo + ivln10*sn_log(x);
	return  z+y*log10_2hi;
}
