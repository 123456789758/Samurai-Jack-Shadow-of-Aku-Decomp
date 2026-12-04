#line 2 "c:/ad/jack/src/elem/mud/nodeinspector.cpp"
// The file name is made up (the original's isn't known).
// The node inspector's pages for some node types (dag, transform, platform, pSystem, levelSwitch,
// expression): lines of text and links to the nodes they refer to. The expression page
// disassembles the expression's code. The node type names are real (registerNodeTypePages);
// the other names are made up.
#include "elem/macros.h"
#include <new>
#include <map>
#include <string.h>
#include <stdarg.h>
#include "elem/mud/transform.h"
#include "elem/mud/nodes.h"
#include "elem/mud/menus.h"
#include "elem/mud/nodemenu.h"
#include "elem/mud/relativearray.h"
#include "elem/mud/particlesystem.h"
#include "elem/bent/boxtree.h"
#include "elem/bent/intersect.h"
#include "elem/twig/restype.h"
#include "elem/fixedstring.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

// A node type (elem/nodetypeinfo.cpp)
class NodeTypeInfo {
public:
    const char* getName() const;
};
const char* getOpcodeName(int op);
// A pSystem node (elem/mud/nodes.cpp)
class PSystemNode {
public:
    ParticleSystem* getParticleSystem();
};

// The nodes a page lists, and the length of the longest name (the name column's width)
template <class T>
class NodeList : public ScratchVector<T> {
public:
    NodeList() : ScratchVector<T>(0), mNameWidth(0) {}
    void widen(int len) { mNameWidth = mNameWidth < len ? len : mNameWidth; }

    /* 0x00 ScratchVector */
    /* 0x10 */ int mNameWidth;
};

static inline const char* relative(const void* ptr)
{
    return (const char*)ptr + *(const int*)ptr;
}

// The expression node's part of its NodeDef
struct ExpressionNodeDef {
    /* 0x00 */ char unk0[0x1C];  // the NodeDef
    /* 0x1C */ RelativeArray mProgram;  // its bytes: a ProgramHeader, the constants, the code
    /* 0x24 */ int mDebugInfo;  // an ExpressionDebug (self-relative, 1 for none)
};

// An expression's names and source
struct ExpressionDebug {
    /* 0x00 */ RelativeArray mVariableNames;  // self-relative offsets
    /* 0x08 */ RelativeArray mSourceLines;  // self-relative offsets
};

// The expression node (elem/expressionnode.cpp)
class ExpressionNode : public Node {
public:
    /* 0x1C */ float* mVariables;
};

static inline const char* relativeOrNull(const void* ptr)
{
    return *(const int*)ptr == 1 ? 0 : (const char*)ptr + *(const int*)ptr;
}

// Sets an item's colors
static inline void setColors(MenuItem* item, int color)
{
    item->mColor = color;
    item->mFixedColor = color;
}

// A new submenu of a page
static inline MenuItem* newSubmenu(int color)
{
    MenuItem* menu = new MenuItem;
    setColors(menu, color);
    return menu;
}

// A line that links to a node
static inline void linkToNode(MenuItem* item, Node* target)
{
    item->mData = (int)target;
    item->mCallback = (MenuCallback)openNodePage;
}

// A submenu that lists nodes
static inline void addNodeList(NodePage* page, const char* title, NodeList<Node*>& nodes)
{
    MenuItem* menu = newSubmenu(1);
    if (!nodes.size()) {
        menu->setName("%s: <none>", title);
    } else {
        menu->setName("%s:", title);
        Node** pos = nodes.begin();
        for (; pos != nodes.begin() + nodes.size(); pos++) {
            MenuItem* line = menu->addTextItem("%-*s [%s]", nodes.mNameWidth, (*pos)->getName(),
                                               ((const NodeTypeInfo*)(*pos)->mType)->getName());
            linkToNode(line, *pos);
        }
    }
    page->addItem(menu);
}

// A heading line
static inline void makeHeading(MenuItem* line)
{
    setColors(line, 1);
}

// A heading line with a string
static inline void addHeading(NodePage* page, const char* fmt, const char* text)
{
    MenuItem* line = page->addTextItem(fmt, text);
    makeHeading(line);
}

// How many digits a number needs (up to 3)
static inline int digitCount(int value)
{
    return value < 10 ? 1 : (value < 100 ? 2 : 3);
}

// 0x80114CD4
void addDagPage(NodePage* page)
{
    FollowerNode* node = (FollowerNode*)page->node;
    MenuItem* menu = newSubmenu(1);
    Transform* transform = node->mTransform;
    if (transform) {
        Node* followed = (Node*)transform->getFollowedNode();
        Node* parent = followed ? (Node*)followed->asTransformNode() : 0;
        if (!parent) {
            menu->setName("Parent: <root>");
        } else {
            linkToNode(menu->setName("Parent: %s [%s]", parent->getName(),
                                     ((const NodeTypeInfo*)parent->mType)->getName()),
                       parent);
        }
    } else {
        menu->setName("Parent: <none>");
    }
    page->addItem(menu);
}

