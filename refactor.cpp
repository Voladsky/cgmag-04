#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <vector>
#include <iostream>
#include <cmath>
#include <string>
#include <sstream>

#define WIDTH 800
#define HEIGHT 600

class Mesh;

struct SceneObject
{
    Mesh *mesh;
    glm::vec3 position;
    glm::vec3 rotation;
    float scale;
    glm::vec3 color;
    std::string name;

    SceneObject(Mesh *m, const std::string &n, const glm::vec3 &pos = glm::vec3(0.0f),
                const glm::vec3 &rot = glm::vec3(0.0f), float s = 1.0f,
                const glm::vec3 &col = glm::vec3(0.8f, 0.3f, 0.3f))
        : mesh(m), name(n), position(pos), rotation(rot), scale(s), color(col) {}

    glm::mat4 getModelMatrix() const
    {
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, position);
        model = glm::rotate(model, rotation.x, glm::vec3(1.0f, 0.0f, 0.0f));
        model = glm::rotate(model, rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::rotate(model, rotation.z, glm::vec3(0.0f, 0.0f, 1.0f));
        model = glm::scale(model, glm::vec3(scale));
        return model;
    }
};

struct GameState
{
    float cameraAngle = 0.0f;
    float cameraDistance = 5.0f;
    float cameraHeight = 0.0f;

    int shadingMode = 0;   // 0 = Gouraud, 1 = Phong
    int lightingModel = 0; // 0 = Lambert, 1 = Phong
    bool animateLight = false;

    // New uniform controls
    float ambientStrength = 0.1f; // Make ambient strength adjustable

    // Multiple objects
    std::vector<SceneObject> objects;
    int selectedObject = 0;
};

GameState g;

struct PointLight
{
    glm::vec3 position;
    glm::vec3 color;

    float intensity = 1.0f;

    float constant = 1.0f;
    float linear = 0.09f;
    float quadratic = 0.032f;
};

PointLight light;

void framebuffer_size_callback(GLFWwindow *window, int w, int h)
{
    (void)window;
    glViewport(0, 0, w, h);
}

bool initGLFW()
{
    if (!glfwInit())
        return false;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#if __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    return true;
}

