#include "shader_program.h"
#include <fstream>
#include <iostream>
#include <string>

using namespace std;

bool readShaderFile(const char* path, std::string& outCode) {
    const std::string candidates[] = {
        path,
        std::string("GLProject/") + path,
        std::string("build/") + path,
        std::string("../GLProject/") + path
    };
    for (const std::string& candidate : candidates) {
        std::ifstream file(candidate);
        if (!file.is_open())
            continue;
        outCode.clear();
        std::string line;
        while (std::getline(file, line))
            outCode += line + '\n';
        if (!outCode.empty())
            return true;
    }
    std::cerr << "ERROR::SHADER::FILE_NOT_FOUND: " << path << std::endl;
    return false;
}

ShaderProgram::ShaderProgram(const char* vertexShaderPath,
    const char* fragmentShaderPath) {
    program = 0;
    string vertexShaderString, fragmentShaderString;
    if (!readShaderFile(vertexShaderPath, vertexShaderString) ||
        !readShaderFile(fragmentShaderPath, fragmentShaderString)) {
        error = true;
        return;
    }

    const char* vertexShaderCode = vertexShaderString.c_str();
    const char* fragmentShaderCode = fragmentShaderString.c_str();

    program = glCreateProgram();

    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderCode, nullptr);
    glCompileShader(vertexShader);

    GLint success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);

    if (!success) {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n"
            << infoLog << std::endl;
        error = true;
    }

    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderCode, nullptr);
    glCompileShader(fragmentShader);

    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);

    if (!success) {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n"
            << infoLog << std::endl;
        error = true;
    }

    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(program, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::PROGRAM::LINK_FAILED\n"
            << infoLog << std::endl;
        error = true;
    }
}

bool ShaderProgram::getError() { return error; }

GLuint ShaderProgram::getProgram() { return program; }
