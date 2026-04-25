#ifndef BRIDGE_H
#define BRIDGE_H

#include "game_types.h"
#include <vector>
#include <memory>

class Player;
class Island;

class Bridge {
public:
    Bridge(int id, std::shared_ptr<Island> from, std::shared_ptr<Island> to);
    
    int getId() const { return id; }
    Player* getOwner() const { return owner; }
    void setOwner(Player* p) { owner = p; }
    bool isDestroyed() const { return destroyed; }
    void destroy() { destroyed = true; }
    const std::vector<Vec3>& getVertices() const { return vertices; }
    const std::vector<unsigned int>& getIndices() const { return indices; }
    
    void generateBridgeGeometry();
    
private:
    int id;
    std::shared_ptr<Island> fromIsland;
    std::shared_ptr<Island> toIsland;
    Player* owner;
    bool destroyed;
    std::vector<Vec3> vertices;
    std::vector<unsigned int> indices;
};

#endif