void processInput(GLFWwindow *window)
{
    float s = 0.05f;
    float cs = 0.03f;

    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    static bool lastStateH = false;
    static bool lastStateT = false;
    static bool lastStateNumbers[9] = {false};
    static bool lastStateZ = false;
    static bool lastStateBracketLeft = false;
    static bool lastStateBracketRight = false;

    if (glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS)
    {
        if (!lastStateH)
        {
            g.shadingMode = (g.shadingMode + 1) % 2;
            std::cout << "Shading mode: " << (g.shadingMode == 0 ? "Gouraud" : "Phong") << std::endl;
        }
        lastStateH = true;
    }
    else
    {
        lastStateH = false;
    }

    if (glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS)
    {
        if (!lastStateT)
        {
            g.lightingModel = (g.lightingModel + 1) % 2;
            std::cout << "Lighting model: " << (g.lightingModel == 0 ? "Lambert (diffuse only)" : "Phong (diffuse + specular)") << std::endl;
        }
        lastStateT = true;
    }
    else
    {
        lastStateT = false;
    }

    for (int i = 0; i < 9; ++i)
    {
        if (i >= (int)g.objects.size())
        {
            lastStateNumbers[i] = false;
            continue;
        }
        int key = GLFW_KEY_1 + i;
        if (glfwGetKey(window, key) == GLFW_PRESS)
        {
            if (!lastStateNumbers[i])
            {
                g.selectedObject = i;
                std::cout << "Selected object " << (i + 1) << ": " << g.objects[i].name << std::endl;
            }
            lastStateNumbers[i] = true;
        }
        else
        {
            lastStateNumbers[i] = false;
        }
    }

    if (glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS)
        g.shadingMode = 0;
    if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS)
        g.shadingMode = 1;

    if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS)
    {
        if (!lastStateZ)
        {
            g.animateLight = !g.animateLight;
            std::cout << "Animate light: " << (g.animateLight ? "ON" : "OFF") << std::endl;
        }
        lastStateZ = true;
    }
    else
    {
        lastStateZ = false;
    }

    if (!g.objects.empty())
    {
        SceneObject &obj = g.objects[g.selectedObject];

        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
            obj.position.y += s;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
            obj.position.y -= s;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
            obj.position.x -= s;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
            obj.position.x += s;
        if (glfwGetKey(window, GLFW_KEY_PAGE_UP) == GLFW_PRESS)
            obj.position.z += s;
        if (glfwGetKey(window, GLFW_KEY_PAGE_DOWN) == GLFW_PRESS)
            obj.position.z -= s;

        float rotSpeed = 0.03f;
        if (glfwGetKey(window, GLFW_KEY_I) == GLFW_PRESS)
            obj.rotation.x += rotSpeed;
        if (glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS)
            obj.rotation.x -= rotSpeed;
        if (glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS)
            obj.rotation.y += rotSpeed;
        if (glfwGetKey(window, GLFW_KEY_N) == GLFW_PRESS)
            obj.rotation.y -= rotSpeed;
        if (glfwGetKey(window, GLFW_KEY_U) == GLFW_PRESS)
            obj.rotation.z += rotSpeed;
        if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS)
            obj.rotation.z -= rotSpeed;

        float scaleSpeed = 0.02f;
        if (glfwGetKey(window, GLFW_KEY_EQUAL) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_KP_ADD) == GLFW_PRESS)
            obj.scale += scaleSpeed;
        if (glfwGetKey(window, GLFW_KEY_MINUS) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_KP_SUBTRACT) == GLFW_PRESS)
            obj.scale -= scaleSpeed;

        if (obj.scale < 0.1f)
            obj.scale = 0.1f;
    }

    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
        g.cameraAngle -= cs;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
        g.cameraAngle += cs;
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
        g.cameraDistance -= s;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
        g.cameraDistance += s;

    if (glfwGetKey(window, GLFW_KEY_F2) == GLFW_PRESS)
        light.intensity += s;
    if (glfwGetKey(window, GLFW_KEY_F1) == GLFW_PRESS)
        light.intensity -= s;
    if (glfwGetKey(window, GLFW_KEY_F4) == GLFW_PRESS)
        g.ambientStrength += s;
    if (glfwGetKey(window, GLFW_KEY_F3) == GLFW_PRESS)
        g.ambientStrength -= s;

    if (glfwGetKey(window, GLFW_KEY_LEFT_BRACKET) == GLFW_PRESS)
    {
        light.linear -= .01f;
    }
    if (glfwGetKey(window, GLFW_KEY_RIGHT_BRACKET) == GLFW_PRESS)
    {
        light.linear += .01f;
    }

    if (glfwGetKey(window, GLFW_KEY_SEMICOLON) == GLFW_PRESS)
    {
        light.quadratic -= .01f;
    }
    if (glfwGetKey(window, GLFW_KEY_APOSTROPHE) == GLFW_PRESS)
    {
        light.quadratic += .01f;
    }

    if (g.cameraDistance < 0.5f)
        g.cameraDistance = 0.5f;
}

class Shader
{
public:
    GLuint id;

    Shader(const char *vs_src, const char *fs_src)
    {
        GLuint v = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(v, 1, &vs_src, NULL);
        glCompileShader(v);
        checkCompileErrors(v, "VERTEX");

        GLuint f = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(f, 1, &fs_src, NULL);
        glCompileShader(f);
        checkCompileErrors(f, "FRAGMENT");

        id = glCreateProgram();
        glAttachShader(id, v);
        glAttachShader(id, f);
        glLinkProgram(id);
        checkLinkErrors(id);

        glDeleteShader(v);
        glDeleteShader(f);
    }

    void use() const { glUseProgram(id); }