// 0x80114DF0
void addTransformPage(NodePage* page)
{
    TransformNode* node = (TransformNode*)page->node;
    NodeList<Node*> children;
    for (FollowerNode* child = node->Transform::mFirstFollower; child; child = child->mNextFollower) {
        Node* entry = child;
        int len = strlen(child->getName());
        children.widen(len);
        children.push_back(entry);
    }
    addNodeList(page, "Children", children);
}

// 0x80115048
void addPSystemPage(NodePage* page)
{
    Node* node = page->node;
    const PSystemNodeDef* def = (const PSystemNodeDef*)node->mDef;
    ParticleSystem* system = ((PSystemNode*)node)->getParticleSystem();
    MenuItem* line;
    if (system) {
        ParticleRange* particles = &system->mParticles;
        line = page->addTextItem("Particles: %d active, %d alloc, %d max", particles->mEnd - particles->mBegin,
                                 particles->mStorageEnd - particles->mBegin, particles->mMax);
    } else {
        line = page->addTextItem("Particles: <missing system>");
    }
    setColors(line, 1);
    Node* renderer = def->mRenderer == -1 ? 0 : node->mGraph->getNode(def->mRenderer);
    MenuItem* menu = newSubmenu(1);
    if (renderer) {
        linkToNode(menu->setName("Particle Renderer: %s [%s]", renderer->getName(),
                                 ((const NodeTypeInfo*)renderer->mType)->getName()),
                   renderer);
    } else {
        menu->setName("Particle Renderer: <none>");
    }
    page->addItem(menu);
    NodeList<Node*> components;
    for (const int* pos = def->mComponents.begin(); pos != def->mComponents.begin() + def->mComponents.mCount; pos++) {
        Node* const component = node->mGraph->getNode(*pos);
        int len = strlen(component->getName());
        components.widen(len);
        components.push_back(component);
    }
    addNodeList(page, "Particle Components", components);
}

// 0x80115410
void addLevelSwitchPage(NodePage* page)
{
    // NON-MATCHING: the code matches, but it is emitted with the small functions.
    LevelSwitchNode* node = (LevelSwitchNode*)page->node;  // a levelSwitch node
    addHeading(page, "Cut Scene: %s", node->getCutScene() ? node->getCutScene() : "<none>");
    addHeading(page, "To Level: %s", node->getTargetLevel() ? node->getTargetLevel() : "<none>");
    addHeading(page, "To Location: %s", node->getTargetLocation() ? node->getTargetLocation() : "<none>");
}

