#ifndef ELEM_BENT_UNK_80190F58_H
#define ELEM_BENT_UNK_80190F58_H
// The timer/event manager (elem/bent/unk_80190F58.cpp, singleton in unk_80192DE8.cpp) and its
// tasks: a task is linked into the bucket of the frame it should run in and then gets its virtual
// update. All names are placeholders (see CLAUDE.md).
//
// The inline member functions are emitted (in this order) by unk_80190F58.cpp, which has the
// classes' vtables.

class Class_80192DE8;
class Class_80192DE8_Node;

class Class_80191558 {
public:
    Class_80191558();
    Class_80191558(Class_80192DE8* mgr, int priority);
    virtual ~Class_80191558();
    virtual void fn_801916B8() = 0;  // update
    virtual void fn_80191640();      // removed from the manager
    void fn_80191498(int delay);     // links it into the bucket of the frame in delay frames
    void fn_8019150C();              // unlinks it if it is linked
    float fn_8019154C() const;       // the manager's frame time
    void fn_80191644(Class_80192DE8* mgr);
    int fn_80191688(Class_80192DE8_Node* list) const;  // whether it is in list
    void fn_801919B4(unsigned long frame);             // links it into the bucket of that frame

    void fn_801912F0() { unk10 |= 0xFFFFFF; }
    Class_80192DE8* fn_80191558_inline5() const { return unk8; }  // manager
    Class_80192DE8* fn_8019130C() { return unk8; }
    unsigned char fn_80191314() const { return unk10_b; }  // priority
    bool fn_80191558_inline() const { return unk0 != 0; }  // linked
    int fn_80191334() const { return unkC; }

    inline void fn_801913F0(unsigned char priority);
    inline void fn_801913F8();                               // unlink
    inline void fn_80191558_inline4(Class_80191558* list);  // link in front of list
    inline void fn_80191558_inline6();  // starts it: this frame if the manager isn't past it yet

    Class_80191558* unk0;  // next
    Class_80191558* unk4;  // prev
    Class_80192DE8* unk8;
    int unkC;              // frame
    union {
        unsigned long unk10;  // id; its first byte is overwritten with the priority
        unsigned char unk10_b;
    };
};

// A list head
class Class_80192DE8_Node : public Class_80191558 {
public:
    Class_80192DE8_Node()
    {
        unk4 = this;
        unk0 = this;
    }
    virtual void fn_801916B8();
    void fn_801916BC();  // sorts the list by id (priority first)

    Class_80191558* fn_801913A0() const { return unk0; }
    Class_80191558* fn_801913A8() const { return unk4; }
    void fn_801913B0() {}
    bool fn_801913B4() { return unk0 == this; }
    unsigned long fn_801913C8()
    {
        unsigned long n = 0;
        for (Class_80191558* p = unk0; p != this; p = p->unk0) {
            n++;
        }
        return n;
    }
};

class Class_80192DE8 {
public:
    Class_80192DE8(int frame) : unk10(0), unk14(1.0f / 60.0f), unk18(1.0f / 60.0f)
    {
        unk0 = frame;
        unk4 = frame;
        unk8 = -1;
        unkC = 0;
    }
    ~Class_80192DE8();
    void fn_80191084(unsigned long frame, float scale);  // runs the frames up to frame
    void fn_80191838();                                    // removes all tasks
    void fn_801918B0(Class_80192DE8_Node* list);
    int fn_80191930(unsigned long frame, unsigned long priority);  // whether it is past that point
    Class_80192DE8_Node* fn_8019196C(unsigned long frame, unsigned long priority);

    int unk0;  // frame
    int unk4;
    int unk8;
    void (*unkC)();          // called after each task
    void (*unk10)(int priority);  // called before the tasks of a priority
    float unk14;
    float unk18;
    Class_80192DE8_Node unk1C[32];
    Class_80192DE8_Node unk31C[64];  // per-frame buckets
    Class_80192DE8_Node unk91C;
};

Class_80192DE8* fn_80192DE8();

inline void Class_80191558::fn_801913F0(unsigned char priority)
{
    unk10_b = priority;
}

inline void Class_80191558::fn_801913F8()
{
    unk4->unk0 = unk0;
    unk0->unk4 = unk4;
    unk0 = 0;
    unk4 = 0;
}

inline void Class_80191558::fn_80191558_inline4(Class_80191558* list)
{
    unk0 = list;
    unk4 = list->unk4;
    unk4->unk0 = this;
    unk0->unk4 = this;
}

inline void Class_80191558::fn_80191558_inline6()
{
    if (unk8->fn_80191930(unk8->unk0, unk10_b)) {
        fn_80191498(0);
    } else {
        fn_80191498(1);
    }
}

// Puts the task in next frame's bucket. Not a member, like fn_80191558_inline2: the updates that
// reschedule themselves reach the task's fields through the base pointer (`this + 8` in the
// projectiles of jackmain/unk_800C1388.cpp), which a write in the derived class doesn't give.
static inline void fn_80191558_inline7(Class_80191558* task)
{
    task->unkC = task->fn_80191558_inline5()->unk0 + 1;
    task->fn_80191558_inline4(&task->fn_80191558_inline5()->unk31C[task->unkC & 63]);
}

// Runs the task again next frame. Not a member: unk_80190F58.cpp would emit it.
static inline void fn_80191558_inline2(Class_80191558* task)
{
    if (!task->fn_80191558_inline()) {
        task->unkC = task->fn_80191558_inline5()->unk0 + 1;
        task->fn_80191558_inline4(&task->fn_80191558_inline5()->unk31C[task->unkC & 63]);
    }
}

// Moves the task to the bucket of the frame in delay frames (unlinking it first): the body of
// fn_80191498, inlined in jackmain/pignodes.cpp. Not a member: unk_80190F58.cpp would emit it.
static inline void fn_80191558_inline8(Class_80191558* task, int delay)
{
    if (task->fn_80191558_inline()) {
        task->fn_801913F8();
    }
    Class_80192DE8* mgr = task->unk8;
    int frame = mgr->unk0 + delay;
    task->unkC = frame;
    if (delay == 0) {
        if (mgr->unk8 < 0) {
            task->fn_80191558_inline4(mgr->unk31C + (frame & 63));
        } else {
            task->fn_80191558_inline4(mgr->unk1C + task->unk10_b);
        }
    } else if ((unsigned long)delay < 64) {
        task->fn_80191558_inline4(mgr->unk31C + (frame & 63));
    } else {
        task->fn_80191558_inline4(&mgr->unk91C);
    }
}

#endif
