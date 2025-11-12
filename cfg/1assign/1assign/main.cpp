#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <random>
#include <cmath>

const char* vertexShaderSrc = R"(
#version 330 core
layout(location = 0) in vec2 aPos;
out vec2 uv;
void main() {
    uv = aPos * 0.5 + 0.5;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)";

const char* fragmentShaderSrc = R"(
#version 330 core
in vec2 uv;
out vec4 FragColor;
uniform float iTime;
uniform sampler3D noiseTex;

float sampleNoise(vec3 p) {
    return texture(noiseTex, p).r;
}

float fractalNoise(vec3 pos, int octaves) {
    float value = 0.0;
    float amplitude = 1.0;
    float frequency = 1.0;
    float maxValue = 0.0;
    
    for(int i = 0; i < octaves; i++) {
        value += sampleNoise(pos * frequency) * amplitude;
        maxValue += amplitude;
        amplitude *= 0.5;
        frequency *= 2.0;
    }
    
    return value / maxValue;
}

float flameShape(vec2 p) {
    p.x = abs(p.x - 0.5);
    float baseShape = 1.0 - smoothstep(0.0, 0.4, p.x / (1.0 - p.y * 0.8));
    baseShape *= smoothstep(0.0, 0.2, p.y);
    baseShape *= smoothstep(1.0, 0.7, p.y);
    return baseShape;
}


float hash(float n) {
    return fract(sin(n) * 43758.5453);
}

