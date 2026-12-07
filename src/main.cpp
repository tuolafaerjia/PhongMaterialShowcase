#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <stb_image.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <learnopengl/filesystem.h>
#include <learnopengl/shader_m.h>
#include <learnopengl/camera.h>

#include "imgui/imgui.h"
#include "imgui/backends/imgui_impl_glfw.h"
#include "imgui/backends/imgui_impl_opengl3.h"


#include <iostream>
#include <string>

using namespace std;

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow *window);

GLuint load_texture(const char* path);
void switch_material(GLFWwindow* window);
// settings
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

// camera
Camera camera(glm::vec3(0.0f, 0.0f, 3.0f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

// timing
float deltaTime = 0.0f; 
float lastFrame = 0.0f;

// lighting
glm::vec3 lightPos(1.2f, 1.0f, 2.0f);
glm::vec3 lightPos2(-1.2f, 1.0f, -2.0f);
glm::vec3 dirLightPos(-1.2f, 1.0f, 2.0f);
glm::vec3 pointLight1Color(0.5f);
glm::vec3 pointLight2Color(0.5f);
glm::vec3 dirLightColor(0.7f);

// UI 模式：按 Tab 在“相机漫游”和“鼠标操作面板”之间切换
bool uiMode = true;   // 启动时先给鼠标，方便直接调面板
void update_ui_mode(GLFWwindow* window);

// Material
struct Material {
    glm::vec3 ambient;
    glm::vec3 diffuse;
    glm::vec3 specular;
    float shininess;
};

Material mat[6] = {
    //翡翠
    {glm::vec3(0.0215,0.1745,0.0215),glm::vec3(0.07568,0.61424,0.07568),glm::vec3(0.633,0.727811,0.633),0.6},
    //珍珠
    {glm::vec3(0.25,0.20725,0.20725),glm::vec3(1,0.829,0.829),glm::vec3(0.296648,0.296648,0.296648),0.088},
    //铜
    {glm::vec3(0.19125,0.0735,0.0225),glm::vec3(0.7038,0.27048,0.0828),glm::vec3(0.256777,0.137622,0.086014),0.1},
    //黄金
    {glm::vec3(0.24725,0.1995,0.0745),glm::vec3(0.75164,0.60648,0.22648),glm::vec3(0.628281,0.555802,0.366065),0.4},
    //红色塑料
    {glm::vec3(0.0,0.0,0.0),glm::vec3(0.5,0.0,0.0),glm::vec3(0.7,0.6,0.6),.25},
    //黑色橡胶
    {glm::vec3(0.02,0.02,0.02),glm::vec3(0.01,0.01,0.01),glm::vec3(0.4,0.4,0.4),.078125}
};
string matNames[6] = { "翡翠", "珍珠", "铜", "黄金", "红色塑料", "黑色橡胶" };
int currentMatIndex = 0;
bool keyPressed = false;

//旋转
bool autoRotate = true;
float rotateSpeed = 20.0f;
float cubeRotY = 0.0f;


int main()
{
#ifdef _WIN32
    // 程序按 UTF-8 输出，控制台也要按 UTF-8 解码，否则中文是乱码
    SetConsoleOutputCP(CP_UTF8);
#endif

    // glfw: initialize and configure
    // ------------------------------
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // glfw window creation
    // --------------------
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "LearnOpenGL", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    // 启动时显示鼠标，按 Tab 后才锁定用来转视角
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);

    // glad: load all OpenGL function pointers
    // ---------------------------------------
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

	// configure Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    ImGui::StyleColorsDark();

    // 默认字体不含中文，这里加载系统微软雅黑
    io.Fonts->AddFontFromFileTTF("C:/Windows/Fonts/msyh.ttc", 18.0f);

    // 绑定窗口
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    // 和你的着色器版本保持一致，比如 330
    ImGui_ImplOpenGL3_Init("#version 330");

    // configure global opengl state
    // -----------------------------
    glEnable(GL_DEPTH_TEST);

    // build and compile our shader zprogram
    // ------------------------------------
    Shader lightingShader("shaders/materials.vs", "shaders/materials.fs");
    Shader lightCubeShader("shaders/light_cube.vs", "shaders/light_cube.fs");
    Shader floorShader("shaders/floor.vs", "shaders/floor.fs");

    // set up vertex data (and buffer(s)) and configure vertex attributes
    // ------------------------------------------------------------------
    float vertices[] = {
        -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
         0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
        -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
        -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,

        -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
         0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
        -0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
        -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,

        -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,

         0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,
         0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,

        -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,

        -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
        -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
        -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f
    };

    float groundVertices[] = {
        // 位置(x,y,z)      法线(nx,ny,nz)    UV(u,v)
        -5.0f, 0.0f, -5.0f,  0.0f, 1.0f, 0.0f,  0.0f, 0.0f,
         5.0f, 0.0f, -5.0f,  0.0f, 1.0f, 0.0f,  1.0f, 0.0f,
         5.0f, 0.0f,  5.0f,  0.0f, 1.0f, 0.0f,  1.0f, 1.0f,

        -5.0f, 0.0f, -5.0f,  0.0f, 1.0f, 0.0f,  0.0f, 0.0f,
         5.0f, 0.0f,  5.0f,  0.0f, 1.0f, 0.0f,  1.0f, 1.0f,
        -5.0f, 0.0f,  5.0f,  0.0f, 1.0f, 0.0f,  0.0f, 1.0f
    };

    // first, configure the cube's VAO (and VBO)
    unsigned int VBO, cubeVAO;
    glGenVertexArrays(1, &cubeVAO);
    glGenBuffers(1, &VBO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindVertexArray(cubeVAO);

    // position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // normal attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);


    // second, configure the light's VAO (VBO stays the same; the vertices are the same for the light object which is also a 3D cube)
    unsigned int lightCubeVAO;
    glGenVertexArrays(1, &lightCubeVAO);
    glBindVertexArray(lightCubeVAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    // note that we update the lamp's position attribute's stride to reflect the updated buffer data
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // third, configure the floor's VAO VBO
    unsigned int floorVAO,floorVBO;
    glGenVertexArrays(1, &floorVAO);
    glGenBuffers(1, &floorVBO);
    glBindVertexArray(floorVAO);

    glBindBuffer(GL_ARRAY_BUFFER, floorVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(groundVertices), groundVertices, GL_STATIC_DRAW);

    // position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // normal attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    // uv attribute
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);

    GLuint floorTexture = load_texture("resources/textures/wood.png");
    


    // render loop
    // -----------
    while (!glfwWindowShouldClose(window))
    {
        // 先收事件，保证本帧 Tab / WASD 的状态是最新的
        glfwPollEvents();
        update_ui_mode(window);

        // ImGui 新帧
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // ================= ImGui 控制面板 =================
        ImGui::Begin("Phong 材质展示台");

        ImGui::Text("FPS: %.1f", io.Framerate);
        ImGui::SeparatorText("材质预设");
        ImGui::Combo("当前材质", &currentMatIndex, "翡翠\0珍珠\0铜\0黄金\0红色塑料\0黑色橡胶\0");

        ImGui::SeparatorText("材质参数");
        ImGui::ColorEdit3("环境光 ambient", glm::value_ptr(mat[currentMatIndex].ambient));
        ImGui::ColorEdit3("漫反射 diffuse", glm::value_ptr(mat[currentMatIndex].diffuse));
        ImGui::ColorEdit3("高光 specular", glm::value_ptr(mat[currentMatIndex].specular));
        ImGui::SliderFloat("光泽度 shininess", &mat[currentMatIndex].shininess, 0.1f, 1.0f, "%.3f");
        ImGui::SameLine();
        ImGui::Text("(传入 shader: %.1f)", mat[currentMatIndex].shininess * 128.0f);

        ImGui::SeparatorText("点光源");
        ImGui::SliderFloat3("光源1 位置", glm::value_ptr(lightPos), -5.0f, 5.0f);
        ImGui::ColorEdit3("光源1 颜色", glm::value_ptr(pointLight1Color));
        ImGui::SliderFloat3("光源2 位置", glm::value_ptr(lightPos2), -5.0f, 5.0f);
        ImGui::ColorEdit3("光源2 颜色", glm::value_ptr(pointLight2Color));

        ImGui::SeparatorText("方向光");
        ImGui::SliderFloat3("方向光位置", glm::value_ptr(dirLightPos), -5.0f, 5.0f);
        ImGui::ColorEdit3("方向光颜色", glm::value_ptr(dirLightColor));

        ImGui::SeparatorText("旋转");
        ImGui::Checkbox("自动旋转", &autoRotate);
        ImGui::SliderFloat("旋转速度", &rotateSpeed, 0.0f, 180.0f, "%.1f °/s");

        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.6f, 0.8f, 1.0f, 1.0f),
            uiMode ? "当前：UI 模式（鼠标可用）  按 Tab 进入漫游"
                   : "当前：漫游模式（鼠标已锁定）  按 Tab 显示鼠标");
        ImGui::End();

        ImGui::Render();

        // per-frame time logic
        // --------------------
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // input
        // -----
        processInput(window);

        // render
        // ------
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // be sure to activate shader when setting uniforms/drawing objects
        lightingShader.use();
        lightingShader.setVec3("viewPos", camera.Position);

        // 主方向光
        lightingShader.setVec3("dirLight.direction", -dirLightPos);
        lightingShader.setVec3("dirLight.ambient", glm::vec3(0.1f));
        lightingShader.setVec3("dirLight.diffuse", dirLightColor);
        lightingShader.setVec3("dirLight.specular", glm::vec3(0.5f));

        // 点光源1（原来的白色小灯）
        lightingShader.setVec3("pointLight1.position", lightPos);
        lightingShader.setVec3("pointLight1.ambient", glm::vec3(0.05f));
        lightingShader.setVec3("pointLight1.diffuse", pointLight1Color);
        lightingShader.setVec3("pointLight1.specular", glm::vec3(0.4f));
        lightingShader.setFloat("pointLight1.constant", 1.0f);
        lightingShader.setFloat("pointLight1.linear", 0.09f);
        lightingShader.setFloat("pointLight1.quadratic", 0.032f);
        
		// 点光源2
		lightingShader.setVec3("pointLight2.position", lightPos2);
        lightingShader.setVec3("pointLight2.ambient", glm::vec3(0.05f));
        lightingShader.setVec3("pointLight2.diffuse", pointLight2Color);
        lightingShader.setVec3("pointLight2.specular", glm::vec3(0.4f));
        lightingShader.setFloat("pointLight2.constant", 1.0f);
        lightingShader.setFloat("pointLight2.linear", 0.09f);
        lightingShader.setFloat("pointLight2.quadratic", 0.032f);

        // material properties
        lightingShader.setVec3("material.ambient", mat[currentMatIndex].ambient);
        lightingShader.setVec3("material.diffuse", mat[currentMatIndex].diffuse);
        lightingShader.setVec3("material.specular", mat[currentMatIndex].specular); // specular lighting doesn't have full effect on this object's material
        lightingShader.setFloat("material.shininess", mat[currentMatIndex].shininess * 128.0f);

        // view/projection transformations
        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
        glm::mat4 view = camera.GetViewMatrix();
        lightingShader.setMat4("projection", projection);
        lightingShader.setMat4("view", view);

        // world transformation
        glm::mat4 model = glm::mat4(1.0f);
        if (autoRotate) {
            cubeRotY += rotateSpeed * deltaTime;
        }
        model = glm::rotate(model, glm::radians(cubeRotY), glm::vec3(0.0f, 1.0f, 0.0f));
        lightingShader.setMat4("model", model);

        // render the cube
        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        glBindVertexArray(0);

        // draw floor
        floorShader.use();

        floorShader.setInt("floorTexture", 0);  // 新增！绑定纹理单元0

        floorShader.setVec3("light.position", lightPos);
        floorShader.setVec3("viewPos", camera.Position);

        floorShader.setVec3("light.position", lightPos);
        floorShader.setVec3("light.ambient", glm::vec3(0.4f));
        floorShader.setVec3("light.diffuse", glm::vec3(0.8f));
        floorShader.setVec3("light.specular", glm::vec3(1.0f, 1.0f, 1.0f));

        floorShader.setVec3("material.ambient", 1.0f, 1.0f, 1.0f);
        floorShader.setVec3("material.diffuse", 1.0f, 1.0f, 1.0f);
        floorShader.setVec3("material.specular", 0.3f, 0.3f, 0.3f);
        floorShader.setFloat("material.shininess", 16.0f);

        floorShader.setMat4("projection", projection);
        floorShader.setMat4("view", view);
        model = glm::mat4(1.0f); // 去掉平移！
        model = glm::translate(model, glm::vec3(-1.0));
        floorShader.setMat4("model", model);
        
        //render
        glBindVertexArray(floorVAO);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, floorTexture);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);


        // also draw the lamp object
        lightCubeShader.use();
        lightCubeShader.setMat4("projection", projection);
        lightCubeShader.setMat4("view", view);
        model = glm::mat4(1.0f);
        model = glm::translate(model, lightPos);
        model = glm::scale(model, glm::vec3(0.2f)); // a smaller cube
        lightCubeShader.setMat4("model", model);

        glBindVertexArray(lightCubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);

		//draw pointLight2 lamp
		model = glm::mat4(1.0f);
		model = glm::translate(model, lightPos2);
		model = glm::scale(model, glm::vec3(0.2f)); // a smaller cube
		lightCubeShader.setMat4("model", model);

		glBindVertexArray(lightCubeVAO);
		glDrawArrays(GL_TRIANGLES, 0, 36);
        
        // draw dirLight lamp
        model = glm::mat4(1.0f);
        model = glm::translate(model, dirLightPos);
        model = glm::scale(model, glm::vec3(0.4f));
        lightCubeShader.setMat4("model", model);

        glBindVertexArray(lightCubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // 最后绘制 ImGui
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());


        // glfw: swap buffers and poll IO events (keys pressed/released, mouse moved etc.)
        // -------------------------------------------------------------------------------
        glfwSwapBuffers(window);
    }

    // optional: de-allocate all resources once they've outlived their purpose:
    // ------------------------------------------------------------------------
    glDeleteVertexArrays(1, &cubeVAO);
    glDeleteVertexArrays(1, &lightCubeVAO);
    glDeleteBuffers(1, &VBO);

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    // glfw: terminate, clearing all previously allocated GLFW resources.
    // ------------------------------------------------------------------
    glfwTerminate();
    return 0;
}

