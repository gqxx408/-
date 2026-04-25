#include "renderer.h"
#include "island.h"
#include "bridge.h"
#include "player.h"
#include <iostream>
#include <sstream>
#include <cstring>
#include <algorithm>
#include <cmath>

// Use global math functions for TDM-GCC compatibility
using std::tan;
using std::sqrt;
using std::sin;
using std::cos;

// ========== Matrix4 ==========
Matrix4::Matrix4() { std::memset(data, 0, sizeof(data)); data[0]=data[5]=data[10]=data[15]=1.0f; }

Matrix4 Matrix4::perspective(float fov, float aspect, float zNear, float zFar) {
    Matrix4 m;
    float f = 1.0f / tan(fov * 0.5f);
    m.data[0] = f / aspect;
    m.data[5] = f;
    m.data[10] = (zFar + zNear) / (zNear - zFar);
    m.data[11] = -1.0f;
    m.data[14] = 2.0f * zFar * zNear / (zNear - zFar);
    m.data[15] = 0.0f;
    return m;
}

Matrix4 Matrix4::lookAt(float ex, float ey, float ez, float cx, float cy, float cz, float ux, float uy, float uz) {
    float fx = cx-ex, fy = cy-ey, fz = cz-ez;
    float fl = sqrt(fx*fx+fy*fy+fz*fz);
    fx/=fl; fy/=fl; fz/=fl;
    float sx = fy*uz - fz*uy, sy = fz*ux - fx*uz, sz = fx*uy - fy*ux;
    float sl = sqrt(sx*sx+sy*sy+sz*sz);
    if(sl>0.0001f){sx/=sl;sy/=sl;sz/=sl;}
    float uux = sy*fz - sz*fy, uuy = sz*fx - sx*fz, uuz = sx*fy - sy*fx;
    Matrix4 m;
    m.data[0]=sx; m.data[4]=sy; m.data[8]=sz;
    m.data[1]=uux; m.data[5]=uuy; m.data[9]=uuz;
    m.data[2]=-fx; m.data[6]=-fy; m.data[10]=-fz;
    m.data[12]=-(sx*ex+sy*ey+sz*ez);
    m.data[13]=-(uux*ex+uuy*ey+uuz*ez);
    m.data[14]=fx*ex+fy*ey+fz*ez;
    m.data[15]=1.0f;
    return m;
}

Matrix4 Matrix4::translate(float x, float y, float z) {
    Matrix4 m; m.data[12]=x; m.data[13]=y; m.data[14]=z; return m;
}

Matrix4 Matrix4::scale(float x, float y, float z) {
    Matrix4 m; m.data[0]=x; m.data[5]=y; m.data[10]=z; return m;
}

// ========== Renderer ==========
static const char* ISLAND_VS = R"glsl(#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
uniform mat4 model, view, projection;
uniform float time;
out vec3 FragPos, Normal;
out float Height;
void main(){
    vec4 worldPos = model * vec4(aPos,1.0);
    FragPos = worldPos.xyz;
    Normal = mat3(transpose(inverse(model))) * aNormal;
    Height = worldPos.y;
    gl_Position = projection * view * worldPos;
})glsl";

static const char* ISLAND_FS = R"glsl(#version 330 core
in vec3 FragPos, Normal;
in float Height;
uniform vec4 objColor;
uniform vec3 lightPos, viewPos;
uniform float time;
out vec4 FragColor;

vec3 getTerrainColor(float h, float dist){
    if(dist > 0.85){
        return vec3(0.92, 0.82, 0.55);
    }
    if(h < 1.5){
        return mix(vec3(0.22, 0.55, 0.22), vec3(0.3, 0.65, 0.25), h/1.5);
    }
    if(h < 4.0){
        return mix(vec3(0.3, 0.65, 0.25), vec3(0.4, 0.5, 0.35), (h-1.5)/2.5);
    }
    if(h < 7.0){
        return mix(vec3(0.4, 0.5, 0.35), vec3(0.45, 0.45, 0.4), (h-4.0)/3.0);
    }
    return mix(vec3(0.45, 0.45, 0.4), vec3(0.9, 0.9, 0.92), min((h-7.0)/2.0, 1.0));
}

