#include "bridge.h"
#include "island.h"
#include <cmath>

Bridge::Bridge(int id, std::shared_ptr<Island> from, std::shared_ptr<Island> to)
    : id(id), fromIsland(from), toIsland(to), owner(nullptr), destroyed(false) {
    generateBridgeGeometry();
}

void Bridge::generateBridgeGeometry() {
    vertices.clear();
    indices.clear();
    
    if (!fromIsland || !toIsland) return;
    
    Vec3 p1 = fromIsland->getPosition();
    Vec3 p2 = toIsland->getPosition();
    
    Vec3 dir = p2 - p1;
    float length = std::sqrt(dir.x*dir.x + dir.z*dir.z);
    if (length < 0.001f) return;
    
    dir.x /= length; dir.y = 0.0f; dir.z /= length;
    Vec3 right(-dir.z, 0.0f, dir.x);
    
    float bridgeWidth = 3.0f;
    float bridgeHeight = 1.0f;
    float midY = (p1.y + p2.y) / 2.0f + 2.0f;
    
    Vec3 corners[8];
    for (int i = 0; i < 2; i++) {
        Vec3 base = (i == 0) ? p1 : p2;
        base.y = midY;
        corners[i * 4 + 0] = base + right * bridgeWidth + Vec3(0, bridgeHeight, 0);
        corners[i * 4 + 1] = base - right * bridgeWidth + Vec3(0, bridgeHeight, 0);
        corners[i * 4 + 2] = base - right * bridgeWidth + Vec3(0, -bridgeHeight, 0);
        corners[i * 4 + 3] = base + right * bridgeWidth + Vec3(0, -bridgeHeight, 0);
    }
    
    for (int i = 0; i < 8; i++) {
        vertices.push_back(corners[i]);
    }
    
    unsigned int faces[][6] = {
        {0, 1, 2, 0, 2, 3},
        {4, 5, 6, 4, 6, 7},
        {0, 4, 7, 0, 7, 3},
        {1, 5, 6, 1, 6, 2},
        {0, 1, 5, 0, 5, 4},
        {3, 2, 6, 3, 6, 7}
    };
    
    for (auto& face : faces) {
        for (int i = 0; i < 6; i++) {
            indices.push_back(face[i]);
        }
    }
}
