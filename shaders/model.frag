#version 450
#extension GL_ARB_separate_shader_objects : enable

#define MAX_LIGHTS 16
#define AMBIENT_STRENGTH 0.1
#define SPECULAR_STRENGTH 0.5
#define BASE_AMBIENT 0.4
#define SHININESS 32

#define FOG_STEP_SIZE 2
#define FOG_MAX_DISTANCE 400.0
#define FOG_SCATTERING_DENSITY 0.005
#define FOG_ABSORPTION_DENSITY 0.003
#define FOG_COLOR vec3(1.0)
#define FOG_PHASE_K 0.5
#define PI 3.141592654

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

layout(binding = 1) uniform sampler2D texSampler;

layout(location = 0) in vec2 inUV;
layout(location = 1) in vec4 inNormal;
layout(location = 2) in vec4 inColorMod;
layout(location = 3) in vec4 inPosition;

layout(location = 0) out vec4 outColor;

//calcualte the scalar values used to compute attenuation
vec3 attenuation_values_calculate(float lightRadius);

//calcuation attenuation (light falloff)
float attenuation_calculate(float distance_to_light, float lightRadius);

vec3 ambient_light_calculate(vec3 attenuatedLight);

vec3 diffuse_light_calculate(vec3 lightDirection, vec3 normal, vec3 incomingLight);

vec3 specular_light_calculate(vec3 lightDirection, vec3 cameraDirection, vec3 normal, vec3 incomingLight);

vec3 point_light_calculate(LightUBO light, vec3 normal, vec3 cameraDirection, vec3 position);


float absorption_calculate(float fog_density, float distance_light_traveled);

float phase_calculate_schlick(vec3 lightDirection, vec3 cameraDirection);

float random (vec2 st);

vec3 fog_calculate(vec3 surfaceColor, vec3 position, vec3 cameraPosition);

vec3 scattered_light_calculate(LightUBO light, vec3 cameraDirection, vec3 position);

void main()
{
    int     i;
    vec3    position;
    vec3    normal;

    vec3    cameraPosition;
    vec3    cameraDirection;

    vec4    texColor;
    vec4    surfaceColor;

    vec3    baseAmbientLight;
    vec3    totalLight;

    //compute color of surface based on texel color and color mod
    texColor = texture(texSampler, inUV);
    surfaceColor = texColor * inColorMod;

    position = inPosition.xyz;
    normal = normalize(inNormal.xyz);

    cameraPosition = inverse(ubo.modelUBO.view)[3].xyz;     
    cameraDirection = normalize(cameraPosition - position);

    totalLight = vec3(0.0);
    baseAmbientLight = vec3(BASE_AMBIENT); //constant with no lights, lights currently dont contribute
    totalLight += baseAmbientLight;

    for (i = 0; i < MAX_LIGHTS; i++)
    {
        if (ubo.light[i].inUse == 0)
        {
            continue;
        }
        totalLight += point_light_calculate(ubo.light[i], normal, cameraDirection, position);
    }
    
    outColor = vec4(totalLight , 1.0) * surfaceColor;
    outColor = vec4(fog_calculate(outColor.xyz, position, cameraPosition), outColor.a);
}

vec3 point_light_calculate(LightUBO light, vec3 normal, vec3 cameraDirection, vec3 position)
{
    vec3 lightDistance;
    vec3 lightDirection;        //lightDirection points towards the light from the fragment
    float attenuation;
    vec3 attenuatedLight;
    vec3 incomingLight;

    vec3 ambientLight;
    vec3 diffuseLight;
    vec3 specularLight;

    lightDistance = light.lightPosition.xyz - position;
    lightDirection = normalize(lightDistance); 
    attenuation = attenuation_calculate(length(lightDistance), light.lightRadius);
    attenuatedLight = light.lightColor.xyz * attenuation;
    incomingLight = attenuatedLight * light.lightIntensity;

    ambientLight = ambient_light_calculate(attenuatedLight);
    diffuseLight = diffuse_light_calculate(lightDirection, normal, incomingLight);
    specularLight = specular_light_calculate(lightDirection, cameraDirection, normal, incomingLight);

    return ambientLight + diffuseLight + specularLight;
}

vec3 ambient_light_calculate(vec3 attenuatedLight)
{
    return attenuatedLight * AMBIENT_STRENGTH;
}

