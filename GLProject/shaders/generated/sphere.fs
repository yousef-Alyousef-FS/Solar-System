#version 330 core
in vec3 vNormal;
in vec3 vWorldPos;
in vec2 vTexCoord;
out vec4 FragColor;
uniform vec3 uColor;
uniform vec3 uLightPos;
uniform vec3 uViewPos;
uniform float uEmission;
uniform bool uLightOn;
uniform sampler2D uTexture;
uniform bool uUseTexture;

void main(){
    vec3 N = normalize(vNormal);
    vec3 L = normalize(uLightPos - vWorldPos);
    float diff = max(dot(N,L), 0.0);
    vec3 diffuse = vec3(0.0);
    vec3 base = uColor;
    if(uUseTexture) {
        base = texture(uTexture, vTexCoord).rgb;
    }
    vec3 ambient = base * 0.1;
    vec3 spec = vec3(0.0);
    if(uLightOn) {
        diffuse = base * diff * 1.0;
        vec3 V = normalize(uViewPos - vWorldPos);
        vec3 R = reflect(-L, N);
        float specular = pow(max(dot(R,V),0.0), 16.0);
        spec = vec3(1.0) * specular * 0.35;
    }
    float nightFactor = clamp(1.0 - diff, 0.0, 1.0);
    vec3 emissionTerm = uEmission * base * nightFactor;
    vec3 color = ambient + diffuse + spec + emissionTerm;
    FragColor = vec4(color, 1.0);
}