    void setMat4(const char *n, const glm::mat4 &m) const
    {
        GLint loc = glGetUniformLocation(id, n);
        if (loc >= 0)
            glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(m));
    }

    void setVec3(const char *n, const glm::vec3 &v) const
    {
        GLint loc = glGetUniformLocation(id, n);
        if (loc >= 0)
            glUniform3fv(loc, 1, glm::value_ptr(v));
    }

    void setFloat(const char *n, float v) const
    {
        GLint loc = glGetUniformLocation(id, n);
        if (loc >= 0)
            glUniform1f(loc, v);
    }
    void setBool(const char *n, bool b) const
    {
        GLint loc = glGetUniformLocation(id, n);
        if (loc >= 0)
            glUniform1i(loc, b ? 1 : 0);
    }
    void setInt(const char *n, int i) const
    {
        GLint loc = glGetUniformLocation(id, n);
        if (loc >= 0)
            glUniform1i(loc, i);
    }

private:
    void checkCompileErrors(GLuint shader, const std::string &type)
    {
        GLint success;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success)
        {
            GLint logLen = 0;
            glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLen);
            std::string infoLog(logLen, ' ');
            glGetShaderInfoLog(shader, logLen, NULL, &infoLog[0]);
            std::cerr << "ERROR::SHADER_COMPILATION_ERROR of type: " << type << "\n"
                      << infoLog << std::endl;
        }
    }
    void checkLinkErrors(GLuint program)
    {
        GLint success;
        glGetProgramiv(program, GL_LINK_STATUS, &success);
        if (!success)
        {
            GLint logLen = 0;
            glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLen);
            std::string infoLog(logLen, ' ');
            glGetProgramInfoLog(program, logLen, NULL, &infoLog[0]);
            std::cerr << "ERROR::PROGRAM_LINKING_ERROR\n"
                      << infoLog << std::endl;
        }
    }
};

class Mesh
{
public:
    GLuint VAO = 0, VBO = 0, EBO = 0;
    int indexCount = 0;

    Mesh() = default;

    Mesh(const std::vector<float> &v,
         const std::vector<unsigned int> &i)
    {
        indexCount = static_cast<int>(i.size());

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(v.size() * sizeof(float)),
                     v.data(),
                     GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(i.size() * sizeof(unsigned int)),
                     i.data(),
                     GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)0);
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        glBindVertexArray(0);
    }

    void draw() const
    {
        if (VAO == 0)
            return;
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }

    ~Mesh()
    {
        if (EBO)
            glDeleteBuffers(1, &EBO);
        if (VBO)
            glDeleteBuffers(1, &VBO);
        if (VAO)
            glDeleteVertexArrays(1, &VAO);
    }
};

Mesh *createTriangle(float size)
{
    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    float halfSize = size * 0.5f;
    float height = size * 0.866f; // sqrt(3)/2 * size for equilateral triangle

    // Vertices (position + normal)
    // For a triangle facing the camera, we'll use normals pointing outward

    // Front face vertices (positions and normals)
    // Bottom left
    vertices.push_back(-halfSize);
    vertices.push_back(-halfSize);
    vertices.push_back(0.0f);
    vertices.push_back(0.0f);
    vertices.push_back(0.0f);
    vertices.push_back(1.0f);

    // Bottom right
    vertices.push_back(halfSize);
    vertices.push_back(-halfSize);
    vertices.push_back(0.0f);
    vertices.push_back(0.0f);
    vertices.push_back(0.0f);
    vertices.push_back(1.0f);

    // Top
    vertices.push_back(0.0f);
    vertices.push_back(height - halfSize);
    vertices.push_back(0.0f);
    vertices.push_back(0.0f);
    vertices.push_back(0.0f);
    vertices.push_back(1.0f);

    // Back face vertices (positions and normals)
    // Bottom left
    vertices.push_back(-halfSize);
    vertices.push_back(-halfSize);
    vertices.push_back(0.0f);
    vertices.push_back(0.0f);
    vertices.push_back(0.0f);
    vertices.push_back(-1.0f);

    // Bottom right
    vertices.push_back(halfSize);
    vertices.push_back(-halfSize);
    vertices.push_back(0.0f);
    vertices.push_back(0.0f);
    vertices.push_back(0.0f);
    vertices.push_back(-1.0f);

    // Top
    vertices.push_back(0.0f);
    vertices.push_back(height - halfSize);
    vertices.push_back(0.0f);
    vertices.push_back(0.0f);
    vertices.push_back(0.0f);
    vertices.push_back(-1.0f);

    // Indices for two triangles (front and back faces)
    // Front face
    indices.push_back(0);
    indices.push_back(1);
    indices.push_back(2);

    // Back face (reverse order for correct orientation)
    indices.push_back(4);
    indices.push_back(3);
    indices.push_back(5);

    return new Mesh(vertices, indices);
}

