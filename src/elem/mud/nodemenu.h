#ifndef ELEM_MUD_NODEMENU_H
#define ELEM_MUD_NODEMENU_H
// The file name is made up (the original's isn't known).
// The node graph debug menus (elem/mud/nodemenu.cpp). The pages of the node types are in
// elem/mud/nodeinspector.cpp; jackmain/debugmenu.cpp's debug menu holds the graph items.
// NodePage::graph is real (an assert); the other names are made up.
#include <string.h>
#include "elem/mud/menus.h"

class Node;
class NodeGraph;
struct NodeTypeChain;

// A name, copied from a string (or empty for none)
struct NameBuffer {
    NameBuffer(const char* text)
    {
        if (text) {
            strlcpy(mText, text, sizeof(mText));
        } else {
            mText[0] = 0;
        }
    }

    /* 0x00 */ char mText[0x64];
};

// A node's page: its type, attributes, inputs and outputs, then the pages registered for its type
class NodePage : public MenuPage {
public:
    // 0x80114010: the implicit destructor
    NodePage(NodeGraph* owner, Node* target);
    void addTypePages(NodeTypeChain* type);  // those of the type's bases first
    void addAttributeItems();  // attributes
    void addInputItems();  // inputs
    void addOutputItems();  // outputs
    NodeGraph* getGraph();

    /* 0x000 MenuPage */
    /* 0x178 */ WeakRef<NodeGraph> graph;  // real (assert)
    /* 0x180 */ Node* node;
};

typedef void (*NodeTypePageFunc)(NodePage* page);  // adds a node type's lines to a page

void registerNodeTypePage(const char* type, NodeTypePageFunc page);
void openNodePage(MenuItem* item, Node* target);  // a callback: the node is the data

// An item that opens a node's page
class NodeItem : public MenuItem {
public:
    // 0x80114218: the implicit destructor
    NodeItem(const NameBuffer& name, Node* target, NodeGraph* owner);

    /* 0x00 MenuItem */
    /* 0x98 */ Node* mNode;
    /* 0x9C */ WeakRef<NodeGraph> mGraph;
};

// An item whose submenu lists a graph's nodes
class NodeGraphItem : public MenuItem {
public:
    // 0x8011434C: the implicit destructor
    NodeGraphItem(NodeGraph* owner, const char* label);
    virtual int setOpen(int open);
    void updateLabel();  // sets the name
    int addGraphItems();   // adds the nodes

    /* 0x00 MenuItem */
    /* 0x98 */ WeakRef<NodeGraph> mGraph;
    /* 0xA0 */ NameBuffer mLabel;
};

// An item whose submenu lists the dynamic graphs
class DynamicGraphsItem : public MenuItem {
public:
    // 0x80114480: the implicit destructor
    DynamicGraphsItem();
    virtual int setOpen(int open);
};

// NodeLink (elem/mud/nodegraph.cpp), read with signed attribute indices
struct MenuNodeLink {
    /* 0x00 */ float mScale;  // before the curve
    /* 0x04 */ int mCurve;  // self-relative, 1 for none
    /* 0x08 */ float mOutputScale;  // after it
    /* 0x0C */ signed char mSource;  // the attribute, or -1
    /* 0x0D */ signed char mTarget;  // the attribute, or -1
    /* 0x0E */ short unkE;
    /* 0x10 */ short mSourceNode;
    /* 0x12 */ short mTargetNode;
    /* 0x14 */ int mNext;  // the target's next input (self-relative, 1 for none)
};

#endif
