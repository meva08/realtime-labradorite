#pragma once
#include <SDL3/SDL.h>
#include <GL/glew.h> 
#include <vector>

class SkyBox
{
    private:
        unsigned int cubemapTexture;

        GLuint front;
        GLuint back;
        GLuint top;
        GLuint bottom;
        GLuint left;
        GLuint right;
        
        // location of cube face images
        std::string facesCubemap[6] =
        {
            "./images/left.png",
            "./images/right.png",
            "./images/bottom.png",
            "./images/top.png",
            "./images/front.png",
            "./images/back.png",
        };


    public:
        GLuint makeSkyBox();

};