Mesh *loadObjFile(const std::string &path)
{
    Assimp::Importer importer;

    const aiScene *scene =
        importer.ReadFile(path,
                          aiProcess_Triangulate |
                              aiProcess_GenSmoothNormals |
                              aiProcess_JoinIdenticalVertices);

    if (!scene || !scene->HasMeshes())
    {
        std::cout << "ASSIMP ERROR: " << importer.GetErrorString() << std::endl;
        return nullptr;
    }

    aiMesh *mesh = scene->mMeshes[0];

    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    vertices.reserve(mesh->mNumVertices * 6);
    for (unsigned i = 0; i < mesh->mNumVertices; i++)
    {
        vertices.push_back(mesh->mVertices[i].x);
        vertices.push_back(mesh->mVertices[i].y);
        vertices.push_back(mesh->mVertices[i].z);

        if (mesh->HasNormals())
        {
            vertices.push_back(mesh->mNormals[i].x);
            vertices.push_back(mesh->mNormals[i].y);
            vertices.push_back(mesh->mNormals[i].z);
        }
        else
        {
            vertices.push_back(0.0f);
            vertices.push_back(1.0f);
            vertices.push_back(0.0f);
        }
    }

    for (unsigned f = 0; f < mesh->mNumFaces; ++f)
    {
        const aiFace &face = mesh->mFaces[f];
        if (face.mNumIndices != 3)
            continue;
        indices.push_back(static_cast<unsigned int>(face.mIndices[0]));
        indices.push_back(static_cast<unsigned int>(face.mIndices[1]));
        indices.push_back(static_cast<unsigned int>(face.mIndices[2]));
    }

    return new Mesh(vertices, indices);
}
const char *gouraud_vs = R"(#version 330 core

struct PointLight {
    vec3 position;
    vec3 color;
    float intensity;
    float constant;
    float linear;
    float quadratic;
};

layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;

out vec3 LightingColor;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

uniform PointLight light;
uniform vec3 viewPos;
uniform vec3 objectColor;
uniform float ambientStrength;
uniform int lightingModel; // 0 = Lambert, 1 = Phong

void main()
{
    vec3 FragPos = vec3(model * vec4(aPos, 1.0));

    vec3 Normal = mat3(transpose(inverse(model))) * aNormal;

    vec3 ambient = ambientStrength * vec3(1.0, 1.0, 1.0);

    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(light.position - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * light.color * light.intensity;

    vec3 specular = vec3(0.0);

    if (lightingModel == 1) {
        float specularStrength = 0.5;
        vec3 viewDir = normalize(viewPos - FragPos);
        vec3 reflectDir = reflect(-lightDir, norm);
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);
        specular = specularStrength * spec * light.color * light.intensity; 
    }

    float distance = length(light.position - FragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    vec3 result = (ambient + diffuse + specular) * attenuation * objectColor;
    LightingColor = result;

    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)";

const char *gouraud_fs = R"(#version 330 core
in vec3 LightingColor;
out vec4 FragColor;

uniform bool isLightSource;

void main()
{
    if(isLightSource) {
        FragColor = vec4(1.0, 1.0, 1.0, 1.0);
        return;
    }
    FragColor = vec4(LightingColor, 1.0);
}
)";

