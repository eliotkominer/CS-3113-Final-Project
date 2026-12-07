#version 330

uniform sampler2D texture0;
// set from scene.cpp before each player is drawn
uniform float time;
uniform float healthPercent;
uniform float hitFlash;

in vec2 fragTexCoord;
in vec2 fragPosition;

out vec4 finalColor;

const float FLASH_SPEED = 6.0;

void main()
{
    vec4 color = texture(texture0, fragTexCoord);

    // full health means no flashing, almost dead means almost fully red
    float amplitude = 1.0 - healthPercent;
    // sine shifted to go from 0 to 1, then scaled by the amplitude
    float flash = amplitude * (0.5 + 0.5 * sin(time * FLASH_SPEED));

    vec3 red = vec3(1.0, 0.0, 0.0);
    // blend the pixel toward pure red by the flash amount
    vec3 flashed = color.rgb + (red - color.rgb) * flash;

    // getting hit uses the red channel trick from the lecture
    if (hitFlash > 0.0) flashed = vec3(color.r, 0.0, 0.0);

    finalColor = vec4(flashed, color.a);
}
