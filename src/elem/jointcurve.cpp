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

// 0x80171F9C
void sampleCurve(float time, float scale, const ChannelCurve* curve, unsigned short* hint, float* out)
{
    // NON-MATCHING: register allocation (out is copied to a saved register here), and the original
    // loads the key count and flags on each path after the first range test
    int i = *hint;
    if (i >= curve->mKeyCount) {
        if (curve->mKeyCount == 0) {
            // no keys: only constants
            const short* values = (const short*)curve->mData;
            int count = (curve->mChannels >> 8) & 0xF;
            for (int channel = 0; channel < count; channel++) {
                out[channel] = values[channel] * scale;
            }
            return;
        }
        i = 0;
    }
    float time0;
    if (i != 0) {
        time0 = (int)curve->mData[i - 1];
    } else {
        time0 = 0.0f;
    }
    float time1 = (unsigned int)curve->mData[i];
    int count = curve->mKeyCount;
    if (!(time0 <= time && time <= time1)) {
        if (time1 <= time && i < count - 1 && time <= (int)curve->mData[i + 1]) {
            // the next key
            time0 = time1;
            i++;
            time1 = (unsigned int)curve->mData[i];
        } else if (time <= (int)curve->mData[0]) {
            time1 = (unsigned int)curve->mData[0];
            i = 0;
            time0 = 0.0f;
        } else {
            // binary search
            unsigned short key = (unsigned short)(int)time;
            int low = 0;
            int high = count - 1;
            while (low < high) {
                int mid = (low + high) >> 1;
                int keyTime = (short)curve->mData[mid];
                if (key < keyTime) {
                    high = mid;
                } else if (key > keyTime) {
                    low = mid + 1;
                } else {
                    i = mid;
                    goto found;
                }
            }
            i = low;
        found:
            if (i != 0) {
                time0 = (int)curve->mData[i - 1];
            } else {
                time0 = 0.0f;
            }
            time1 = (unsigned int)curve->mData[i];
        }
    }
    float frac = (time - time0) / (time1 - time0);
    int stride = ((curve->mChannels >> 4) & 0xF) * 3;
    const short* keyTime = (const short*)&curve->mData[(i * stride) + (count + ((curve->mChannels >> 8) & 0xF))];
    *hint = i;
    int keyed = (curve->mChannels >> 4) & 0xF;
    int channels = keyed + ((curve->mChannels >> 8) & 0xF);
    // Catmull-Rom style weights of the four keys
    float frac3 = frac * 3.0f - 1.0f;
    float coefA = (1.0f - frac3) * frac3 * -0.5;
    float coefB = frac * (1.0f - frac) * 4.5;
    float weight3 = coefA * frac;
    float weight2 = coefB * frac3;
    float weight0 = coefA * (1.0f - frac);
    float weight1 = coefB * (1.0f - frac3);
    int constant = 0;
    for (int channel = 0; channel < channels; channel++) {
        float values;
        if ((curve->mChannels >> channel) & 1) {
            values = weight0 * keyTime[0] + weight1 * keyTime[keyed] + weight2 * keyTime[keyed * 2] + weight3 * keyTime[keyed * 3];
            keyTime++;
        } else {
            values = (short)curve->mData[curve->mKeyCount + constant++];
        }
        *out++ = values * scale;
    }
}

// 0x80172418
// The key at a time
int findKey(const ChannelCurve* curve, int key)
{
    int low = 0;
    int high = curve->mKeyCount - 1;
    while (low < high) {
        int mid = (low + high) >> 1;
        int time = (short)curve->mData[mid];
        if (key < time) {
            high = mid;
        } else {
            if (key <= time) {
                return mid;
            }
            low = mid + 1;
        }
    }
    return low;
}