const char *phong_vs = R"(#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;

out vec3 FragPos;
out vec3 Normal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)";

const char *phong_fs = R"(#version 330 core

struct PointLight {
    vec3 position;
    vec3 color;
    float intensity;
    float constant;
    float linear;
    float quadratic;
};

in vec3 FragPos;
in vec3 Normal;

out vec4 FragColor;

uniform PointLight light;
uniform vec3 viewPos;
uniform vec3 objectColor;
uniform float ambientStrength;  // Make ambient strength a uniform
uniform bool isLightSource;
uniform int lightingModel; // 0 = Lambert, 1 = Phong

void main()
{
    if(isLightSource) {
        FragColor = vec4(light.color * 2.0, 1.0);
        return;
    }

    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(light.position - FragPos);

    float diff = max(dot(norm, lightDir), 0.0);

    vec3 specular = vec3(0.0);

    if (lightingModel == 1) {
        vec3 viewDir = normalize(viewPos - FragPos);
        vec3 reflectDir = reflect(-lightDir, norm);
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);
        specular = spec * light.color * light.intensity;
    }

    float dist = length(light.position - FragPos);
    float attenuation = 1.0 / (light.constant + light.linear * dist + light.quadratic * (dist * dist));

    vec3 ambient = ambientStrength * vec3(1.0, 1.0, 1.0);
    vec3 diffuse = diff * light.color * light.intensity;

    vec3 result = (ambient + diffuse + specular) * attenuation * objectColor;

    FragColor = vec4(result, 1.0);
}
)";

glm::vec3 computeCamera()
{
    return glm::vec3(
        sin(g.cameraAngle) * g.cameraDistance,
        g.cameraHeight,
        cos(g.cameraAngle) * g.cameraDistance);
}

