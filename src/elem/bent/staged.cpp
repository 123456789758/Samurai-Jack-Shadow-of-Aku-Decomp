#line 2 "c:/ad/jack/src/elem/bent/staged.cpp"
// The file name is made up (the original's isn't known).
// Staged objects (elem/bent/staged.h).
#include <new>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"

// Advances the objects that are still on their way up
class StageTask : public Task {
public:
    // 0x8018C544: the implicit destructor
    StageTask();
    virtual void update();
};

static ListHead s_globalListeners;
static ListHead s_advancing;  // objects not ready yet
static StageTask s_stageTask;

// Maps a requested level to a state
static inline int levelToState(int level, int state)
{
    switch (level) {
    case 0:
        state = STAGE_REQUESTED;
        break;
    case 1:
        state = STAGE_PREPARED;
        break;
    case 2:
        state = STAGE_READY;
        break;
    }
    return state;
}

// 0x8018C564
StageTask::StageTask() : Task(getTaskManager(), 12) {}

// 0x8018C5B0
StagedObject::StagedObject(void* data, int size)
    : mState(STAGE_READY), mPreparedFrame(-1), mData(data), mSize(size), mPendingLink(this)
{
}

// 0x8018C5EC
StagedObject::~StagedObject() {}

// 0x8018C64C
void StagedObject::setData(void* data, int size)
{
    mData = data;
    mSize = size;
}

// 0x8018BE6C
void StagedObject::release()
{
    if (mState == STAGE_RELEASED) {
        return;
    }
    if (mState != STAGE_READY) {
        unlinkNode(&mPendingLink);
    }
    mState = STAGE_RELEASED;
    ListIterator it;
    for (it = mListeners.begin(); it != mListeners.end(); ++it) {
        ((StageListener*)it.mNode)->onReleased(this);
    }
    for (it = s_globalListeners.begin(); it != s_globalListeners.end(); ++it) {
        ((StageListener*)it.mNode)->onReleased(this);
    }
}

// 0x8018BF70
int StagedObject::request(int level)
{
    int state = levelToState(level, mState);
    if (state > mState) {
        mState = state;
        mPreparedFrame = -1;
        advance();
        if (!isReady()) {
            s_advancing.pushBack(&mPendingLink);
            scheduleNextFrameIfIdle(&s_stageTask);
        }
    }
    return isReady();
}

// 0x8018C078
void StagedObject::advance()
{
    int ready = 1;
    ListIterator it = 0;
    switch (mState) {
    case STAGE_REQUESTED:
        for (it = mListeners.begin(); it != mListeners.end(); ++it) {
            if (!((StageListener*)it.mNode)->canPrepare(this)) {
                ready = 0;
            }
        }
        for (it = s_globalListeners.begin(); it != s_globalListeners.end(); ++it) {
            if (!((StageListener*)it.mNode)->canPrepare(this)) {
                ready = 0;
            }
        }
        if (!ready) {
            break;
        }
        mState = STAGE_PREPARED;
        mPreparedFrame = -1;
    case STAGE_PREPARED:
        for (it = mListeners.begin(); it != mListeners.end(); ++it) {
            if (!((StageListener*)it.mNode)->canBeReady(this)) {
                ready = 0;
            }
        }
        for (it = s_globalListeners.begin(); it != s_globalListeners.end(); ++it) {
            if (!((StageListener*)it.mNode)->canBeReady(this)) {
                ready = 0;
            }
        }
        if (!ready) {
            mPreparedFrame = -1;
            break;
        }
        {
            int frame = getTaskManager()->mFrame;
            if (mPreparedFrame == -1) {
                mPreparedFrame = frame;
                break;
            }
            if (mPreparedFrame == frame) {
                break;
            }
        }
        mState = STAGE_READY;
    case STAGE_READY:
        for (it = mListeners.begin(); it != mListeners.end(); ++it) {
            ((StageListener*)it.mNode)->onReady(this);
        }
        for (it = s_globalListeners.begin(); it != s_globalListeners.end(); ++it) {
            ((StageListener*)it.mNode)->onReady(this);
        }
        unlinkNode(&mPendingLink);
        break;
    case STAGE_RELEASED:
        break;
    }
}

// 0x8018C658
void StageListener::onReleased(StagedObject*) {}

// 0x8018C65C
int StageListener::canPrepare(StagedObject*)
{
    return 1;
}

// 0x8018C664
int StageListener::canBeReady(StagedObject*)
{
    return 1;
}

// 0x8018C66C
void StageListener::onReady(StagedObject*) {}

// 0x8018C38C
void StageTask::update()
{
    ListIterator it = s_advancing.begin();
    while (it != s_advancing.end()) {
        StagedObject* obj = ((OwnerNode&)*it).getOwner();
        ++it;
        obj->advance();
    }
    if (!s_advancing.empty()) {
        mFrame = getManager()->mFrame + 1;
        linkBefore(&getManager()->mFrameLists[mFrame & 63]);
    }
}

// 0x8018C670
void addGlobalStageListener(StageListener* listener)
{
    moveToBack(&s_globalListeners, listener);
}

// Last: the zero block comes after this file's own constants in .rodata (see unk_static48.h)
#include "elem/unk_static48.h"