void main(){
    float dist = length(FragPos.xz - lightPos.xz) / 150.0;
    vec3 terrainColor = getTerrainColor(Height, dist);
    terrainColor = mix(terrainColor, objColor.rgb, 0.3);
    
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm,lightDir),0.0);
    
    float ambientStrength = 0.3;
    vec3 ambient = terrainColor * ambientStrength;
    vec3 diffuse = terrainColor * diff * 0.7;
    
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir,reflectDir),0.0), 48.0);
    vec3 specular = vec3(0.35) * spec;
    
    float fogFactor = clamp(dist * 1.8, 0.0, 1.0);
    vec3 fogColor = vec3(0.72, 0.86, 0.95);
    
    vec3 finalColor = ambient + diffuse + specular;
    finalColor = mix(finalColor, fogColor, fogFactor);
    
    FragColor = vec4(finalColor, 1.0);
})glsl";

static const char* TREE_VS = R"glsl(#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
uniform mat4 model, view, projection;
out vec3 FragPos, Normal;
void main(){
    FragPos = vec3(model * vec4(aPos,1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    gl_Position = projection * view * vec4(FragPos,1.0);
})glsl";

static const char* TREE_FS = R"glsl(#version 330 core
in vec3 FragPos, Normal;
uniform vec3 treeColor;
uniform vec3 lightPos, viewPos;
out vec4 FragColor;
void main(){
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm,lightDir),0.0);
    vec3 ambient = treeColor * 0.3;
    vec3 diffuse = treeColor * diff * 0.7;
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir,reflectDir),0.0), 32.0);
    vec3 specular = vec3(0.3) * spec;
    FragColor = vec4(ambient + diffuse + specular, 1.0);
})glsl";

static const char* WATER_VS = R"glsl(#version 330 core
layout(location=0) in vec3 aPos;
uniform mat4 model, view, projection;
uniform float time;
out vec3 FragPos; out vec2 UV;
void main(){
    vec3 p = aPos;
    p.y += sin(p.x*0.15+time)*0.25 + cos(p.z*0.12+time*0.7)*0.18;
    FragPos = vec3(model*vec4(p,1.0));
    UV = p.xz*0.012;
    gl_Position = projection*view*vec4(FragPos,1.0);
})glsl";

static const char* WATER_FS = R"glsl(#version 330 core
in vec3 FragPos; in vec2 UV;
uniform vec3 lightPos, viewPos;
uniform float time;
out vec4 FragColor;
void main(){
    vec3 wc = vec3(0.0,0.35,0.65);
    vec3 dc = vec3(0.0,0.15,0.4);
    float w = sin(UV.x*18.0+time)*cos(UV.y*18.0+time*0.65);
    w = w*0.5+0.5;
    vec3 c = mix(dc,wc,w);
    vec3 vd = normalize(viewPos-FragPos);
    vec3 ld = normalize(lightPos-FragPos);
    vec3 rd = reflect(-ld,vec3(0,1,0));
    float s = pow(max(dot(vd,rd),0.0),96.0);
    c += vec3(0.6)*s;
    FragColor = vec4(c,0.75);
})glsl";

static const char* SKY_VS = R"glsl(#version 330 core
layout(location=0) in vec3 aPos;
uniform mat4 view, projection;
out vec3 Dir;
void main(){
    Dir = aPos;
    mat4 rot = mat4(mat3(view));
    gl_Position = (projection*rot*vec4(aPos,1.0)).xyww;
})glsl";

