#line 2 "c:/ad/jack/src/elem/jointcurve.cpp"
// The file name is made up (the original's isn't known).
// An animation curve of a joint's channels: some channels are constant, the others have keys
// (three values per key) blended between the two keys around the time; the hint remembers the
// last key. The names are made up.

struct ChannelCurve {
    /* 0x0 */ int mName;  // the joint's (self-relative)
    /* 0x4 */ unsigned short mKeyCount;
    // first channel << 12 | constant ones << 8 | keyed ones << 4 | which are keyed
    /* 0x6 */ unsigned short mChannels;
    /* 0x8 */ unsigned short mData[1];  // the key times, the constant values, then the keys
};

void fn_80171F9C(float t, float scale, const ChannelCurve* c, unsigned short* hint, float* out)
{
    // NON-MATCHING: register allocation (out is copied to a saved register here), and the original
    // loads the key count and flags on each path after the first range test
    int i = *hint;
    if (i >= c->mKeyCount) {
        if (c->mKeyCount == 0) {
            // no keys: only constants
            const short* v = (const short*)c->mData;
            int n = (c->mChannels >> 8) & 0xF;
            for (int j = 0; j < n; j++) {
                out[j] = v[j] * scale;
            }
            return;
        }
        i = 0;
    }
    float t0;
    if (i != 0) {
        t0 = (int)c->mData[i - 1];
    } else {
        t0 = 0.0f;
    }
    float t1 = (unsigned int)c->mData[i];
    int n = c->mKeyCount;
    if (!(t0 <= t && t <= t1)) {
        if (t1 <= t && i < n - 1 && t <= (int)c->mData[i + 1]) {
            // the next key
            t0 = t1;
            i++;
            t1 = (unsigned int)c->mData[i];
        } else if (t <= (int)c->mData[0]) {
            t1 = (unsigned int)c->mData[0];
            i = 0;
            t0 = 0.0f;
        } else {
            // binary search
            unsigned short key = (unsigned short)(int)t;
            int lo = 0;
            int hi = n - 1;
            while (lo < hi) {
                int mid = (lo + hi) >> 1;
                int k = (short)c->mData[mid];
                if (key < k) {
                    hi = mid;
                } else if (key > k) {
                    lo = mid + 1;
                } else {
                    i = mid;
                    goto found;
                }
            }
            i = lo;
        found:
            if (i != 0) {
                t0 = (int)c->mData[i - 1];
            } else {
                t0 = 0.0f;
            }
            t1 = (unsigned int)c->mData[i];
        }
    }
    float s = (t - t0) / (t1 - t0);
    int stride = ((c->mChannels >> 4) & 0xF) * 3;
    const short* k = (const short*)&c->mData[(i * stride) + (n + ((c->mChannels >> 8) & 0xF))];
    *hint = i;
    int keyed = (c->mChannels >> 4) & 0xF;
    int channels = keyed + ((c->mChannels >> 8) & 0xF);
    // Catmull-Rom style weights of the four keys
    float u = s * 3.0f - 1.0f;
    float a = (1.0f - u) * u * -0.5;
    float b = s * (1.0f - s) * 4.5;
    float w3 = a * s;
    float w2 = b * u;
    float w0 = a * (1.0f - s);
    float w1 = b * (1.0f - u);
    int constant = 0;
    for (int j = 0; j < channels; j++) {
        float v;
        if ((c->mChannels >> j) & 1) {
            v = w0 * k[0] + w1 * k[keyed] + w2 * k[keyed * 2] + w3 * k[keyed * 3];
            k++;
        } else {
            v = (short)c->mData[c->mKeyCount + constant++];
        }
        *out++ = v * scale;
    }
}

// 0x80172418
// The key at a time
int findKey(const ChannelCurve* curve, int key)
{
    int lo = 0;
    int hi = curve->mKeyCount - 1;
    while (lo < hi) {
        int mid = (lo + hi) >> 1;
        int time = (short)curve->mData[mid];
        if (key < time) {
            hi = mid;
        } else {
            if (key <= time) {
                return mid;
            }
            lo = mid + 1;
        }
    }
    return lo;
}
