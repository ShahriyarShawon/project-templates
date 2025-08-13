#include <chrono>
#include <cstring>
#include <iostream>
#include <vector>
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "shader.hpp"

void glfwErrorCallback(int error, const char *description) {
    std::cerr << "GLFW Error (" << error << "): " << description << std::endl;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: executable {compute_shader_path}\n";
        return 1;
    }

    std::string compute_shader_path(argv[1]);
    glfwSetErrorCallback(glfwErrorCallback);

    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    // Request OpenGL 4.3 Core Profile
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Create an invisible window
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);

    GLFWwindow *window = glfwCreateWindow(1, 1, "", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create hidden GLFW context" << std::endl;
        glfwTerminate();
        return -1;
    }

    // Make the context current
    glfwMakeContextCurrent(window);

    // Load GL functions via GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    // Print debug info
    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;
    std::cout << "GLSL Version:   " << glGetString(GL_SHADING_LANGUAGE_VERSION)
              << std::endl;
    std::cout << "Vendor:         " << glGetString(GL_VENDOR) << std::endl;
    std::cout << "Renderer:       " << glGetString(GL_RENDERER) << std::endl;

    // // Example: Just check if compute shaders are supported
    // if (GLAD_GL_ARB_compute_shader || GLAD_GL_VERSION_4_3) {
    //     std::cout << "Compute shaders are available!" << std::endl;
    // } else {
    //     std::cerr << "Compute shaders are NOT supported on this system."
    //               << std::endl;
    // }
    //

    // No loop — just run your OpenGL compute code here
    ComputeShader cs(compute_shader_path.c_str());

    // Example input data
    const size_t numElements = 1024;
    std::vector<float> inputA(numElements, 1.0f);
    std::vector<float> inputB(numElements, 2.0f);
    std::vector<float> outputC(numElements, 0.0f);

	for(int i = 0; i < 10; i++) {
		std::cout<<"" << i << ": " << inputA[i] << "   " << inputB[i] << "\n";
	}

    GLuint ssbo_in1, ssbo_in2, ssbo_out;
    glGenBuffers(1, &ssbo_in1);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo_in1);
    glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(float) * numElements,
                 inputA.data(), GL_STATIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, ssbo_in1); // binding=0

    glGenBuffers(1, &ssbo_in2);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo_in2);
    glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(float) * numElements,
                 inputB.data(), GL_STATIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, ssbo_in2);

    glGenBuffers(1, &ssbo_out);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo_out);
    glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(float) * numElements, nullptr,
                 GL_STATIC_READ);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, ssbo_out);

    GLuint workGroupCount = 256;
    cs.use();
    auto start = std::chrono::high_resolution_clock::now();
    glDispatchCompute(workGroupCount, 1, 1);
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo_out);
    float *ptr = (float *)glMapBuffer(GL_SHADER_STORAGE_BUFFER, GL_READ_ONLY);
    std::memcpy(outputC.data(), ptr, sizeof(float) * numElements);
    glUnmapBuffer(GL_SHADER_STORAGE_BUFFER);
    auto end = std::chrono::high_resolution_clock::now();
    auto duration =
        std::chrono::duration_cast<std::chrono::microseconds>(end - start)
            .count();
    std::cout << "Took " << duration << " to load, compute, and load back\n";

    glDeleteBuffers(1, &ssbo_in1);
    glDeleteBuffers(1, &ssbo_in2);
    glDeleteBuffers(1, &ssbo_out);
    glDeleteProgram(cs.ID);

    for (int i = 0; i < numElements; i++) {
        std::cout << "Val " << i << ": " << outputC[i] << "\n";
    }

    // Cleanup
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