void main() {
    vec2 p = uv;

    
    float baseFlame = flameShape(p);
    
    vec3 flameNoisePos = vec3(
        p.x * 2.0 - 0.5,
        p.y * 1.5 - iTime * 0.5,
        iTime * 0.3
    );

    float flameNoise = fractalNoise(flameNoisePos, 4);
    float turbulence = fractalNoise(flameNoisePos * 3.0 + vec3(2.0, 5.0, 1.0), 3);
    flameNoise = mix(flameNoise, turbulence, 0.3);

    float distortion = (flameNoise - 0.5) * 0.15;
    p.x += distortion * (1.0 - p.y);

    float flame = flameShape(p);
    float fade = 1.0 - smoothstep(0.0, 1.0, p.y * 1.2);
    flame *= fade;

    float flicker = 0.8 + 0.2 * sin(iTime * 8.0 + p.y * 12.0);
    flame *= flicker;

    float brightness = pow(flame * (0.7 + flameNoise * 0.3), 0.7) * 2.5;

    float colorNoise = fractalNoise(flameNoisePos * 2.0, 2);
    float t = clamp(p.y * 1.4 + colorNoise * 0.1, 0.0, 1.0);

    vec3 flameCol;
    if (t < 0.3) {
        flameCol = mix(vec3(1.0, 1.0, 0.9), vec3(1.0, 0.9, 0.3), t * 3.0);
    } else if (t < 0.7) {
        flameCol = mix(vec3(1.0, 0.7, 0.1), vec3(1.0, 0.4, 0.05), (t - 0.3) * 2.5);
    } else {
        flameCol = mix(vec3(0.9, 0.3, 0.02), vec3(0.6, 0.1, 0.01), (t - 0.7) * 3.0);
    }

    flameCol *= brightness;

    float core = exp(-25.0 * pow(p.x - 0.5, 2.0)) * (1.0 - p.y);
    flameCol += vec3(core * 2.0, core * 1.2, core * 0.3);
    flameCol *= smoothstep(0.0, 0.1, flame);

    
    vec3 sparkColor = vec3(0.0);
    
    
    for(int i = 0; i < 4; i++) {
        float sparkSeed = float(i) * 10.0;
        
        
        vec2 sparkPos = vec2(
            uv.x + sin(iTime * 3.0 + sparkSeed) * 0.1, 
            uv.y - iTime * 0.8 + sparkSeed * 0.1 
        );
        
        
        float sparkShape = exp(-50.0 * length(sparkPos - vec2(0.5, 0.2)));
        
        
        float sparkLife = 1.0 - smoothstep(0.0, 1.5, fract(iTime * 0.5 + sparkSeed));
        sparkShape *= sparkLife;
        
        
        vec3 individualSparkColor = mix(
            vec3(1.0, 1.0, 0.3), // Ярко-желтый
            vec3(1.0, 0.6, 0.1), // Оранжевый
            hash(sparkSeed)
        );
        
        
        float sparkIntensity = sparkShape * (0.8 + 0.4 * sin(iTime * 10.0 + sparkSeed));
        sparkColor += individualSparkColor * sparkIntensity * 3.0;
    }
    
    
    vec3 emberColor = vec3(0.0);
    
    for(int i = 0; i < 6; i++) {
        float emberSeed = float(i) * 25.0;
        
        
        vec2 emberPos = vec2(
            0.5 + sin(iTime * 0.7 + emberSeed) * 0.3, 
            uv.y - iTime * 0.3 + emberSeed * 0.05 
        );
        
        
        float emberSize = 0.02 + hash(emberSeed) * 0.03;
        float emberShape = exp(-40.0 * length(uv - emberPos) / emberSize);
        
        
        float emberLife = 1.0 - smoothstep(0.0, 3.0, fract(iTime * 0.3 + emberSeed));
        emberShape *= emberLife;
        
        
        vec3 individualEmberColor = mix(
            vec3(1.0, 0.3, 0.1), 
            vec3(1.0, 0.7, 0.2), 
            hash(emberSeed + 1.0)
        );
        
        
        float emberFlicker = 0.7 + 0.5 * sin(iTime * 8.0 + emberSeed * 5.0);
        emberColor += individualEmberColor * emberShape * emberFlicker * 2.0;
    }

    
    vec3 smokePos1 = vec3(
        uv.x * 3.0 + sin(iTime * 0.3) * 0.2,
        (uv.y - 0.3) * 4.0 + iTime * 0.4,
        iTime * 0.2
    );
    
    vec3 smokePos2 = vec3(
        uv.x * 2.5 + cos(iTime * 0.5) * 0.15,
        (uv.y - 0.2) * 3.5 + iTime * 0.35,
        iTime * 0.3 + 5.0
    );

    float smoke1 = fractalNoise(smokePos1, 5);
    float smoke2 = fractalNoise(smokePos2, 4);
    
    
    float smokeShape = 1.0 - smoothstep(0.0, 0.8, abs(uv.x - 0.5) * 2.0);
    smokeShape *= smoothstep(0.3, 0.8, uv.y);
    smokeShape *= (1.0 - smoothstep(0.8, 1.0, uv.y));
    
    float smokeIntensity = (smoke1 + smoke2) * 0.6;
    smokeIntensity = pow(smokeIntensity, 1.2) * smokeShape * 3.0;
    
   
    vec3 smokeColor = mix(vec3(1.0, 1.0, 1.0), vec3(0.7, 0.7, 0.8), smokeIntensity);
    smokeColor *= 0.9 + smoke1 * 0.3;
    
    
    float smokeFade = smoothstep(0.3, 1.0, uv.y);
    smokeIntensity *= smokeFade;
    
    vec3 finalColor = mix(flameCol, smokeColor, smokeIntensity * 0.8);
    
  
    if (uv.y > 0.5) {
        vec3 topSmokePos = vec3(
            uv.x * 4.0,
            (uv.y - 0.5) * 6.0 + iTime * 0.2,
            iTime * 0.4
        );
        float topSmoke = fractalNoise(topSmokePos, 3);
        topSmoke *= smoothstep(0.5, 0.9, uv.y);
        finalColor = mix(finalColor, vec3(0.9, 0.9, 0.95), topSmoke * 0.6);
    }

   
    
   
    vec2 fireCenter = vec2(0.5, 0.3);
    float distanceToFire = length(uv - fireCenter);
    float fireLight = 1.0 - smoothstep(0.0, 0.8, distanceToFire);
    fireLight *= (0.8 + 0.4 * sin(iTime * 2.0)); 
    
    
    vec3 fireLightColor = vec3(1.0, 0.6, 0.2) * fireLight * 0.4;
    
    
    float coreLight = exp(-15.0 * distanceToFire);
    vec3 coreLightColor = vec3(1.0, 0.9, 0.5) * coreLight * 0.6;
    
    
    float sparkLight = length(sparkColor) * 2.0;
    vec3 sparkLightColor = vec3(1.0, 0.8, 0.3) * sparkLight * 0.3;
    
    
    float emberLight = length(emberColor) * 1.5;
    vec3 emberLightColor = vec3(1.0, 0.5, 0.2) * emberLight * 0.2;
    
    
    vec3 ambientLight = vec3(0.1, 0.05, 0.02);
    
    
    float smokeLight = smokeIntensity * 0.1;
    vec3 smokeLightColor = vec3(0.3, 0.3, 0.4) * smokeLight;
    
    
    float groundLight = 1.0 - smoothstep(0.0, 0.3, uv.y);
    groundLight *= (0.3 + 0.2 * fireLight);
    vec3 groundLightColor = vec3(0.4, 0.2, 0.05) * groundLight;
    
    
    float edgeGlow = exp(-20.0 * abs(uv.x - 0.5)) * (1.0 - uv.y);
    vec3 edgeGlowColor = vec3(1.0, 0.7, 0.3) * edgeGlow * 0.4;

    
    finalColor += sparkColor;         
    finalColor += emberColor;         
    
    
    finalColor += fireLightColor;
    finalColor += coreLightColor;
    finalColor += sparkLightColor;
    finalColor += emberLightColor;
    finalColor += ambientLight;
    finalColor += smokeLightColor;
    finalColor += groundLightColor;
    finalColor += edgeGlowColor;
    
    
    float smokeShadow = 1.0 - smokeIntensity * 0.3;
    finalColor *= smokeShadow;
    
    
    float vignette = 1.0 - smoothstep(0.0, 0.8, length(uv - 0.5));
    finalColor *= vignette;

    
    finalColor = pow(finalColor, vec3(0.9));
    
    
    vec3 luminance = vec3(0.299, 0.587, 0.114);
    float lum = dot(finalColor, luminance);
    finalColor = mix(vec3(lum), finalColor, 1.2);
    
    FragColor = vec4(finalColor, 1.0);
}
)";