// 0x8011551C
void fn_8011551C(NodePage* page)
{
    // NON-MATCHING: an if/else is laid out the other way round; 273 of 664 instructions differ
    // (ours has 1 fewer), starting before the call to MenuItem::addTextItem.
    Node* node = page->node;
    const NodeDef* nodeDef = node->mDef;
    const ExpressionNodeDef* def = (const ExpressionNodeDef*)nodeDef;
    const ExpressionDebug* dbg = (const ExpressionDebug*)relativeOrNull(&def->mDebugInfo);
    const ProgramHeader* prog = (const ProgramHeader*)def->mProgram.begin();
    MenuItem* it;
    int i;
    if (dbg) {
        it = page->addTextItem("MEL Expression:");
        setColors(it, 1);
        for (i = 0; i < dbg->mSourceLines.mCount; i++) {
            it->addTextItem("%s", relative(dbg->mSourceLines.begin() + i));
        }
    }

    int constCount = prog->getConstantCount();
    it = page->addTextItem("Constants : %d", constCount);
    setColors(it, 1);
    const float* consts = prog->getConstants();
    int digits = digitCount(constCount);
    for (i = 0; i < constCount; i++) {
        it->addTextItem("%-*d : %f", digits, i, consts[i]);
    }

    int varCount = prog->getVariableCount();
    it = page->addTextItem("Variables : %d", varCount);
    setColors(it, 1);
    const float* vars = ((ExpressionNode*)node)->mVariables;
    if (dbg) {
        int width = 0;
        for (int index = 0; index < varCount; index++) {
            int len = strlen(relative(dbg->mVariableNames.begin() + index));
            width = width < len ? len : width;
        }
        for (i = 0; i < varCount; i++) {
            it->addTextItem("%-*s : %f", width, relative(dbg->mVariableNames.begin() + i),
                            vars[i]);
        }
    } else {
        digits = digitCount(varCount);
        for (i = 0; i < varCount; i++) {
            it->addTextItem("$var%-*d : %f", digits, i, vars[i]);
        }
    }

    const unsigned char* code = prog->getCode();
    int len = def->mProgram.mCount - (int)((const char*)code - (const char*)prog);
    std::map<int, int> labels;
    for (int codePos = 0; codePos < len;) {
        int opcode = code[codePos++];
        if (opcode < 2) {
        } else if (opcode <= 7) {
            codePos++;
        } else if (opcode <= 10) {
            labels[codePos + (signed char)code[codePos]] = -1;
            codePos++;
        }
    }
    i = 0;
    for (std::map<int, int>::iterator l = labels.begin(); l != labels.end(); ++l) {
        l->second = i++;
    }

    it = page->addTextItem("Code : %d bytes", len);
    setColors(it, 1);
    for (int codePos = 0; codePos < len;) {
        std::map<int, int>::iterator l = labels.find(codePos);
        if (l != labels.end()) {
            MenuItem* label = it->addTextItem("_label_%d:", l->second);
            setColors(label, 7);
        }
        unsigned char opcode = code[codePos];
        int argPos = codePos + 1;
        switch (opcode) {
        case 2: {
            unsigned char arg = code[argPos];
            codePos += 2;
            it->addTextItem("[%2d] %s %d (%f)", 2, getOpcodeName(2), arg, consts[arg]);
            break;
        }
        case 3: {
            unsigned arg = code[argPos];
            codePos += 2;
            FixedString<0x20> name;
            name.format("input[%d]", arg);
            FixedString<0x40> desc;
            for (const MenuNodeLink* link = (const MenuNodeLink*)relativeOrNull(&nodeDef->mInputs); link;
                 link = (const MenuNodeLink*)relativeOrNull(&link->mNext)) {
                if (link->mTarget != -1 && !strcmp(name.mText, node->getAttributeName(link->mTarget))) {
                    Node* source = node->mGraph->getNode(link->mSourceNode);
                    desc.format("%s.%s", source->getName(),
                                     link->mSource == -1 ? "<special>" : source->getAttributeName(link->mSource));
                    break;
                }
            }
            it->addTextItem("[%2d] %s %d (%s)", opcode, getOpcodeName(3), arg, desc.mText[0] ? desc.mText : "<unknown>");
            break;
        }
        case 4:
        case 6: {
            unsigned arg = code[argPos];
            codePos += 2;
            FixedString<0x40> desc;
            FixedString<0x20> name;
            name.format("output[%d]", arg);
            for (int output = 0; output < nodeDef->mOutputCount; output++) {
                const MenuNodeLink* link = (const MenuNodeLink*)relativeOrNull(&nodeDef->mOutputs) + output;
                if (link->mSource != -1 && !strcmp(name.mText, node->getAttributeName(link->mSource))) {
                    Node* source = node->mGraph->getNode(link->mTargetNode);
                    desc.format("%s.%s", source->getName(),
                                     link->mTarget == -1 ? "<special>" : source->getAttributeName(link->mTarget));
                    break;
                }
            }
            it->addTextItem("[%2d] %s %d (%s)", opcode, getOpcodeName(opcode), arg, desc.mText[0] ? desc.mText : "<unknown>");
            break;
        }
        case 5:
        case 7: {
            unsigned arg = code[argPos];
            codePos += 2;
            if (dbg) {
                it->addTextItem("[%2d] %s %d (%s)", opcode, getOpcodeName(opcode), arg,
                                relative(dbg->mVariableNames.begin() + arg));
            } else {
                it->addTextItem("[%2d] %s %d ($var%d)", opcode, getOpcodeName(opcode), arg, arg);
            }
            break;
        }
        case 8:
        case 9:
        case 10: {
            codePos += 2;
            int off = code[argPos];
            int target = argPos + off;
            it->addTextItem("[%2d] %s %d (_label_%d)", opcode, getOpcodeName(opcode), off, labels[target]);
            break;
        }
        default:
            codePos = argPos;
            it->addTextItem("[%2d] %s", opcode, getOpcodeName(opcode));
            break;
        }
    }
}

// The platform node (elem/mud/platformnode.cpp): its surface name
class PlatformNode : public FollowerNode {
public:
    virtual const char* getSurfaceName();
};

// 0x80116D28
static void addPlatformPage(NodePage* page)
{
    Node* node = page->node;
    MenuItem* line = page->addTextItem("GroundType: %s", ((PlatformNode*)node)->getSurfaceName());
    setColors(line, 1);
}

// 0x80116BB8
void registerNodeTypePages()
{
    registerNodeTypePage("dag", addDagPage);
    registerNodeTypePage("transform", addTransformPage);
    registerNodeTypePage("platform", addPlatformPage);
    registerNodeTypePage("pSystem", addPSystemPage);
    registerNodeTypePage("levelSwitch", addLevelSwitchPage);
    registerNodeTypePage("expression", fn_8011551C);
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
