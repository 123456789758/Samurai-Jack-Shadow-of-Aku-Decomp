#line 2 "c:/ad/jack/src/elem/mud/nodemenu.cpp"
// The node graph debug menus: a page per node (its type, attributes, inputs and outputs, plus
// pages that other files register per node type), the list of a graph's nodes as a tree of their
// transforms, and the list of the loaded dynamic (effect) graphs. graph, node and nodeStack are real
// (asserts); the other names are made up.
#include "elem/macros.h"
#include <new>
#include <vector>
#include <hash_map>
#include <string.h>
#include "elem/mud/menus.h"
#include "elem/mud/nodemenu.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/transform.h"
#include "elem/mud/effectGraph.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/bent/debug.h"
#include "elem/bent/scratch.h"
#include "elem/fixedstring.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);

// A node type (elem/nodetypeinfo.cpp), seen through its base type, its first field
struct NodeTypeChain {
    /* 0x00 */ NodeTypeChain* mBase;
};

// What getDebugGraph returns: the source file and the nodes in source order
struct DebugGraph {
    /* 0x00 */ int mSource;  // the source file's name (self-relative)
    /* 0x04 */ int mNodeCount;
    /* 0x08 */ int mNodeOrder;  // their indices (u16s, self-relative)
};

// A node type (elem/nodetypeinfo.cpp)
class NodeTypeInfo {
public:
    const char* getName() const;
};
void registerNodeTypePages();  // registers the node types' pages (elem/mud/nodeinspector.cpp)

static inline const char* relative(const void* ptr)
{
    return (const char*)ptr + *(const int*)ptr;
}

static inline const char* relativeOrNull(const void* ptr)
{
    return *(const int*)ptr == 1 ? 0 : relative(ptr);
}

struct StringEqual {
    bool operator()(const char* left, const char* right) const { return strcmp(left, right) == 0; }
};

typedef std::hash_map<const char*, NodeTypePageFunc, std::hash<const char*>, StringEqual> TypePageMap;

// 0x80114578
// A callback: closes the page
static void closeNodePage(MenuItem* item, int unused)
{
    MenuPage* root = item->getRootPage();
    root->mStack->closePage(CountedRef<MenuPage>(root));
}

// 0x801145BC
// Opens a node's page
void openNodePage(MenuItem* item, Node* target)
{
    NodePage* page = (NodePage*)item->getPage();
    item->getRootPage()->mStack->openPage(
        CountedRef<MenuPage>(new NodePage(page->getGraph(), target)));
}

// 0x80114644
NodeGraph* NodePage::getGraph()
{
    return graph.get();
}

// 0x8011465C
// A NodeItem's callback: opens its node's page
static void openItemNode(MenuItem* clicked, int unused)
{
    NodeItem* item = (NodeItem*)clicked;
    if (!item->mGraph.get()) {
        item->setName("NodeGraph has vanished");
    } else {
        item->getRootPage()->mStack->openPage(CountedRef<MenuPage>(
            new NodePage(item->mGraph.get(), item->mNode)));
    }
}

// 0x8011470C
NodeItem::NodeItem(const NameBuffer& name, Node* target, NodeGraph* owner)
    : mNode(target), mGraph(owner)
{
    *(NameBuffer*)mName.mText = name;
    mCallback = openItemNode;
    mData = 0;
}

// 0x801147F4
NodeGraphItem::NodeGraphItem(NodeGraph* owner, const char* label) : mGraph(owner), mLabel(label)
{
    mData = 0;
    mCallback = toggleSubmenu;
    updateLabel();
}

// 0x801148AC
int NodeGraphItem::setOpen(int open)
{
    if (open) {
        open = addGraphItems();
    } else {
        clearItems();
    }
    updateLabel();
    return open;
}

// 0x801148FC
DynamicGraphsItem::DynamicGraphsItem()
{
    setName("Dynamic NodeGraph debug...");
    mData = 0;
    mCallback = toggleSubmenu;
}

// 0x80111AC4
// The node types' page functions, by type name
static TypePageMap& getTypePages()
{
    static TypePageMap pages(100);
    return pages;
}

// 0x80111B78
void NodePage::addTypePages(NodeTypeChain* type)
{
    if (type) {
        addTypePages(type->mBase);
        NodeTypePageFunc& addPage = getTypePages()[((const NodeTypeInfo*)type)->getName()];
        if (addPage) {
            addPage(this);
        }
    }
}

// 0x80111CAC
void registerNodeTypePage(const char* type, NodeTypePageFunc page)
{
    getTypePages()[type] = page;
}

