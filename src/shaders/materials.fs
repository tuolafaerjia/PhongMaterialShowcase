#version 330 core
out vec4 FragColor;

struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;    
    float shininess;
}; 

// 主方向光
struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};


// 辅点光源
struct PointLight {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float constant;
    float linear;
    float quadratic;
};


in vec3 FragPos;  
in vec3 Normal;  
  
uniform vec3 viewPos;
uniform Material material;

uniform DirLight dirLight;
uniform PointLight pointLight1;
uniform PointLight pointLight2;

vec3 srgbToLinear(vec3 c)
{
    return pow(c, vec3(2.2));
}

vec3 linearToSrgb(vec3 c)
{
    return pow(c, vec3(1.0 / 2.2));
}


vec3 calculatePointLight(PointLight light, vec3 normal, vec3 viewDir)
{
    vec3 lightDir = normalize(light.position - FragPos);
    //漫反射
    float diff = max(dot(normal, lightDir), 0.0);
    //镜面反射
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir,reflectDir), 0.0), material.shininess);
    //衰减
    float dist    = length(light.position - FragPos);
    float attenuation = 1.0 / (light.constant + light.linear * dist +
                 light.quadratic * (dist * dist));
    //合并
    vec3 matAmbientLinear  = srgbToLinear(material.ambient);
    vec3 matDiffuseLinear  = srgbToLinear(material.diffuse);
    vec3 matSpecularLinear = srgbToLinear(material.specular);
    vec3 ambient  = light.ambient  * matAmbientLinear;
    vec3 diffuse  = light.diffuse  * diff * matDiffuseLinear;
    vec3 specular = light.specular * spec * matSpecularLinear;
    ambient *= attenuation;
    diffuse *= attenuation;
    specular *= attenuation;
    return (ambient + diffuse + specular);
}

vec3 calculateDirLight(DirLight light, vec3 normal, vec3 viewDir)
{
    vec3 lightDir = normalize(-light.direction);
    // 计算漫反射强度
    float diff = max(dot(normal, lightDir), 0.0);
    // 计算镜面反射强度
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    // 合并各个光照分量
    vec3 matAmbientLinear  = srgbToLinear(material.ambient);
    vec3 matDiffuseLinear  = srgbToLinear(material.diffuse);
    vec3 matSpecularLinear = srgbToLinear(material.specular);
    vec3 ambient  = light.ambient  * matAmbientLinear;
    vec3 diffuse  = light.diffuse  * diff * matDiffuseLinear;
    vec3 specular = light.specular * spec * matSpecularLinear;
    return (ambient + diffuse + specular);
}

void main()
{
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 normal = normalize(Normal);
    vec3 result = calculateDirLight(dirLight,normal,viewDir);
    result += calculatePointLight(pointLight1,normal,viewDir);
    result += calculatePointLight(pointLight2,normal,viewDir);
    FragColor = vec4(linearToSrgb(result), 1.0);
} 