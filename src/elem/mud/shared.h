#ifndef ELEM_MUD_SHARED_H
#define ELEM_MUD_SHARED_H
// The file name is made up (the original's isn't known).
// Named shared float variables with listeners (elem/mud/shared.cpp): the levels' variables, saved
// with the game
#include <list>

// Told when the variable changes, and when it's let go
class SharedVarListener {
public:
    virtual void onChanged() = 0;
    virtual void onReleased() = 0;
};

class SharedVar {
public:
    SharedVar();
    void notify();  // tells the listeners it changed
    void set(float value)
    {
        mValue = value;
        if (!mListeners.empty()) {
            notify();
        }
    }

    /* 0x00 */ float mValue;
    /* 0x04 */ std::list<SharedVarListener*> mListeners;
};

SharedVar* findSharedVar(const char* name);  // made if it doesn't exist yet
void addListener(SharedVar* var, SharedVarListener* listener);
void removeListener(SharedVar* var, SharedVarListener* listener);  // removes a listener

#endif