static const char* SKY_FS = R"glsl(#version 330 core
in vec3 Dir;
out vec4 FragColor;
void main(){
    vec3 d = normalize(Dir);
    float t = (d.y+1.0)*0.5;
    vec3 top = vec3(0.25,0.5,0.95);
    vec3 bot = vec3(0.7,0.85,1.0);
    vec3 c = mix(bot,top,t);
    vec3 sd = normalize(vec3(0.6,0.35,0.5));
    float sdot = max(dot(d,sd),0.0);
    c += vec3(1.0,0.9,0.6)*pow(sdot,256.0);
    c += vec3(1.0,0.85,0.5)*pow(sdot,8.0)*0.25;
    FragColor = vec4(c,1.0);
})glsl";

static const char* TEXT_VS = R"glsl(#version 330 core
layout(location=0) in vec2 aPos;
uniform mat4 projection;
out vec2 TexUV;
void main(){
    gl_Position = projection * vec4(aPos,0.0,1.0);
    TexUV = aPos*0.5+0.5;
})glsl";

static const char* TEXT_FS = R"glsl(#version 330 core
in vec2 TexUV;
uniform vec4 textColor;
out vec4 FragColor;
void main(){
    FragColor = textColor;
})glsl";

Renderer::Renderer(int w, int h, const std::string& t)
    : width(w), height(h), title(t),
      camAngleX(0.5f), camAngleY(0.7f), camDist(130.0f),
      camEyeX(0), camEyeY(60), camEyeZ(100),
      camCenterX(0), camCenterY(0), camCenterZ(0),
      lightX(50), lightY(80), lightZ(50),
      islandProg(0), waterProg(0), skyProg(0), uiProg(0),
      waterVAO(0), waterEBO(0), waterCount(0),
      skyVAO(0), skyEBO(0), skyCount(0),
      textVAO(0), textVBO(0),
      lastFPS(0), globalTime(0) {
    window = nullptr;
    std::memset(projMat, 0, sizeof(projMat));
    std::memset(viewMat, 0, sizeof(viewMat));
}

Renderer::~Renderer() { cleanup(); }