// 0x80111DB8
NodePage::NodePage(NodeGraph* owner, Node* target) : graph(owner), node(target)
{
    ELEM_ASSERT(120, graph->getDebugGraph() != 0);
    static int registered = 0;
    if (!registered) {
        registerNodeTypePages();
        registered = 1;
    }
    setTitle(node->getName());
    mCloseData = 0;
    mCloseCallback = closeNodePage;
    MenuItem* typeLine = addTextItem("Node type: %s", ((const NodeTypeInfo*)node->mType)->getName());
    typeLine->mFixedColor = typeLine->mColor = 1;
    MenuItem* indexLine = addTextItem("Node index: %d", (unsigned short)node->mIndex);
    indexLine->mFixedColor = indexLine->mColor = 1;
    addTypePages((NodeTypeChain*)node->mType);
    addAttributeItems();
    addInputItems();
    addOutputItems();
}

// 0x80111F54
void NodePage::addAttributeItems()
{
    // NON-MATCHING: 96 of 162 instructions differ (ours has 8 fewer), starting before the call to
    // numAttributes.
    Node* current = node;
    int attrCount = current->numAttributes();
    const NodeStrings* strings = (const NodeStrings*)relativeOrNull(&current->mDef->mStrings);
    const int* pairs = strings ? (const int*)relativeOrNull(&strings->mPairs) : 0;
    unsigned stringCount = strings ? strings->mPairCount : 0;
    int width = 0;
    int i;
    for (i = 0; i < attrCount; i++) {
        int len = strlen(node->getAttributeName(i));
        if (width < len) {
            width = len;
        }
    }
    unsigned pair;
    for (pair = 0; pair < stringCount; pair++) {
        int len = strlen(relative(pairs + pair * 2));
        if (width < len) {
            width = len;
        }
    }

    MenuItem* item = new MenuItem;
    item->mFixedColor = item->mColor = 1;
    if (attrCount != 0) {
        item->setName("Attributes:");
        for (i = 0; i < attrCount; i++) {
            item->addTextItem("%-*s : %f", width, node->getAttributeName(i), node->mAttributes[i]);
        }
    } else {
        item->setName("Attributes: <none>");
    }
    addItem(item);

    item = new MenuItem;
    item->mFixedColor = item->mColor = 1;
    if (stringCount != 0) {
        item->setName("String Attributes:");
        for (pair = 0; pair < stringCount; pair++) {
            item->addTextItem("%-*s : %s", width, relative(pairs + pair * 2), relative(pairs + pair * 2 + 1));
        }
    } else {
        item->setName("String Attributes: <none>");
    }
    addItem(item);
}

// 0x801121DC
void NodePage::addInputItems()
{
    // NON-MATCHING: an if/else is laid out the other way round; 43 of 91 instructions differ,
    // starting before the call to __builtin_new.
    MenuItem* item = new MenuItem;
    item->mFixedColor = item->mColor = 1;
    const NodeDef* def = node->mDef;
    if (def->mInputs == 1) {
        item->setName("Inputs: <none>");
    } else {
        item->setName("Inputs:");
        for (const MenuNodeLink* link = (const MenuNodeLink*)relativeOrNull(&def->mInputs); link;
             link = (const MenuNodeLink*)relativeOrNull(&link->mNext)) {
            Node* src = graph.get()->getNode(link->mSourceNode);
            MenuItem* it = item->addTextItem("%s.%s -> %s", src->getName(),
                                                link->mSource == -1 ? "[special]" : src->getAttributeName(link->mSource),
                                                link->mTarget == -1 ? "[special]" : node->getAttributeName(link->mTarget));
            it->mData = (int)src;
            it->mCallback = (MenuCallback)openNodePage;
        }
    }
    addItem(item);
}

// 0x80112348
void NodePage::addOutputItems()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 62 of 116 instructions differ (ours has 4 more), starting before the call to
    // __builtin_new.
    MenuItem* item = new MenuItem;
    item->mFixedColor = item->mColor = 1;
    const NodeDef* def = node->mDef;
    unsigned count = def->mOutputCount;
    if (count == 0) {
        item->setName("Outputs: <none>");
    } else {
        item->setName("Outputs:");
        for (unsigned i = 0; count > i; i++) {
            const MenuNodeLink* link = (const MenuNodeLink*)relativeOrNull(&def->mOutputs) + i;
            Node* dst = graph.get()->getNode(link->mTargetNode);
            const char* sourceName = link->mSource == -1 ? "[special]" : node->getAttributeName(link->mSource);
            Node* target = graph.get()->getNodeAlt(link->mTargetNode);
            const char* targetName = target ? target->getName() : "NULL";
            const char* targetAttr = link->mTarget == -1 ? "[special]" : dst->getAttributeName(link->mTarget);
            MenuItem* it = item->addTextItem("%s -> %s.%s  %s", sourceName, targetName, targetAttr,
                                                relativeOrNull(&link->mCurve) ? "(curve)" : "(direct)");
            it->mData = (int)dst;
            it->mCallback = (MenuCallback)openNodePage;
        }
    }
    addItem(item);
}

