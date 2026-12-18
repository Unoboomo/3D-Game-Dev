#version 450
#extension GL_ARB_separate_shader_objects : enable

layout(binding = 0) uniform UniformBufferObject
{
    mat4    model;
    mat4    view;
    mat4    proj;
    vec4    color;
} ubo;
layout(binding = 1) uniform sampler2D texSampler;

layout(location = 0) in vec2 inUV;
layout(location = 1) in vec4 inNormal;
layout(location = 2) in vec4 inColorMod;
layout(location = 3) in vec4 inPosition;

layout(location = 0) out vec4 outColor;


void main()
{
    //declare variables:
    vec3 lightColor;

    vec3 lightPosition;
    vec3 lightDirection;
    
    vec3 lightDistance;
    
    vec3 cameraPosition;
    vec3 cameraDirection;
    vec3 reflectionDirection;

    float distance;
    float attenuation;

    vec4 surfaceColor;

    vec3 normal;
    vec3 diffuseLight;
    vec3 ambientLight;
    vec3 specularLight;

    float specularStrength = 0.5;

    float lightRadius = 150;
    float lightIntensity = 10;
    float constant = 1.0;
    float linear = 4.5 / lightRadius;
    float quadratic = 75.0 / (lightRadius * lightRadius);

    cameraPosition = inverse(ubo.view)[3].xyz;

    lightColor = vec3(1.0, 1.0, 0.9);
    lightPosition = vec3(0.0, 0.0, 70.0);


    lightDistance = lightPosition - inPosition.xyz;
    //lightDirection points towards the light from the fragment
    lightDirection = normalize(lightDistance); 
    distance = length(lightDistance);
    attenuation = 1.0 / (constant + linear * distance + quadratic * (distance * distance));


    //do math for normals
    normal = normalize(inNormal.xyz);

    //calculate light values
    ambientLight = vec3(0.2);
    diffuseLight = max(dot(normal, lightDirection), 0.0) * lightColor * attenuation * lightIntensity;

    cameraDirection = normalize(cameraPosition - inPosition.xyz);
    reflectionDirection = reflect(-lightDirection, normal);
    specularLight = specularStrength * pow(max(dot(cameraDirection, reflectionDirection), 0.0), 32) * lightColor * attenuation * lightIntensity;
    
    vec4 texColor = texture(texSampler, inUV);
    surfaceColor = texColor * inColorMod;

    outColor = vec4((diffuseLight + ambientLight + specularLight) , 1.0) * surfaceColor;
}