std::vector<unsigned char> generate3DNoiseTexture(int width, int height, int depth) {
    std::vector<unsigned char> data(width * height * depth);
    std::mt19937 rng(42);
    std::uniform_real_distribution<float> dist(0.0f, 1.0f);

    for (int z = 0; z < depth; z++) {
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                float noise = 0.0f;
                float scale = 1.0f;
                float maxScale = 0.0f;

                for (int octave = 0; octave < 4; octave++) {
                    float sampleX = (x + 0.5f) * scale;
                    float sampleY = (y + 0.5f) * scale;
                    float sampleZ = (z + 0.5f) * scale;

                    unsigned int hash = (int)sampleX * 73856093 ^ (int)sampleY * 19349663 ^ (int)sampleZ * 83492791;
                    rng.seed(hash);
                    float value = dist(rng);

                    noise += value / scale;
                    maxScale += 1.0f / scale;
                    scale *= 2.0f;
                }

                noise /= maxScale;
                data[z * width * height + y * width + x] = static_cast<unsigned char>(noise * 255);
            }
        }
    }

    return data;
}

GLuint compile(GLenum type, const char* src) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    int success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cout << "Shader compilation failed:\n" << infoLog << std::endl;
    }

    return shader;
}

int main() {
    if (!glfwInit()) {
        std::cout << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(800, 600, "🔥 Fire with Dynamic Lighting - 3D Perlin Noise", nullptr, nullptr);
    if (!window) {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    GLuint vs = compile(GL_VERTEX_SHADER, vertexShaderSrc);
    GLuint fs = compile(GL_FRAGMENT_SHADER, fragmentShaderSrc);
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);

    int success;
    glGetProgramiv(prog, GL_LINK_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetProgramInfoLog(prog, 512, nullptr, infoLog);
        std::cout << "Program linking failed:\n" << infoLog << std::endl;
    }

    glDeleteShader(vs);
    glDeleteShader(fs);

    const int NOISE_SIZE = 64;
    std::vector<unsigned char> noiseData = generate3DNoiseTexture(NOISE_SIZE, NOISE_SIZE, NOISE_SIZE);

    GLuint noiseTexture;
    glGenTextures(1, &noiseTexture);
    glBindTexture(GL_TEXTURE_3D, noiseTexture);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage3D(GL_TEXTURE_3D, 0, GL_RED, NOISE_SIZE, NOISE_SIZE, NOISE_SIZE, 0,
        GL_RED, GL_UNSIGNED_BYTE, noiseData.data());

    float quad[] = { -1,-1, 1,-1, -1,1, 1,1 };
    GLuint vao, vbo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    double start = glfwGetTime();

    
    double lastTime = glfwGetTime();
    int frameCount = 0;

    while (!glfwWindowShouldClose(window)) {
        glClearColor(0.02, 0.02, 0.04, 1.0); 
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(prog);

        glUniform1f(glGetUniformLocation(prog, "iTime"), (float)(glfwGetTime() - start));

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_3D, noiseTexture);
        glUniform1i(glGetUniformLocation(prog, "noiseTex"), 0);

        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

       
        frameCount++;
        double currentTime = glfwGetTime();
        if (currentTime - lastTime >= 1.0) {
            std::cout << "FPS: " << frameCount << std::endl;
            frameCount = 0;
            lastTime = currentTime;
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteTextures(1, &noiseTexture);
    glDeleteProgram(prog);
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);

    glfwTerminate();
    return 0;
}