bool Renderer::init() {
    if(!glfwInit()) return false;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    window = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
    if(!window){ glfwTerminate(); return false; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glewExperimental = GL_TRUE;
    if(glewInit()!=GLEW_OK){ glfwTerminate(); return false; }
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    buildShaders();
    buildWaterMesh();
    buildSkyMesh();
    {
        float verts[] = { -1,-1, 1,-1, 1,1, -1,-1, 1,1, -1,1 };
        glGenVertexArrays(1, &textVAO);
        glGenBuffers(1, &textVBO);
        glBindVertexArray(textVAO);
        glBindBuffer(GL_ARRAY_BUFFER, textVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);
    }
    updateCamera();
    const GLubyte* r = glGetString(GL_RENDERER);
    const GLubyte* v = glGetString(GL_VERSION);
    std::cout << "GPU: " << (r?(const char*)r:"N/A") << std::endl;
    std::cout << "OpenGL: " << (v?(const char*)v:"N/A") << std::endl;
    return true;
}

void Renderer::cleanup() {
    if(islandProg) glDeleteProgram(islandProg);
    if(waterProg) glDeleteProgram(waterProg);
    if(skyProg) glDeleteProgram(skyProg);
    if(uiProg) glDeleteProgram(uiProg);
    if(waterVAO) glDeleteVertexArrays(1,&waterVAO);
    if(waterEBO) glDeleteBuffers(1,&waterEBO);
    if(skyVAO) glDeleteVertexArrays(1,&skyVAO);
    if(skyEBO) glDeleteBuffers(1,&skyEBO);
    if(textVAO) glDeleteVertexArrays(1,&textVAO);
    if(textVBO) glDeleteBuffers(1,&textVBO);
    if(window){ glfwDestroyWindow(window); glfwTerminate(); }
}

void Renderer::buildShaders() {
    islandProg = linkProgram(compileShader(GL_VERTEX_SHADER, ISLAND_VS), compileShader(GL_FRAGMENT_SHADER, ISLAND_FS));
    waterProg = linkProgram(compileShader(GL_VERTEX_SHADER, WATER_VS), compileShader(GL_FRAGMENT_SHADER, WATER_FS));
    skyProg = linkProgram(compileShader(GL_VERTEX_SHADER, SKY_VS), compileShader(GL_FRAGMENT_SHADER, SKY_FS));
    uiProg = linkProgram(compileShader(GL_VERTEX_SHADER, TEXT_VS), compileShader(GL_FRAGMENT_SHADER, TEXT_FS));
}

GLuint Renderer::compileShader(GLenum type, const std::string& src) {
    GLuint s = glCreateShader(type);
    const char* p = src.c_str();
    glShaderSource(s,1,&p,nullptr);
    glCompileShader(s);
    GLint ok; glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
    if(!ok){
        char log[512]; glGetShaderInfoLog(s,512,nullptr,log);
        std::cerr << "Shader error: " << log << std::endl;
    }
    return s;
}

GLuint Renderer::linkProgram(GLuint vs, GLuint fs) {
    if(!vs||!fs) return 0;
    GLuint p = glCreateProgram();
    glAttachShader(p,vs); glAttachShader(p,fs);
    glLinkProgram(p);
    GLint ok; glGetProgramiv(p,GL_LINK_STATUS,&ok);
    if(!ok){
        char log[512]; glGetProgramInfoLog(p,512,nullptr,log);
        std::cerr << "Link error: " << log << std::endl;
    }
    glDeleteShader(vs); glDeleteShader(fs);
    return p;
}

void Renderer::buildWaterMesh() {
    float sz=250.0f; int seg=30;
    std::vector<float> v;
    std::vector<unsigned int> idx;
    for(int z=0;z<=seg;z++) for(int x=0;x<=seg;x++){
        float px=(float)x/seg*sz*2.0f-sz, pz=(float)z/seg*sz*2.0f-sz;
        v.push_back(px); v.push_back(-1.0f); v.push_back(pz);
    }
    for(int z=0;z<seg;z++) for(int x=0;x<seg;x++){
        unsigned int r1=z*(seg+1)+x, r2=r1+seg+1;
        idx.push_back(r1); idx.push_back(r2); idx.push_back(r1+1);
        idx.push_back(r1+1); idx.push_back(r2); idx.push_back(r2+1);
    }
    glGenVertexArrays(1,&waterVAO); glGenBuffers(1,&waterEBO);
    glBindVertexArray(waterVAO);
    GLuint vb; glGenBuffers(1,&vb);
    glBindBuffer(GL_ARRAY_BUFFER,vb);
    glBufferData(GL_ARRAY_BUFFER,v.size()*sizeof(float),v.data(),GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,0,0); glEnableVertexAttribArray(0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,waterEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,idx.size()*sizeof(unsigned int),idx.data(),GL_STATIC_DRAW);
    waterCount=(unsigned int)idx.size();
    glBindVertexArray(0); glDeleteBuffers(1,&vb);
}

void Renderer::buildSkyMesh() {
    float s=1.0f;
    float v[]={-s,s,-s, s,s,-s, s,s,s, -s,s,s, -s,-s,s, s,-s,s, s,-s,-s, -s,-s,-s};
    unsigned int idx[]={0,1,2,0,2,3,5,4,7,5,7,6,4,0,3,4,3,7,1,5,6,1,6,2,3,2,6,3,6,7,4,5,1,4,1,0};
    glGenVertexArrays(1,&skyVAO); glGenBuffers(1,&skyEBO);
    glBindVertexArray(skyVAO);
    GLuint vb; glGenBuffers(1,&vb);
    glBindBuffer(GL_ARRAY_BUFFER,vb);
    glBufferData(GL_ARRAY_BUFFER,sizeof(v),v,GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,0,0); glEnableVertexAttribArray(0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,skyEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof(idx),idx,GL_STATIC_DRAW);
    skyCount=36;
    glBindVertexArray(0); glDeleteBuffers(1,&vb);
}

void Renderer::updateCamera() {
    camEyeX = camDist * sin(camAngleX) * cos(camAngleY);
    camEyeY = camDist * sin(camAngleY);
    camEyeZ = camDist * cos(camAngleX) * cos(camAngleY);
    camCenterX = 0; camCenterY = 0; camCenterZ = 0;
}

void Renderer::rotateCamera(float dx, float dy) {
    camAngleX += dx*0.005f;
    camAngleY += dy*0.005f;
    camAngleY = std::max(0.15f,std::min(1.5f,camAngleY));
    updateCamera();
}

void Renderer::zoomCamera(float dz) {
    camDist -= dz*8.0f;
    camDist = std::max(30.0f,std::min(250.0f,camDist));
    updateCamera();
}

void Renderer::panCamera(float dx, float dy) {
    float sp=0.5f;
    Vec3 right(cos(camAngleX),0,-sin(camAngleX));
    camCenterX += right.x*(-dx*sp) + dx*0.3f;
    camCenterZ += right.z*(-dx*sp);
    camCenterY += dy*sp;
    updateCamera();
}

void Renderer::beginFrame() {
    glClearColor(0.53f,0.8f,0.92f,1.0f);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    globalTime = (float)glfwGetTime();
    float aspect = (float)width/(float)height;
    Matrix4 p = Matrix4::perspective(60.0f*3.14159f/180.0f, aspect, 0.5f, 500.0f);
    Matrix4 v = Matrix4::lookAt(camEyeX,camEyeY,camEyeZ, camCenterX,camCenterY,camCenterZ, 0,1,0);
    std::memcpy(projMat,p.data,sizeof(p.data));
    std::memcpy(viewMat,v.data,sizeof(v.data));
}

void Renderer::endFrame() { swapBuffers(); }

void Renderer::renderGame(Game* game) {
    if(!game) return;
    beginFrame();
    renderSky();
    renderWater();
    renderIslands(game);
    renderBridges(game);
    renderResources(game);
    renderUI(game);
    endFrame();
}

void Renderer::renderSky() {
    glUseProgram(skyProg);
    GLint vl = glGetUniformLocation(skyProg,"view");
    GLint pl = glGetUniformLocation(skyProg,"projection");
    glUniformMatrix4fv(vl,1,GL_FALSE,viewMat);
    glUniformMatrix4fv(pl,1,GL_FALSE,projMat);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_CULL_FACE);
    glBindVertexArray(skyVAO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,skyEBO);
    glDrawElements(GL_TRIANGLES,skyCount,GL_UNSIGNED_INT,0);
    glBindVertexArray(0);
    glEnable(GL_CULL_FACE);
    glDepthFunc(GL_LESS);
    glUseProgram(0);
}

