#ifndef ISLAND_H
#define ISLAND_H

#include "game_types.h"
#include <vector>
#include <string>
#include <map>
#include <memory>
#include <random>
#include <cmath>

class Player;

class Island {
public:
    Island(int id, const Vec3& pos);
    
    int getId() const { return id; }
    const Vec3& getPosition() const { return position; }
    Player* getOwner() const { return owner; }
    void setOwner(Player* p) { owner = p; }
    int getDefensePower() const { return defensePower; }
    const std::map<ResourceType, int>& getResources() const { return resources; }
    
    void generateIrregularShape();
    const std::vector<Vec3>& getVertices() const { return vertices; }
    const std::vector<unsigned int>& getIndices() const { return indices; }
    const std::vector<Vec3>& getNormals() const { return normals; }
    
    Color getColor() const;
    void updateDefensePower();
    int addResource(ResourceType type, int amount);
    int getResourceAmount(ResourceType type) const;
    std::string getResourceName(ResourceType type) const;
    
private:
    int id;
    Vec3 position;
    Player* owner;
    int defensePower;
    std::map<ResourceType, int> resources;
    std::vector<Vec3> vertices;
    std::vector<Vec3> normals;
    std::vector<unsigned int> indices;
    
    float sampleHeight(float x, float z) const;
};

#endif
