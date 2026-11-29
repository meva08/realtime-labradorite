#include <GL/glew.h>
#include "app.h"
#include <iostream>
#include <SDL3/SDL.h>
#include <string>
#include <fstream>
#include <sstream>

    App::App()
    {
        running = false; // tells if prog is running
        window = nullptr;
        ctx = nullptr;
        quadProgram = 0;
        computeProgram = 0;
    }
    void App::loop()
    {
        Uint64 fps = 0; // frames per second
        double target = 1000.0 / 60; // target is 60 fps
        Uint64 lastTime = 0;

        // main loop
        while (running)
        {
            Uint64 currentTick = SDL_GetTicks();
            Input();
            Update();
            Render();
            Uint64 end = SDL_GetTicks();


            double frameTime = (end - currentTick) * 1000.0 / SDL_GetPerformanceFrequency();
            double delay = target - frameTime;

            if (delay > 0.0)
            {
                SDL_Delay((int)delay);
                frameTime += delay;
            }

            fps = 1000.0 / frameTime;

            if (currentTick > lastTime + 1000)
            {
                
                lastTime = currentTick;
                std::string title;
                title += "My Program - FPS: " + std::to_string(fps);
                SDL_SetWindowTitle(window, title.c_str());
                fps = 0;
            }

        }
    }

    int App::initProgram()
    {
        SDL_Init(SDL_INIT_VIDEO);

        // request the OpenGL 4.3 context
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);


        window = SDL_CreateWindow("Hello SDL World", SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_OPENGL);
        if (NULL == window)
        {
            std::cout << "Could not create window: " << SDL_GetError( ) << std::endl;
            return 1;
        }

        ctx = SDL_GL_CreateContext(window);
        if (!ctx)
        {
            std::cout << "Context failed: " << SDL_GetError() << std::endl;
            return 1;
        }

        // Initialize GLEW
        glewExperimental = GL_TRUE;
        GLenum err = glewInit();
        if (err != GLEW_OK) {
            std::cout << "glewInit failed: " << glewGetErrorString(err) << std::endl;
            return 1;
        }
        glGetError();
        SDL_GL_SetSwapInterval(1);

        std::cout << "GL version: " << glGetString(GL_VERSION) << std::endl;
        std::cout << "Renderer:   " << glGetString(GL_RENDERER) << std::endl;

        running = true;
        return 0;
    }

    void App::closeApp()
    {
        SDL_GL_DestroyContext(ctx);
        SDL_DestroyWindow(window);
        SDL_Quit();
    }

    void App::Input()
    {
        SDL_Event windowEvent;
        if (SDL_PollEvent(&windowEvent))
        {
            if (SDL_EVENT_QUIT == windowEvent.type)
            {
                running = false;
            }

            if (windowEvent.type == SDL_EVENT_KEY_DOWN && windowEvent.key.key == SDLK_ESCAPE)
            {
                running = false;
            }
        }
    }
    void App::Update()
    {
        glUseProgram(computeProgram);
        glDispatchCompute((800 + 7) / 8, (600 + 7) / 8, 1);
        glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
        updateLightPos();
    }

    void App::Render()
    {
        int w, h;
        SDL_GetWindowSizeInPixels(window, &w, &h);
        glViewport(0, 0, w, h);


        glClearColor(0.1f, 0.2f, 0.4f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(quadProgram);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, outputTex);
        glUniform1i(glGetUniformLocation(quadProgram, "tex"), 0);
        glBindVertexArray(mVAO);   // core profile requires a VAO bound, even an empty one
        glDrawArrays(GL_TRIANGLES, 0, 3);

        SDL_GL_SwapWindow(window);
    }

    std::string App::readFile(const std::string& path)
    {
        std::ifstream f(path, std::ios::binary);
        if (!f)
        {
            std::cout << "Could not open shader file: " << path << std::endl;
            return "";
        }
        std::stringstream ss;
        ss << f.rdbuf();
        return ss.str();
    }

    GLuint App::compileShader(GLenum type, const std::string& src)
    {
        GLuint s = glCreateShader(type);
        const char* ptr = src.c_str();
        glShaderSource(s, 1, &ptr, nullptr);
        glCompileShader(s);

        GLint ok = 0;
        glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok)
        {
            char log[2048];
            glGetShaderInfoLog(s, sizeof(log), nullptr, log);
            std::cout << "Shader compile error:\n" << log << std::endl;
            return 0;
        }
        return s;
    }


    GLuint App::makeShaderProgram()
    {
        std::string vertSrc = readFile("./shaders/quad.vert");
        std::string fragSrc = readFile("./shaders/quad.frag");

        if (vertSrc.empty() || fragSrc.empty()) return 0;

        GLuint vert = compileShader(GL_VERTEX_SHADER, vertSrc);
        GLuint frag = compileShader(GL_FRAGMENT_SHADER, fragSrc);
        if (!vert || !frag) return 0;

        GLuint prog = glCreateProgram();
        glAttachShader(prog, vert);
        glAttachShader(prog, frag);
        glLinkProgram(prog);

        GLint ok = 0;
        glGetProgramiv(prog, GL_LINK_STATUS, &ok);
        if (!ok)
        {
            char log[2048];
            glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
            std::cout << "Program link error:\n" << log << std::endl;
            return 0;
        }

        glDeleteShader(vert);
        glDeleteShader(frag);
        return prog;
    }

    GLuint App::makeComputeShaderProgram()
    {
        std::string computeSrc = readFile("./shaders/raytracer.compute");
        if (computeSrc.empty()) return 0;

        GLuint compute = compileShader(GL_COMPUTE_SHADER, computeSrc);
        if (!compute) return 0;

        GLuint prog = glCreateProgram();
        glAttachShader(prog, compute);
        glLinkProgram(prog);

        GLint ok = 0;
        glGetProgramiv(prog, GL_LINK_STATUS, &ok);
        if (!ok)
        {
            char log[2048];
            glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
            std::cout << "Program link error:\n" << log << std::endl;
            return 0;
        }

        glDeleteShader(compute);
        return prog;

    }

    float bump(float lambda, float center, float width)
    {
        float t = (lambda - center) / width;
        return std::exp(-t * t);
    }

    double getLabradoriteIntensity(double n_a, double n_b, double wavelength, double theta_a, double theta_b, double d_a, double d_b, double sigma_a, double sigma_b)
    {
        double l_a = (4.0 * 3.14159265 ) / wavelength * theta_a * n_a * d_a;
        double alpha_a = ((l_a * l_a) * (sigma_a * sigma_a)) / (2.0 * (d_a * d_a));

        double l_b = (4.0 * 3.14159265 ) / wavelength * theta_b * n_b * d_b;
        double alpha_b = ((l_b * l_b) * (sigma_b * sigma_b)) / (2.0 * (d_b * d_b));

        double m = (l_a + l_b) * 0.5;
        double n = (l_a - l_b) * 0.5;

        double exp_a = exp(-alpha_a);
        double exp_b = exp(-alpha_b);
        double exp_a_b = exp(-alpha_a - alpha_b);
        double exp_2a_2b = exp(-2.0 * alpha_a - 2.0 * alpha_b);

        double intensity = (1.0 - exp_2a_2b) * ((1.0 - ((exp_a + exp_b) * cos(m) * cos(n)) / (1.0 + exp_a_b) + 
            ((exp_a - exp_b) * sin(m) * sin(n)) / (1.0 - exp_a_b)) /
            (1.0 + exp_2a_2b - 2.0 * cos(2.0 * m) * exp_a_b));
            
        return intensity;
    }

    GLuint App::makeLookUpTexture()
    {
        // generate a 64x64 lookup texture
        const int size = 256;
        int samples = 32;
        std::vector<float> data(size * size * 3, 0.0f);
        
        // intensity capping variables
        float maxIntensity = 0.0f;
        float maxTheta = 0.0f;
        float maxWavelength = 0.0f;

        for (int j = 0; j < size; j++)
        {
            for (int i = 0; i < size; i++)
            {
                // get perlin value and angle for each pixel
                float x = (i + 0.5f) / size;
                float sinTheta = (j + 0.5f) / size;

                // define parameters for labradorite intensity based on perlin x value
                float da, db, sigma_a, sigma_b;

                if (x <= 0.5f)
                {
                    da = 70;
                    db = 60;
                    sigma_a = 60;
                    sigma_b = 50;
                }
                else if (x <= 0.7f)
                {
                    float t = (x - 0.5f) / (0.7f - 0.5f);
                    da = 70 + (72 - 70) * t;
                    db = 60 + (67 - 60) * t;
                    sigma_a = 60 + (16 - 60) * t;
                    sigma_b = 50 + (16 - 50) * t;
                }
                else if (x <= 0.8f)
                {
                    float t = (x - 0.7f) / (0.8f - 0.7f);
                    da = 72 + (90 - 72) * t;
                    db = 67 + (60 - 67) * t;
                    sigma_a = 16 + (20 - 16) * t;
                    sigma_b = 16;
                }
                else if (x <= 0.9f)
                {
                    float t = (x - 0.8f) / (0.9f - 0.8f);
                    da = 90 + (152 - 90) * t;
                    db = 60;
                    sigma_a = 20;
                    sigma_b = 16;
                }
                else
                {
                    da = 152; 
                    db = 60; 
                    sigma_a = 20; 
                    sigma_b = 16;
                }


                int index = (j * size + i) * 3;

                for (int k = 0; k < 32; k++)
                {
                    float wavelength = 400.0f + k * 10.0f;
                    // 1.5 and 1.6 as ior for labradorite
                    double I = getLabradoriteIntensity(1.5, 1.6, wavelength, sinTheta, sinTheta, da, db, sigma_a, sigma_b);

                    if (I > maxIntensity)
                    {
                        maxIntensity = I;
                        maxTheta = sinTheta;
                        maxWavelength = wavelength;
                    }
                    
                    // convert scale into 255 - 0
                    data[index] += I * bump(wavelength, 610.0f, 50.0f);
                    data[index + 1] += I * bump(wavelength, 545.0f, 45.0f);
                    data[index + 2] += I * bump(wavelength, 450.0f, 35.0f);
                }
            }
        }

        GLuint tex;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0,GL_RGB16F, size, size, 0, GL_RGB, GL_FLOAT, data.data());
        
        return tex;
    }

    void App::updateLightPos()
    {
        float time = SDL_GetTicks() / 1000.0f;
        float radius = 1.5f;
        float speed = 0.5f;
        float x = radius * std::cos(speed * time);
        float z = radius * std::sin(speed * time) - 2.0f;
        glUseProgram(computeProgram);
        glUniform3f(glGetUniformLocation(computeProgram, "uLightPos"), x, 1.5f, z);
    }