void Renderer::renderWater() {
    glUseProgram(waterProg);
    GLint vl=glGetUniformLocation(waterProg,"view");
    GLint pl=glGetUniformLocation(waterProg,"projection");
    GLint ml=glGetUniformLocation(waterProg,"model");
    GLint ll=glGetUniformLocation(waterProg,"lightPos");
    GLint vpl=glGetUniformLocation(waterProg,"viewPos");
    GLint tl=glGetUniformLocation(waterProg,"time");
    glUniformMatrix4fv(vl,1,GL_FALSE,viewMat);
    glUniformMatrix4fv(pl,1,GL_FALSE,projMat);
    Matrix4 m;
    glUniformMatrix4fv(ml,1,GL_FALSE,m.data);
    glUniform3f(ll,lightX,lightY,lightZ);
    glUniform3f(vpl,camEyeX,camEyeY,camEyeZ);
    glUniform1f(tl,globalTime);
    glDepthMask(GL_FALSE);
    glBindVertexArray(waterVAO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,waterEBO);
    glDrawElements(GL_TRIANGLES,waterCount,GL_UNSIGNED_INT,0);
    glBindVertexArray(0);
    glDepthMask(GL_TRUE);
    glUseProgram(0);
}

void Renderer::renderIslands(Game* game) {
    glUseProgram(islandProg);
    GLint ml=glGetUniformLocation(islandProg,"model");
    GLint vl=glGetUniformLocation(islandProg,"view");
    GLint pl=glGetUniformLocation(islandProg,"projection");
    GLint cl=glGetUniformLocation(islandProg,"objColor");
    GLint ll=glGetUniformLocation(islandProg,"lightPos");
    GLint vpl=glGetUniformLocation(islandProg,"viewPos");
    glUniformMatrix4fv(vl,1,GL_FALSE,viewMat);
    glUniformMatrix4fv(pl,1,GL_FALSE,projMat);
    glUniform3f(ll,lightX,lightY,lightZ);
    glUniform3f(vpl,camEyeX,camEyeY,camEyeZ);
    for(auto& island:game->getIslands()){
        const auto& verts = island->getVertices();
        const auto& idx = island->getIndices();
        const auto& norms = island->getNormals();
        if(verts.empty()||idx.empty()) continue;
        GLuint vao,vbo,nbo,ebo;
        glGenVertexArrays(1,&vao); glGenBuffers(1,&vbo); glGenBuffers(1,&nbo); glGenBuffers(1,&ebo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,verts.size()*sizeof(Vec3),verts.data(),GL_STATIC_DRAW);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vec3),0); glEnableVertexAttribArray(0);
        glBindBuffer(GL_ARRAY_BUFFER,nbo);
        glBufferData(GL_ARRAY_BUFFER,norms.size()*sizeof(Vec3),norms.data(),GL_STATIC_DRAW);
        glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vec3),0); glEnableVertexAttribArray(1);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,idx.size()*sizeof(unsigned int),idx.data(),GL_STATIC_DRAW);
        Matrix4 md = Matrix4::translate(island->getPosition().x,0,island->getPosition().z);
        glUniformMatrix4fv(ml,1,GL_FALSE,md.data);
        Color c = island->getColor();
        glUniform4f(cl,c.r,c.g,c.b,c.a);
        glDrawElements(GL_TRIANGLES,(GLsizei)idx.size(),GL_UNSIGNED_INT,0);
        glBindVertexArray(0);
        glDeleteVertexArrays(1,&vao); glDeleteBuffers(1,&vbo); glDeleteBuffers(1,&nbo); glDeleteBuffers(1,&ebo);
    }
    glUseProgram(0);
}

