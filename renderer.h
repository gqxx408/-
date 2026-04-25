#ifndef RENDERER_H
#define RENDERER_H

#include "game.h"
#include <string>
#include <map>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

struct Matrix4 {
    float data[16];
    Matrix4();
    static Matrix4 perspective(float fov, float aspect, float zNear, float zFar);
    static Matrix4 lookAt(float ex, float ey, float ez, float cx, float cy, float cz, float ux, float uy, float uz);
    static Matrix4 translate(float x, float y, float z);
    static Matrix4 scale(float x, float y, float z);
};

class Renderer {
public:
    Renderer(int w, int h, const std::string& title);
    ~Renderer();
    
    bool init();
    void cleanup();
    
    void beginFrame();
    void renderGame(Game* game);
    void endFrame();
    
    GLFWwindow* getWindow() const { return window; }
    int getWidth() const { return width; }
    int getHeight() const { return height; }
    
    void setCameraAngles(float ax, float ay) { camAngleX = ax; camAngleY = ay; updateCamera(); }
    void setCameraDistance(float d) { camDist = d; updateCamera(); }
    
    void rotateCamera(float dx, float dy);
    void zoomCamera(float dz);
    void panCamera(float dx, float dy);
    
    bool shouldClose() const;
    void pollEvents();
    void swapBuffers();
    
    void setFPS(float fps) { lastFPS = fps; }

private:
    void buildShaders();
    void buildWaterMesh();
    void buildSkyMesh();
    void buildTreeMesh();
    
    void renderSky();
    void renderWater();
    void renderIslands(Game* game);
    void renderTrees(Game* game);
    void renderBridges(Game* game);
    void renderResources(Game* game);
    void renderUI(Game* game);
    
    void drawTextLine(const std::string& text, int x, int y, float r, float g, float b);
    GLuint compileShader(GLenum type, const std::string& src);
    GLuint linkProgram(GLuint vs, GLuint fs);
    
    void updateCamera();
    
    int width, height;
    GLFWwindow* window;
    std::string title;
    
    float camAngleX, camAngleY, camDist;
    float camEyeX, camEyeY, camEyeZ;
    float camCenterX, camCenterY, camCenterZ;
    
    float lightX, lightY, lightZ;
    float projMat[16], viewMat[16];
    
    GLuint islandProg, waterProg, skyProg, uiProg, treeProg;
    GLuint waterVAO, waterEBO;
    unsigned int waterCount;
    GLuint skyVAO, skyEBO;
    unsigned int skyCount;
    GLuint textVAO, textVBO;
    GLuint treeTrunkVAO, treeTrunkEBO, treeTrunkCount;
    GLuint treeFoliageVAO, treeFoliageEBO, treeFoliageCount;
    
    std::map<int, GLuint> charVAOs;
    
    float lastFPS;
    float globalTime;
};

#endif