// 0x80112508
void NodeGraphItem::updateLabel()
{
    // NON-MATCHING: the original has `subic. r3, r3, 0x1e` where ours has `subic. r0, r3, 0x1e`;
    // the original has `li r3, 0x0` where ours has `li r0, 0x0` near the call to getNodeCount.
    const char* src;
    if (mGraph.get()) {
        const DebugGraph* dbg = mGraph.get()->getDebugGraph();
        if (dbg) {
            const char* source = relative(&dbg->mSource);
            int skip = strlen(source) - 30;
            if (skip < 0) {
                skip = 0;
            }
            src = source + skip;
        } else {
            src = "unknown source";
        }
    } else {
        src = "deleted graph";
    }
    setName("%s [%s] %d nodes", mLabel.mText, src,
                !mGraph.get() ? -1 : mGraph.get()->getNodeCount());
}

// 0x801125F4
int NodeGraphItem::addGraphItems()
{
    // NON-MATCHING: 163 of 892 instructions differ (ours has 6 more), starting before the call to
    // strlcpy.
    if (!mGraph.get()) {
        return 0;
    }
    EffectGraph* effectGraph = (EffectGraph*)mGraph.get()->asEffectGraph();
    if (effectGraph) {
        FixedString<0x104> cells("<unknown>");
        if (g_sim && g_sim->renderer) {
            CellList ids(effectGraph->currentCells);
            if (ids.mData == ids.mEnd) {
                cells = "<none>";
            } else {
                cells = "";
                for (unsigned i = 0; i < ids.size(); i++) {
                    LevelCell* cell = ((CellPortalGraph*)g_sim->renderer->cellGraph)->getCell(ids[i].mIndex);
                    if (cell) {
                        cells += cell->mName.mText;
                        cells += " ";
                    } else {
                        cells += " <0>";
                    }
                }
            }
        }
        MenuItem* it = new MenuItem;
        it->setName("Dynamic cells: %s", cells.mText);
        it->mFixedColor = it->mColor = 7;
        addItem(it);
    }

    int count = mGraph.get()->getNodeCount();
    if (count == 0) {
        MenuItem* it = new MenuItem;
        it->setName("Node graph is empty");
        addItem(it);
    } else {
        const DebugGraph* dbg = mGraph.get()->getDebugGraph();
        if (dbg) {
            // The nodes in source order, as a tree of the transforms they follow
            std::vector<MenuItem*> menus;
            menus.push_back(this);
            std::vector<Node*> nodeStack;
            nodeStack.push_back(0);
            int i;
            for (i = 0; (int)(dbg->mNodeCount) > i; i++) {
                short id = ((const unsigned short*)relative(&dbg->mNodeOrder))[i];
                FollowerNode* node =
                    (FollowerNode*)mGraph.get()->getNode(id)->asFollower();
                ELEM_ASSERT(362, node);
                Node* parent = node->mTransform ? (Node*)node->mTransform->getFollowedNode() : 0;
                while (nodeStack.back() != parent) {
                    menus.back()->sortItems();
                    menus.back()->highlight(0);
                    menus.pop_back();
                    nodeStack.pop_back();
                    ELEM_ASSERT(371, !nodeStack.empty());
                }
                Node* found = mGraph.get()->getNodeAlt(id);
                NodeItem* item =
                    new NodeItem(found ? found->getName() : "NULL", node, mGraph.get());
                menus.back()->addItem(item);
                menus.push_back(item);
                nodeStack.push_back(node);
            }
            while (nodeStack.back() != 0) {
                menus.back()->sortItems();
                menus.back()->highlight(0);
                menus.pop_back();
                nodeStack.pop_back();
                ELEM_ASSERT(385, !nodeStack.empty());
            }

            // The nodes that aren't in the tree
            for (i = 0; i < count; i++) {
                Node* node = mGraph.get()->getNode(i);
                if (!node->asFollower()) {
                    Node* found = mGraph.get()->getNodeAlt(i);
                    addItem(new NodeItem(found ? found->getName() : "NULL", node,
                                                   mGraph.get()));
                }
            }
            sortItemRange(mGraph.get()->asEffectGraph() != 0, mItems.size());
        } else {
            addTextItem("Debug info not present");
        }
    }
    return 1;
}

// 0x801133CC
int DynamicGraphsItem::setOpen(int open)
{
    // NON-MATCHING: 28 of 103 instructions differ, starting before the call to
    // MenuItem::setName.
    if (open) {
        int count = g_sim->fxGraphs.size();
        setName("Select a dynamic nodegraph: %d total", count);
        if (count == 0) {
            addTextItem("No dynamic nodegraphs loaded");
        } else {
            for (int i = 0; i < count;) {
                EffectGraph* graph = g_sim->fxGraphs[i++];
                FixedString<100> name;
                name.format("%d: Graph 0x%p", i, graph);
                addItem(new NodeGraphItem(graph, name.mText));
            }
        }
    } else {
        clearItems();
        setName("Dynamic NodeGraph debug...");
    }
    return open;
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
