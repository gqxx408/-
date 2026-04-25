#include "island.h"
#include "player.h"

Island::Island(int id, const Vec3& pos)
    : id(id), position(pos), owner(nullptr), defensePower(0) {
    generateIrregularShape();
}

void Island::generateIrregularShape() {
    vertices.clear();
    indices.clear();
    normals.clear();
    
    int segments = 16;
    float radius = 12.0f;
    float noiseFreq = 3.0f;
    float noiseAmp = 3.0f;
    
    std::mt19937 gen(id * 1337);
    std::uniform_real_distribution<float> noise(0.0f, 1.0f);
    
    std::vector<float> edgeNoise(segments + 1);
    for (int i = 0; i <= segments; i++) {
        edgeNoise[i] = noise(gen) * 2.0f - 1.0f;
    }
    
    for (int z = 0; z <= segments; z++) {
        for (int x = 0; x <= segments; x++) {
            float nx = (float)x / segments * 2.0f - 1.0f;
            float nz = (float)z / segments * 2.0f - 1.0f;
            float dist = std::sqrt(nx * nx + nz * nz);
            
            float angle = std::atan2(nz, nx);
            float noiseVal = 0.0f;
            for (int n = 0; n <= segments; n++) {
                float na = (float)n / segments * 2.0f * 3.14159f;
                float diff = angle - na;
                while (diff > 3.14159f) diff -= 2.0f * 3.14159f;
                while (diff < -3.14159f) diff += 2.0f * 3.14159f;
                float w = std::exp(-diff * diff * 2.0f);
                noiseVal += edgeNoise[n] * w;
            }
            
            float edgeRadius = radius + noiseVal * noiseAmp;
            float edgeFactor = 1.0f - std::max(0.0f, dist - 0.8f) / 0.2f;
            edgeFactor = std::max(0.0f, std::min(1.0f, edgeFactor));
            
            float h = sampleHeight(nx * radius, nz * radius);
            h = (dist < 0.9f) ? h : h * std::max(0.0f, (1.0f - dist) / 0.1f);
            
            vertices.push_back(Vec3(
                position.x + nx * edgeRadius * edgeFactor,
                h,
                position.z + nz * edgeRadius * edgeFactor
            ));
        }
    }
    
    for (int z = 0; z < segments; z++) {
        for (int x = 0; x < segments; x++) {
            unsigned int row1 = z * (segments + 1) + x;
            unsigned int row2 = row1 + (segments + 1);
            
            if (z % 2 == 0) {
                indices.push_back(row1);
                indices.push_back(row1 + 1);
                indices.push_back(row2);
                
                indices.push_back(row1 + 1);
                indices.push_back(row2 + 1);
                indices.push_back(row2);
            } else {
                indices.push_back(row1);
                indices.push_back(row2);
                indices.push_back(row2 + 1);
                
                indices.push_back(row1);
                indices.push_back(row2 + 1);
                indices.push_back(row1 + 1);
            }
        }
    }
    
    normals.resize(vertices.size(), Vec3(0.0f, 1.0f, 0.0f));
    
    for (size_t i = 0; i < indices.size(); i += 3) {
        unsigned int i0 = indices[i];
        unsigned int i1 = indices[i + 1];
        unsigned int i2 = indices[i + 2];
        
        Vec3 v0 = vertices[i0];
        Vec3 v1 = vertices[i1];
        Vec3 v2 = vertices[i2];
        
        Vec3 e1 = v1 - v0;
        Vec3 e2 = v2 - v0;
        
        Vec3 normal;
        normal.x = e1.y * e2.z - e1.z * e2.y;
        normal.y = e1.z * e2.x - e1.x * e2.z;
        normal.z = e1.x * e2.y - e1.y * e2.x;
        
        float len = std::sqrt(normal.x*normal.x + normal.y*normal.y + normal.z*normal.z);
        if (len > 0.0001f) {
            normal.x /= len; normal.y /= len; normal.z /= len;
        }
        
        normals[i0] = normal;
        normals[i1] = normal;
        normals[i2] = normal;
    }
    
    for (auto& res : resources) {
        if (res.second > 0) {
            defensePower += res.second / 10;
        }
    }
}

float Island::sampleHeight(float x, float z) const {
    float h = 0.0f;
    h += std::sin(x * 0.3f) * 2.0f;
    h += std::cos(z * 0.4f) * 1.5f;
    h += std::sin((x + z) * 0.2f) * 1.0f;
    h += std::cos(x * 0.5f + z * 0.3f) * 0.8f;
    h = std::max(0.0f, h);
    return h;
}

Color Island::getColor() const {
    if (!owner) {
        return Color(0.2f, 0.6f, 0.2f);
    }
    if (owner->isHumanPlayer()) {
        return Color(0.2f, 0.5f, 0.9f);
    }
    return Color(0.9f, 0.3f, 0.2f);
}

void Island::updateDefensePower() {
    defensePower = 10;
    for (const auto& res : resources) {
        if (res.second > 0) {
            defensePower += res.second / 10;
        }
    }
}

int Island::addResource(ResourceType type, int amount) {
    resources[type] += amount;
    updateDefensePower();
    return resources[type];
}

int Island::getResourceAmount(ResourceType type) const {
    auto it = resources.find(type);
    if (it != resources.end()) return it->second;
    return 0;
}

std::string Island::getResourceName(ResourceType type) const {
    switch (type) {
        case ResourceType::OIL: return "石油";
        case ResourceType::IRON: return "铁矿";
        case ResourceType::URANIUM: return "铀矿";
        case ResourceType::RARE_EARTH: return "稀土";
        case ResourceType::GOLD: return "金矿";
        case ResourceType::COAL: return "煤矿";
        default: return "未知";
    }
}