int main()
{
    if (!initGLFW())
    {
        std::cerr << "Failed to initialize GLFW\n";
        return -1;
    }

    GLFWwindow *window =
        glfwCreateWindow(WIDTH, HEIGHT, "Multi-Object Viewer - 1-9: Select Object, H: Gouraud/Phong, T: Lambert/Phong, [: Dec Ambient, ]: Inc Ambient, ;: Dec Intensity, ': Inc Intensity", NULL, NULL);
    if (!window)
    {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cerr << "Failed to initialize GLAD\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    glViewport(0, 0, WIDTH, HEIGHT);
    glEnable(GL_DEPTH_TEST);

    Shader gouraudShader(gouraud_vs, gouraud_fs);
    Shader phongShader(phong_vs, phong_fs);

    std::cout << "Loading objects..." << std::endl;

    Mesh *model1 = loadObjFile("models/Julien.obj");
    if (model1)
    {
        g.objects.push_back(SceneObject(model1, "Julien", glm::vec3(-2.0f, -3.0f, -3.0f), glm::vec3(0.0f, -3.14 / 2.0f, 0.0f), .3f, glm::vec3(0.8f, 0.3f, 0.3f)));
        std::cout << "Loaded Julien.obj" << std::endl;
    }

    Mesh *model2 = loadObjFile("models/Maurice.obj");
    if (model2)
    {
        g.objects.push_back(SceneObject(model2, "Maurice", glm::vec3(2.0f, -1.5f, -3.0f), glm::vec3(0.0f, 3.14 / 2.0f, 0.0f), .3f, glm::vec3(0.3f, 0.3f, 0.8f)));
        std::cout << "Loaded Maurice.obj" << std::endl;
    }

    Mesh *model3 = loadObjFile("models/snowman.obj");
    if (model3)
    {
        g.objects.push_back(SceneObject(model3, "Snowman", glm::vec3(3.0f, 0.0f, -5.0f), glm::vec3(0.0f), .3f, glm::vec3(0.3f, 0.8f, 0.3f)));
    }

    Mesh *model4 = loadObjFile("models/Mort.obj");
    if (model4)
    {
        g.objects.push_back(SceneObject(model4, "Mort", glm::vec3(3.0f, -1.5f, -3.0f), glm::vec3(0.0f, 3.14 / 2.0f, 0.0f), .3f, glm::vec3(1.0f, 1.0f, 0.1f)));
        std::cout << "Loaded Maurice.obj" << std::endl;
    }

    // Create a triangle to represent the light source instead of a sphere
    Mesh *lightTriangle = createTriangle(0.8f);

    light.position = glm::vec3(0.0f, 0.0f, 1.0f);
    light.color = glm::vec3(1.0f, 0.8f, 0.6f); // Warm white light
    light.intensity = 1.0f;                    // Default intensity

    std::cout << "\n=== Controls ===" << std::endl;
    std::cout << "  1-9 - Select object to control" << std::endl;
    std::cout << "  H - Toggle between Gouraud and Phong shading" << std::endl;
    std::cout << "  T - Toggle between Lambert and Phong lighting models" << std::endl;
    std::cout << "  Z - Toggle light animation" << std::endl;
    std::cout << "  [ - Decrease ambient strength" << std::endl;
    std::cout << "  ] - Increase ambient strength" << std::endl;
    std::cout << "  ; - Decrease light intensity" << std::endl;
    std::cout << "  ' - Increase light intensity" << std::endl;
    std::cout << "  WASD - Move selected object" << std::endl;
    std::cout << "  PageUp/PageDown - Move selected object forward/backward" << std::endl;
    std::cout << "  Arrow keys - Rotate camera" << std::endl;
    std::cout << "  I/K - Rotate selected object X axis" << std::endl;
    std::cout << "  J/N - Rotate selected object Y axis" << std::endl;
    std::cout << "  U/O - Rotate selected object Z axis" << std::endl;
    std::cout << "  +/- - Scale selected object" << std::endl;
    std::cout << "========================\n"
              << std::endl;

    while (!glfwWindowShouldClose(window))
    {
        processInput(window);

        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (g.animateLight)
        {
            float t = static_cast<float>(glfwGetTime());
            light.position = glm::vec3(
                sin(t) * 3.0f,
                2.0f + sin(t * 2.0f) * 1.0f,
                cos(t) * 3.0f);

            light.color = glm::vec3(
                0.8f + 0.2f * sin(t),
                0.7f + 0.3f * sin(t + 2.0f),
                0.6f + 0.4f * sin(t + 4.0f));
        }

        glm::mat4 projection =
            glm::perspective(glm::radians(45.0f),
                             static_cast<float>(WIDTH) / static_cast<float>(HEIGHT),
                             0.1f,
                             100.0f);

        glm::vec3 cam = computeCamera();

        glm::mat4 view =
            glm::lookAt(cam, glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));

        for (size_t i = 0; i < g.objects.size(); ++i)
        {
            const SceneObject &obj = g.objects[i];

            if (g.shadingMode == 0)
            { // Gouraud
                gouraudShader.use();

                gouraudShader.setMat4("model", obj.getModelMatrix());
                gouraudShader.setMat4("view", view);
                gouraudShader.setMat4("projection", projection);

                // Set the light struct members
                gouraudShader.setVec3("light.position", light.position);
                gouraudShader.setVec3("light.color", light.color);
                gouraudShader.setFloat("light.intensity", light.intensity);
                gouraudShader.setFloat("light.constant", light.constant);
                gouraudShader.setFloat("light.linear", light.linear);
                gouraudShader.setFloat("light.quadratic", light.quadratic);

                gouraudShader.setVec3("viewPos", cam);
                gouraudShader.setVec3("objectColor", obj.color);
                gouraudShader.setFloat("ambientStrength", g.ambientStrength);
                gouraudShader.setInt("lightingModel", g.lightingModel);
                gouraudShader.setBool("isLightSource", false);
            }
            else
            { // Phong
                phongShader.use();

                phongShader.setMat4("model", obj.getModelMatrix());
                phongShader.setMat4("view", view);
                phongShader.setMat4("projection", projection);

                phongShader.setVec3("viewPos", cam);
                phongShader.setVec3("objectColor", obj.color);
                phongShader.setFloat("ambientStrength", g.ambientStrength); // Pass ambient strength

                phongShader.setVec3("light.position", light.position);
                phongShader.setVec3("light.color", light.color);
                phongShader.setFloat("light.intensity", light.intensity); // Pass intensity
                phongShader.setFloat("light.constant", light.constant);
                phongShader.setFloat("light.linear", light.linear);
                phongShader.setFloat("light.quadratic", light.quadratic);

                phongShader.setInt("lightingModel", g.lightingModel);
                phongShader.setBool("isLightSource", false);
            }

            if (obj.mesh)
                obj.mesh->draw();
        }

        // Draw the light source as a triangle
        if (g.shadingMode == 0)
        {
            gouraudShader.use();
            gouraudShader.setMat4("view", view);
            gouraudShader.setMat4("projection", projection);

            // Set the light struct members
            gouraudShader.setVec3("light.position", light.position);
            gouraudShader.setVec3("light.color", light.color);
            gouraudShader.setFloat("light.intensity", light.intensity);
            gouraudShader.setFloat("light.constant", light.constant);
            gouraudShader.setFloat("light.linear", light.linear);
            gouraudShader.setFloat("light.quadratic", light.quadratic);

            gouraudShader.setVec3("viewPos", cam);
            gouraudShader.setFloat("ambientStrength", g.ambientStrength);
            gouraudShader.setInt("lightingModel", g.lightingModel);
            gouraudShader.setBool("isLightSource", true);
        }
        else
        {
            phongShader.use();
            phongShader.setMat4("view", view);
            phongShader.setMat4("projection", projection);
            phongShader.setVec3("viewPos", cam);
            phongShader.setVec3("light.position", light.position);
            phongShader.setVec3("light.color", light.color);
            phongShader.setFloat("light.intensity", light.intensity);
            phongShader.setFloat("light.constant", light.constant);
            phongShader.setFloat("light.linear", light.linear);
            phongShader.setFloat("light.quadratic", light.quadratic);
            phongShader.setFloat("ambientStrength", g.ambientStrength);
            phongShader.setInt("lightingModel", g.lightingModel);
            phongShader.setBool("isLightSource", true);
        }

        glm::mat4 lightTriangleMat(1.0f);
        lightTriangleMat = glm::translate(lightTriangleMat, light.position);

        // Make the triangle always face the camera
        glm::vec3 toCamera = glm::normalize(cam - light.position);
        glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);
        glm::vec3 right = glm::normalize(glm::cross(toCamera, up));
        glm::vec3 newUp = glm::normalize(glm::cross(right, toCamera));

        glm::mat4 rotationMatrix(1.0f);
        rotationMatrix[0] = glm::vec4(right, 0.0f);
        rotationMatrix[1] = glm::vec4(newUp, 0.0f);
        rotationMatrix[2] = glm::vec4(-toCamera, 0.0f); // Negative to point towards camera

        lightTriangleMat = lightTriangleMat * rotationMatrix;

        float triangleScale = g.animateLight ? 0.8f : 0.6f;
        lightTriangleMat = glm::scale(lightTriangleMat, glm::vec3(triangleScale));

        if (g.shadingMode == 0)
        {
            gouraudShader.setMat4("model", lightTriangleMat);
        }
        else
        {
            phongShader.setMat4("model", lightTriangleMat);
        }
        if (lightTriangle)
            lightTriangle->draw();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    for (auto &obj : g.objects)
    {
        delete obj.mesh;
        obj.mesh = nullptr;
    }
    delete lightTriangle;

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}