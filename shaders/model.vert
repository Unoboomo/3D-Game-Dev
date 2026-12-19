#version 450
#extension GL_ARB_separate_shader_objects : enable

#define MAX_LIGHTS 16

struct ModelUBO
{
    mat4        model;
    mat4        view;
    mat4        proj;
    vec4        color;
};

struct LightUBO
{
    vec4        lightPosition;
    vec4        lightColor;

    float       lightIntensity;
    float       lightRadius;
    int         inUse;
    int         padding;
};

layout(binding = 0) uniform UniformBufferObject
{
    ModelUBO    modelUBO;
    LightUBO    light[MAX_LIGHTS];
} ubo;

out gl_PerVertex
{
    vec4 gl_Position;
};

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUV;


layout(location = 0) out vec2 outUV;
layout(location = 1) out vec4 outNormal;
layout(location = 2) out vec4 outColorMod;
layout(location = 3) out vec4 outPosition;


void main()
{
    //declare variables:
    mat3 normalMatrix;

    gl_Position = ubo.modelUBO.proj * ubo.modelUBO.view * ubo.modelUBO.model * vec4(inPosition,1.0);
    outColorMod = ubo.modelUBO.color;
    outUV = inUV;
    
    //calculate vertex normals
    normalMatrix = transpose(inverse(mat3(ubo.modelUBO.model)));
    outNormal = vec4(normalize(normalMatrix * inNormal),0);

    //calculate vertex position
    outPosition = ubo.modelUBO.model * vec4(inPosition,1.0);
}