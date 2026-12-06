#version 450

layout(location = 0) in vec3 vertexcolor;
layout(location = 0) out vec4 fragmentcolor;

void main() {
    fragmentcolor = vec4(vertexcolor, 1.0);
}