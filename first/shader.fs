#version 330 core
out vec4 FragColor;

in vec2 TexCoords;

uniform vec3 objectColor;
uniform sampler2D texture1;
uniform bool useTexture; // 用來控制這部分是要畫貼圖還是畫單色

void main()
{
    if(useTexture) {
        FragColor = texture(texture1, TexCoords);
    } else {
        FragColor = vec4(objectColor, 1.0);
    }
}