void Renderer::renderBridges(Game* game) {
    glUseProgram(islandProg);
    GLint ml=glGetUniformLocation(islandProg,"model");
    GLint vl=glGetUniformLocation(islandProg,"view");
    GLint pl=glGetUniformLocation(islandProg,"projection");
    GLint cl=glGetUniformLocation(islandProg,"objColor");
    GLint ll=glGetUniformLocation(islandProg,"lightPos");
    GLint vpl=glGetUniformLocation(islandProg,"viewPos");
    glUniformMatrix4fv(vl,1,GL_FALSE,viewMat);
    glUniformMatrix4fv(pl,1,GL_FALSE,projMat);
    glUniform3f(ll,lightX,lightY,lightZ);
    glUniform3f(vpl,camEyeX,camEyeY,camEyeZ);
    for(auto& bridge:game->getBridges()){
        if(bridge->isDestroyed()) continue;
        const auto& verts=bridge->getVertices();
        const auto& idx=bridge->getIndices();
        if(verts.empty()||idx.empty()) continue;
        std::vector<Vec3> norms(verts.size(),Vec3(0,1,0));
        GLuint vao,vbo,nbo,ebo;
        glGenVertexArrays(1,&vao); glGenBuffers(1,&vbo); glGenBuffers(1,&nbo); glGenBuffers(1,&ebo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,verts.size()*sizeof(Vec3),verts.data(),GL_STATIC_DRAW);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vec3),0); glEnableVertexAttribArray(0);
        glBindBuffer(GL_ARRAY_BUFFER,nbo);
        glBufferData(GL_ARRAY_BUFFER,norms.size()*sizeof(Vec3),norms.data(),GL_STATIC_DRAW);
        glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vec3),0); glEnableVertexAttribArray(1);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,idx.size()*sizeof(unsigned int),idx.data(),GL_STATIC_DRAW);
        Matrix4 md;
        glUniformMatrix4fv(ml,1,GL_FALSE,md.data);
        Player* o = bridge->getOwner();
        if(o && o->isHumanPlayer()) glUniform4f(cl,0.6f,0.4f,0.2f,1.0f);
        else glUniform4f(cl,0.85f,0.75f,0.3f,1.0f);
        glDrawElements(GL_TRIANGLES,(GLsizei)idx.size(),GL_UNSIGNED_INT,0);
        glBindVertexArray(0);
        glDeleteVertexArrays(1,&vao); glDeleteBuffers(1,&vbo); glDeleteBuffers(1,&nbo); glDeleteBuffers(1,&ebo);
    }
    glUseProgram(0);
}

