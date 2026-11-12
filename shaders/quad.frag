#version 430 core

in vec2 uv;
out vec4 FragColor;

uniform sampler2D tex;

void main()
{
    vec3 c = texture(tex, uv).rgb;

    // gamma correction
    FragColor = vec4(pow(c, vec3(1.0 / 2.2)), 1.0);
}