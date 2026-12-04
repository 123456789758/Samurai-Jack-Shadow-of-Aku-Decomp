#ifndef ELEM_SETTINGS_H
#define ELEM_SETTINGS_H
// The file name is made up (the original's isn't known).
// Named integer settings: value, range, change callback and value labels, kept sorted by name in
// one registry (elem/bent/settings.cpp) and reached through handles. The debug menu lists them
// and the Lua global "options" reads and writes them.

class Setting {
public:
    Setting(const char* name);
    void setValue(int value);
    void setRange(int min, int max);
    void setLabels(const char** labels);
    Setting& increment();  // wraps around
    Setting& decrement();  // wraps around

    /* 0x00 */ const char* mName;
    /* 0x04 */ int mValue;
    /* 0x08 */ int mMin;
    /* 0x0C */ int mMax;  // exclusive
    /* 0x10 */ void (*mCallback)(int value);  // called on changes
    /* 0x14 */ const char** mLabels;
    /* 0x18 */ int mFlag;  // 1 unless a constructor's flag argument is positive
};

class SettingHandle {
public:
    SettingHandle(const char* name);
    SettingHandle(const char* name, int value, int min, int max, void (*callback)(int));
    SettingHandle(const char* name, int value, int min, int max, int flag, void (*callback)(int));
    SettingHandle(const char* name, int value, int min, int max, const char** labels, void (*callback)(int));
    SettingHandle(const char* name, int value, int min, int max, const char** labels, int flag,
                  void (*callback)(int));
    int getValue() const { return mSetting->mValue; }
    int getFlag() const;

    /* 0x00 */ Setting* mSetting;
};

Setting* findSetting(const char* name);  // 0 if there is none
int getSettingCount();
Setting* getSettingAt(int index);

#endif
