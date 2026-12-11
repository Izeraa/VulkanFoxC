#version 450
// unlit.frag — cor do vértice, sem iluminação (primeiro passo do 3D)
layout(location = 0) in vec4 v_color;
layout(location = 1) in vec3 v_normal;
layout(location = 2) in vec2 v_uv;

layout(location = 0) out vec4 out_color;

void main() {
    out_color = vec4(v_color.rgb, 1.0);   // 3D opaco
}
