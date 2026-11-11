/* SN ProDG libc: a file with one zero-initialised word in .sdata, linked after impure.c.
 * The file name comes from the RE4 decomp (adonis-singh/re4, src/game/sn_buf.c), whose build has
 * the same word in the same place. Nothing references it. */

int sn_buf = 0;