void Renderer::renderResources(Game* game) {
    glUseProgram(islandProg);
    GLint ml=glGetUniformLocation(islandProg,"model");
    GLint vl=glGetUniformLocation(islandProg,"view");
    GLint pl=glGetUniformLocation(islandProg,"projection");
    GLint cl=glGetUniformLocation(islandProg,"objColor");
    GLint ll=glGetUniformLocation(islandProg,"lightPos");
    GLint vpl=glGetUniformLocation(islandProg,"viewPos");
    glUniformMatrix4fv(vl,1,GL_FALSE,viewMat);
    glUniformMatrix4fv(pl,1,GL_FALSE,projMat);
    glUniform3f(ll,lightX,lightY,lightZ);
    glUniform3f(vpl,camEyeX,camEyeY,camEyeZ);
    for(auto& island:game->getIslands()){
        for(auto& res:island->getResources()){
            if(res.second<=0) continue;
            Color rc;
            switch(res.first){
                case ResourceType::OIL: rc=Color(0.15f,0.15f,0.15f); break;
                case ResourceType::IRON: rc=Color(0.5f,0.5f,0.55f); break;
                case ResourceType::URANIUM: rc=Color(0.3f,0.85f,0.3f); break;
                case ResourceType::RARE_EARTH: rc=Color(0.8f,0.3f,0.8f); break;
                case ResourceType::GOLD: rc=Color(1.0f,0.84f,0.0f); break;
                case ResourceType::COAL: rc=Color(0.25f,0.25f,0.25f); break;
                default: rc=Color(1,1,1); break;
            }
            Vec3 pos = island->getPosition();
            pos.y = 4.0f;
            float rs = 1.2f + std::min(res.second/12.0f, 2.5f);
            float cv[]={
                -rs,0,-rs, rs,0,-rs, rs,rs,-rs, -rs,rs,-rs,
                -rs,0,rs, rs,0,rs, rs,rs,rs, -rs,rs,rs
            };
            unsigned int ci[]={0,1,2,0,2,3,5,4,7,5,7,6,4,0,3,4,3,7,1,5,6,1,6,2,3,2,6,3,6,7,4,5,1,4,1,0};
            GLuint vao,vbo,nbo2,ebo;
            glGenVertexArrays(1,&vao); glGenBuffers(1,&vbo); glGenBuffers(1,&nbo2); glGenBuffers(1,&ebo);
            glBindVertexArray(vao);
            glBindBuffer(GL_ARRAY_BUFFER,vbo);
            glBufferData(GL_ARRAY_BUFFER,sizeof(cv),cv,GL_STATIC_DRAW);
            glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,0,0); glEnableVertexAttribArray(0);
            std::vector<Vec3> cn(24,Vec3(0,1,0));
            glBindBuffer(GL_ARRAY_BUFFER,nbo2);
            glBufferData(GL_ARRAY_BUFFER,cn.size()*sizeof(Vec3),cn.data(),GL_STATIC_DRAW);
            glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vec3),0); glEnableVertexAttribArray(1);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof(ci),ci,GL_STATIC_DRAW);
            Matrix4 md = Matrix4::translate(pos.x,pos.y,pos.z);
            glUniformMatrix4fv(ml,1,GL_FALSE,md.data);
            glUniform4f(cl,rc.r,rc.g,rc.b,1.0f);
            glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);
            glBindVertexArray(0);
            glDeleteVertexArrays(1,&vao); glDeleteBuffers(1,&vbo); glDeleteBuffers(1,&nbo2); glDeleteBuffers(1,&ebo);
        }
    }
    glUseProgram(0);
}

