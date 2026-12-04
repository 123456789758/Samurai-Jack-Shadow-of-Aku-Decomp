#ifndef GAME_PATH_H
#define GAME_PATH_H
// The file name is made up (the original's isn't known).
// A set of points registered by name (game/path.cpp): the paths that the enemies'
// behaviours follow (the critter generators are ones). The names are made up, and the unmatched
// functions keep their address names.
#include "elem/bent/vecmath.h"
#include "elem/mud/cellposition.h"


class Path {
public:
    virtual int getPointCount() = 0;  // how many
    virtual CellPosition fn_8009F438(int i) = 0;  // one
    virtual ~Path();
    void registerPath(const char* name);  // registers it under that name
    void unregisterPath();  // unregisters it
};

Path* findPath(const char* name);  // the one registered under that name

#endif
