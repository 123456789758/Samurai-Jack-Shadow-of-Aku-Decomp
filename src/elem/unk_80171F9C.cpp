#line 2 "c:/ad/jack/src/elem/unk_80171F9C.cpp"
// An animation curve of a joint's channels: some channels are constant, the others have keys
// (three values per key) blended between the two keys around the time; the hint remembers the
// last key. All names are placeholders (see CLAUDE.md).

struct Struct_80171F9C {
    int unk0;              // the joint's name (self-relative)
    unsigned short unk4;   // number of keys
    unsigned short unk6;   // first channel << 12 | constant ones << 8 | keyed ones << 4 | which are keyed
    unsigned short unk8[1];  // the key times, the constant values, then the keys
};

void fn_80171F9C(float t, float scale, const Struct_80171F9C* c, unsigned short* hint, float* out)
{
    // NON-MATCHING: first draft
    const unsigned short* times = c->unk8;
    unsigned int i = *hint;
    if (i >= c->unk4) {
        if (c->unk4 == 0) {
            const short* v = (const short*)c->unk8;
            for (unsigned int n = (c->unk6 >> 8) & 0xF; n != 0; n--) {
                *out++ = *v++ * scale;
            }
            return;
        }
        i = 0;
    }
    float t0 = 0.0f;
    if (i != 0) {
        t0 = (int)times[i - 1];
    }
    float t1 = (unsigned int)times[i];
    unsigned int n = c->unk4;
    if (!(t0 <= t && t <= t1)) {
        if (t < t1 || (int)(n - 1) <= (int)i) {
        search:
            t0 = 0.0f;
            if ((int)times[0] < t) {
                int key = (unsigned short)(int)t;
                int lo = 0;
                int hi = n - 1;
                while (lo < hi) {
                    int mid = (lo + hi) >> 1;
                    int k = (short)times[mid];
                    if (k <= key) {
                        if (key <= k) {
                            lo = mid;
                            break;
                        }
                        lo = mid + 1;
                    } else {
                        hi = mid;
                    }
                }
                i = lo;
                if (i != 0) {
                    t0 = (int)times[i - 1];
                }
            } else {
                i = 0;
            }
            t1 = (unsigned int)times[i];
        } else {
            i++;
            if ((int)times[i] < t) {
                goto search;
            }
            t0 = t1;
            t1 = (unsigned int)times[i];
        }
    }
    float s = (t - t0) / (t1 - t0);
    *hint = i;
    unsigned int keyed = (c->unk6 >> 4) & 0xF;
    int channels = keyed + ((c->unk6 >> 8) & 0xF);
    const short* k = (const short*)&times[n + ((c->unk6 >> 8) & 0xF) + i * keyed * 3];
    float u = s * 3.0f - 1.0f;
    float a = u * (1.0f - u) * -0.5;
    float b = s * (1.0f - s) * 4.5;
    int constant = 0;
    for (int j = 0; j < channels; j++) {
        float v;
        if (!((c->unk6 >> j) & 1)) {
            v = (short)times[c->unk4 + constant++];
        } else {
            v = a * s * k[keyed * 3] + b * u * k[keyed * 2] + a * (1.0f - s) * k[0] + b * (1.0f - u) * k[keyed];
            k++;
        }
        *out++ = v * scale;
    }
}

// The key at a time
int fn_80172418(const Struct_80171F9C* c, int key)
{
    // NON-MATCHING: first draft
    int lo = 0;
    int hi = c->unk4 - 1;
    while (lo < hi) {
        int mid = (lo + hi) >> 1;
        int k = (short)c->unk8[mid];
        if (k <= key) {
            if (key <= k) {
                return mid;
            }
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return lo;
}
