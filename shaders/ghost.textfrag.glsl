#version 450
layout(location = 0) in vec2 v_uv;
layout(location = 1) in vec4 v_color;
layout(location = 0) out vec4 out_color;
layout(set = 0, binding = 0) uniform sampler2D u_atlas;
layout(push_constant) uniform Push { vec2 screen_size; float is_text; float pad; } pc;
void main() {
    if (pc.is_text > 0.5) {
        float a = texture(u_atlas, v_uv).r;
        out_color = vec4(v_color.rgb, v_color.a * a);
    } else { out_color = v_color; }
}
