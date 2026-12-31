//iris_replace_glsl_version
precision highp float;
uniform sampler2D p_texture;

in vec4 v_color;
in vec2 v_uv;
// unused
in float v_z;

out vec4 FragColor;
uniform int p_texture_provided;

void main() {
    if (p_texture_provided == 0) {
        discard;
    }
    float alpha = texture(p_texture, v_uv).r * v_color.a;
    // gamma correct to linear
    alpha = pow(alpha, 2.2);
    // sharpen edges
    alpha = pow(alpha, 0.5);
    // back to sRGB
    alpha = pow(alpha, 1.0 / 2.2);
    if (alpha <= 0.0) discard;
    vec3 rgb = v_color.xyz * alpha;

    FragColor = vec4(rgb, alpha);
}