vec3 diffuse_light_calculate(vec3 lightDirection, vec3 normal, vec3 incomingLight)
{
    float diffusity;

    diffusity = max(dot(normal, lightDirection), 0.0);
    return incomingLight * diffusity;
}

vec3 specular_light_calculate(vec3 lightDirection, vec3 cameraDirection, vec3 normal, vec3 incomingLight)
{
    vec3 reflectionDirection;
    float specularity;

    reflectionDirection = reflect(-lightDirection, normal);
    specularity = pow(max(dot(cameraDirection, reflectionDirection), 0.0), SHININESS);
    return incomingLight * specularity * SPECULAR_STRENGTH;
}


float attenuation_calculate(float distance_to_light, float lightRadius)
{
    float attenuation;
    vec3 attenuation_values = attenuation_values_calculate(lightRadius);
    attenuation = 1.0 / (attenuation_values.x + attenuation_values.y * distance_to_light + attenuation_values.z * (distance_to_light * distance_to_light));
    return attenuation;
}

vec3 attenuation_values_calculate(float lightRadius)
{
    vec3 attenuation_values = vec3(0.0);
    //set constant value so when calculating attenuation, no divide by zero errors
    attenuation_values.x = 1.0;

    if (lightRadius <= 0)
    {
        //physically impossible or divide by zero error
        return attenuation_values;
    }
    attenuation_values.y = 4.5 / lightRadius;
    attenuation_values.z = 75.0 / (lightRadius * lightRadius);
    
    return attenuation_values;
}

float absorption_calculate(float fog_density, float distance_light_traveled)
{
    return exp(-distance_light_traveled * fog_density);
}

float phase_calculate_schlick(vec3 lightDirection, vec3 cameraDirection)
{
    float cos_theta;
    float numerator;
    float denominator;

    cos_theta = dot(lightDirection, cameraDirection);
    numerator = 1.0 - FOG_PHASE_K * FOG_PHASE_K;
    denominator = 4.0 * PI * (1.0 + FOG_PHASE_K * cos_theta) * (1.0 + FOG_PHASE_K * cos_theta);
    return numerator / denominator;
}

float random (vec2 st)
{
    return fract(sin(dot(st.xy,
                         vec2(145.0,7.233)))*
        4274.84205094213454340);
}

vec3 fog_calculate(vec3 surfaceColor, vec3 position, vec3 cameraPosition)
{
    int i;
    vec3 rayDirection;
    vec3 cameraDirection;
    float rayDistance;
 
    vec3 radiance;
    float transmittance;

    vec3 marchPosition;
    float marchDistance;
 
    vec3 scatteredLight;

    rayDirection = normalize(position - cameraPosition);
    cameraDirection = -rayDirection;
    rayDistance = min(length(position - cameraPosition), FOG_MAX_DISTANCE);
 
    radiance = vec3(0.0);
    transmittance = 1.0;
        
    for (marchDistance = 0.0; marchDistance < rayDistance; marchDistance += FOG_STEP_SIZE)
    {
        marchPosition = cameraPosition + rayDirection * (marchDistance + FOG_STEP_SIZE * random(position.xy));
 
        scatteredLight = vec3(0.0);
        for (i = 0; i < MAX_LIGHTS; i++)
        {
            if (ubo.light[i].inUse == 0)
            {
                continue;
            }
            scatteredLight += scattered_light_calculate(ubo.light[i], cameraDirection, marchPosition);
        }
 
        transmittance *= absorption_calculate(FOG_ABSORPTION_DENSITY, FOG_STEP_SIZE);
        radiance += scatteredLight * transmittance * FOG_STEP_SIZE;
    }
 
    return surfaceColor * transmittance + radiance;
}

vec3 scattered_light_calculate(LightUBO light, vec3 cameraDirection, vec3 position)
{
    vec3 lightDistance;
    vec3 lightDirection;
    float distance_to_light;
    float attenuation;
    float absorption;
    vec3 incomingLight;

    lightDistance = light.lightPosition.xyz - position;
    lightDirection = normalize(lightDistance); 
    distance_to_light = length(lightDistance);
    attenuation = attenuation_calculate(distance_to_light, light.lightRadius);
    
    absorption = absorption_calculate(FOG_ABSORPTION_DENSITY, distance_to_light);
    incomingLight = light.lightColor.xyz * light.lightIntensity * attenuation * absorption;
    
    return incomingLight * FOG_SCATTERING_DENSITY * FOG_COLOR * phase_calculate_schlick(lightDirection, cameraDirection);
}