// ========== Tab：切换 漫游 / UI 模式 ==========
void update_ui_mode(GLFWwindow* window)
{
    static bool tabLock = false;
    if (glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS && !tabLock)
    {
        uiMode = !uiMode;
        glfwSetInputMode(window, GLFW_CURSOR, uiMode ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
        firstMouse = true;   // 防止切回来时视角跳一下

        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags &= ~ImGuiConfigFlags_NavEnableKeyboard;   // Tab 不要在多控件之间跳
        if (uiMode)
        {
            io.ConfigFlags &= ~(ImGuiConfigFlags_NoMouse | ImGuiConfigFlags_NoKeyboard);
            io.ClearInputKeys();   // 把这次 Tab 的按键事件丢掉，免得 ImGui 顺手聚焦到某个控件
        }
        else
        {
            // 漫游时让 ImGui 彻底不吃键鼠：WASD 不会打进属性框，点击也不会误触面板
            io.ConfigFlags |= (ImGuiConfigFlags_NoMouse | ImGuiConfigFlags_NoKeyboard);
        }

        tabLock = true;
        cout << (uiMode ? "【UI 模式】鼠标可用" : "【漫游模式】鼠标锁定") << endl;
    }
    if (glfwGetKey(window, GLFW_KEY_TAB) == GLFW_RELEASE)
        tabLock = false;
}

// process all input: query GLFW whether relevant keys are pressed/released this frame and react accordingly
// ---------------------------------------------------------------------------------------------------------
void processInput(GLFWwindow *window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // UI 模式下不响应相机移动，避免拖滑块时乱飞
    if (!uiMode)
    {
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
            camera.ProcessKeyboard(FORWARD, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
            camera.ProcessKeyboard(BACKWARD, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
            camera.ProcessKeyboard(LEFT, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
            camera.ProcessKeyboard(RIGHT, deltaTime);
    }

    // ========== 材质切换 1~6 ==========
    if (!keyPressed)
    {
        if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS)
        {
            currentMatIndex = 0;
            keyPressed = true;
            cout << "【切换材质】" << matNames[currentMatIndex] << endl;
        }
        else if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS)
        {
            currentMatIndex = 1;
            keyPressed = true;
            cout << "【切换材质】" << matNames[currentMatIndex] << endl;
        }
        else if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS)
        {
            currentMatIndex = 2;
            keyPressed = true;
            cout << "【切换材质】" << matNames[currentMatIndex] << endl;
        }
        else if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS)
        {
            currentMatIndex = 3;
            keyPressed = true;
            cout << "【切换材质】" << matNames[currentMatIndex] << endl;
        }
        else if (glfwGetKey(window, GLFW_KEY_5) == GLFW_PRESS)
        {
            currentMatIndex = 4;
            keyPressed = true;
            cout << "【切换材质】" << matNames[currentMatIndex] << endl;
        }
        else if (glfwGetKey(window, GLFW_KEY_6) == GLFW_PRESS)
        {
            currentMatIndex = 5;
            keyPressed = true;
            cout << "【切换材质】" << matNames[currentMatIndex] << endl;
        }
    }
    // 松开按键，重置标记
    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_RELEASE &&
        glfwGetKey(window, GLFW_KEY_2) == GLFW_RELEASE &&
        glfwGetKey(window, GLFW_KEY_3) == GLFW_RELEASE &&
        glfwGetKey(window, GLFW_KEY_4) == GLFW_RELEASE &&
        glfwGetKey(window, GLFW_KEY_5) == GLFW_RELEASE &&
        glfwGetKey(window, GLFW_KEY_6) == GLFW_RELEASE)
    {
        keyPressed = false;
    }

    // ========== 旋转开关 R ==========
    static bool rKeyLock = false;
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS && !rKeyLock)
    {
        autoRotate = !autoRotate;
        rKeyLock = true;
        cout << "自动旋转：" << (autoRotate ? "开启" : "关闭") << endl;
    }
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_RELEASE)
        rKeyLock = false;
}

// glfw: whenever the window size changed (by OS or user resize) this callback function executes
// ---------------------------------------------------------------------------------------------
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    // make sure the viewport matches the new window dimensions; note that width and 
    // height will be significantly larger than specified on retina displays.
    glViewport(0, 0, width, height);
}


// glfw: whenever the mouse moves, this callback is called
// -------------------------------------------------------
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
    if (uiMode) return;   // UI 模式下鼠标交给 ImGui，不再转视角

    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // reversed since y-coordinates go from bottom to top

    lastX = xpos;
    lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
}

// glfw: whenever the mouse scroll wheel scrolls, this callback is called
// ----------------------------------------------------------------------
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    camera.ProcessMouseScroll(static_cast<float>(yoffset));
}

//========================================================================
// load textrue2D
GLuint load_texture(const char* path)
{
    //stbi_set_flip_vertically_on_load(true);
    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    unsigned char* data = stbi_load(path, &width, &height, &nrComponents, 0);
    if (data)
    {
        GLenum format;
        if (nrComponents == 1)
            format = GL_RED;
        else if (nrComponents == 3)
            format = GL_RGB;
        else if (nrComponents == 4)
            format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        if (nrComponents == 4)
        {
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        }
        else {
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        }

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    }

    return textureID;
}