void Renderer::renderUI(Game* game) {
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    std::ostringstream oss;
    oss << "FPS:" << (int)lastFPS;
    Player* hp = game->getHumanPlayer();
    if(hp){
        oss << "  |  " << hp->getName()
            << "  金币:" << hp->getGold()
            << "  军事:" << hp->getMilitaryPower()
            << "  岛屿:" << hp->getIslands().size()
            << "  税率:" << (int)(hp->getTaxRate()*100) << "%";
    }
    oss << "  |  关卡:" << game->getLevel() << "/" << game->getTotalLevels();
    drawTextLine(oss.str(), 10, height-25, 0.0f, 0.0f, 0.0f);
    if(game->isGameOver()){
        std::string msg = game->hasWinner() ? "=== 恭喜通关! 按空格进入下一关 ===" : "=== 游戏结束 ===";
        drawTextLine(msg, width/2-200, height/2, 1.0f, 0.0f, 0.0f);
    }
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
}

void Renderer::drawTextLine(const std::string& text, int x, int y, float r, float g, float b) {
    float sw = 12.0f/(float)width, sh = 20.0f/(float)height;
    float ox = x*2.0f/(float)width - 1.0f;
    float oy = 1.0f - y*2.0f/(float)height;
    Matrix4 p = Matrix4::scale(sw,sh,1);
    p.data[12]=ox; p.data[13]=oy;
    glUseProgram(uiProg);
    GLint pl = glGetUniformLocation(uiProg,"projection");
    GLint tl = glGetUniformLocation(uiProg,"textColor");
    glUniformMatrix4fv(pl,1,GL_FALSE,p.data);
    glUniform4f(tl,r,g,b,1.0f);
    for(size_t i=0;i<text.length();i++){
        char c = text[i];
        if(c<32||c>126) continue;
        int ci = c-32;
        float cx = ox + (float)i*sw*12.0f;
        float mv[] = {
            cx,oy, cx+sw*10,oy, cx+sw*10,oy+sh*18,
            cx,oy, cx+sw*10,oy+sh*18, cx,oy+sh*18
        };
        GLuint vao,vbo;
        glGenVertexArrays(1,&vao); glGenBuffers(1,&vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,sizeof(mv),mv,GL_STATIC_DRAW);
        glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,0); glEnableVertexAttribArray(0);
        glDrawArrays(GL_TRIANGLES,0,6);
        glBindVertexArray(0);
        glDeleteVertexArrays(1,&vao); glDeleteBuffers(1,&vbo);
    }
    glUseProgram(0);
}

void Renderer::swapBuffers() { glfwSwapBuffers(window); }
void Renderer::pollEvents() { glfwPollEvents(); }
bool Renderer::shouldClose() const { return glfwWindowShouldClose(window); }
