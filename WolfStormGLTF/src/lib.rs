//! Rust-to-C glTF 2.0 importer used by the Hamster Vulkan runtime.
//!
//! The first runtime slice imports static triangle meshes, node transforms,
//! UV0, normals and base-color factors. Textures, skins and animations are
//! intentionally left for later versions of the bridge.

use gltf::{mesh::Mode, Node, Scene};
use std::{ffi::{CStr, c_char}, path::Path, ptr, slice};

#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct VfoxGltfVertex {
    pub position: [f32; 3],
    pub normal: [f32; 3],
    pub uv0: [f32; 2],
    pub color: [f32; 4],
}

#[repr(C)]
#[derive(Clone, Copy)]
pub struct VfoxGltfPrimitiveView {
    pub vertices: *const VfoxGltfVertex,
    pub vertex_count: usize,
    pub indices: *const u32,
    pub index_count: usize,
    pub base_color: [f32; 4],
    pub metallic: f32,
    pub roughness: f32,
}

#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct VfoxGltfBounds {
    pub min: [f32; 3],
    pub max: [f32; 3],
    pub valid: u32,
}

struct OwnedPrimitive {
    vertices: Vec<VfoxGltfVertex>,
    indices: Vec<u32>,
    base_color: [f32; 4],
    metallic: f32,
    roughness: f32,
}

pub struct VfoxGltfScene {
    primitives: Vec<OwnedPrimitive>,
    bounds: VfoxGltfBounds,
}

impl Default for VfoxGltfPrimitiveView {
    fn default() -> Self {
        Self {
            vertices: ptr::null(), vertex_count: 0,
            indices: ptr::null(), index_count: 0,
            base_color: [1.0; 4], metallic: 0.0, roughness: 1.0,
        }
    }
}

fn mat_mul(a: [[f32; 4]; 4], b: [[f32; 4]; 4]) -> [[f32; 4]; 4] {
    let mut out = [[0.0; 4]; 4];
    for col in 0..4 {
        for row in 0..4 {
            out[col][row] = (0..4).map(|k| a[k][row] * b[col][k]).sum();
        }
    }
    out
}

fn transform_position(m: [[f32; 4]; 4], p: [f32; 3]) -> [f32; 3] {
    [
        m[0][0] * p[0] + m[1][0] * p[1] + m[2][0] * p[2] + m[3][0],
        m[0][1] * p[0] + m[1][1] * p[1] + m[2][1] * p[2] + m[3][1],
        m[0][2] * p[0] + m[1][2] * p[1] + m[2][2] * p[2] + m[3][2],
    ]
}

fn transform_normal(m: [[f32; 4]; 4], n: [f32; 3]) -> [f32; 3] {
    let v = [
        m[0][0] * n[0] + m[1][0] * n[1] + m[2][0] * n[2],
        m[0][1] * n[0] + m[1][1] * n[1] + m[2][1] * n[2],
        m[0][2] * n[0] + m[1][2] * n[1] + m[2][2] * n[2],
    ];
    normalize(v)
}

fn normalize(v: [f32; 3]) -> [f32; 3] {
    let len = (v[0] * v[0] + v[1] * v[1] + v[2] * v[2]).sqrt();
    if len > 1.0e-8 { [v[0] / len, v[1] / len, v[2] / len] } else { [0.0, 1.0, 0.0] }
}

fn update_bounds(bounds: &mut VfoxGltfBounds, p: [f32; 3]) {
    if bounds.valid == 0 {
        bounds.min = p;
        bounds.max = p;
        bounds.valid = 1;
        return;
    }
    for axis in 0..3 {
        bounds.min[axis] = bounds.min[axis].min(p[axis]);
        bounds.max[axis] = bounds.max[axis].max(p[axis]);
    }
}

fn append_node(
    node: Node<'_>, parent: [[f32; 4]; 4], buffers: &[gltf::buffer::Data],
    out: &mut VfoxGltfScene,
) -> Result<(), String> {
    let world = mat_mul(parent, node.transform().matrix());
    if let Some(mesh) = node.mesh() {
        for primitive in mesh.primitives() {
            if primitive.mode() != Mode::Triangles {
                continue;
            }
            let reader = primitive.reader(|buffer| buffers.get(buffer.index()).map(|b| b.0.as_slice()));
            let positions: Vec<[f32; 3]> = reader.read_positions()
                .ok_or_else(|| format!("mesh {} primitiva sem POSITION", mesh.index()))?
                .map(|p| transform_position(world, p)).collect();
            if positions.is_empty() { continue; }

            let raw_normals: Option<Vec<[f32; 3]>> = reader.read_normals()
                .map(|values| values.map(|n| transform_normal(world, n)).collect());
            let uvs: Vec<[f32; 2]> = reader.read_tex_coords(0)
                .map(|values| values.into_f32().collect())
                .unwrap_or_else(|| vec![[0.0; 2]; positions.len()]);
            let indices: Vec<u32> = reader.read_indices()
                .map(|values| values.into_u32().collect())
                .unwrap_or_else(|| (0..positions.len() as u32).collect());

            if uvs.len() != positions.len() || indices.iter().any(|&i| i as usize >= positions.len()) {
                return Err(format!("mesh {} contém accessor incompatível", mesh.index()));
            }

            let pbr = primitive.material().pbr_metallic_roughness();
            let base_color = pbr.base_color_factor();
            let mut vertices = Vec::with_capacity(positions.len());
            for i in 0..positions.len() {
                update_bounds(&mut out.bounds, positions[i]);
                vertices.push(VfoxGltfVertex {
                    position: positions[i],
                    normal: raw_normals.as_ref().and_then(|n| n.get(i).copied()).unwrap_or([0.0; 3]),
                    uv0: uvs[i],
                    color: base_color,
                });
            }
            if raw_normals.is_none() {
                for tri in indices.chunks_exact(3) {
                    let a = vertices[tri[0] as usize].position;
                    let b = vertices[tri[1] as usize].position;
                    let c = vertices[tri[2] as usize].position;
                    let u = [b[0]-a[0], b[1]-a[1], b[2]-a[2]];
                    let v = [c[0]-a[0], c[1]-a[1], c[2]-a[2]];
                    let n = normalize([u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2], u[0]*v[1]-u[1]*v[0]]);
                    for &idx in tri { vertices[idx as usize].normal = n; }
                }
            }
            out.primitives.push(OwnedPrimitive {
                vertices, indices, base_color,
                metallic: pbr.metallic_factor(), roughness: pbr.roughness_factor(),
            });
        }
    }

    for child in node.children() {
        append_node(child, world, buffers, out)?;
    }
    Ok(())
}

fn import(path: &Path) -> Result<VfoxGltfScene, String> {
    let (document, buffers, _images) = gltf::import(path)
        .map_err(|e| format!("falha ao importar glTF: {e}"))?;
    let scene: Scene<'_> = document.default_scene()
        .or_else(|| document.scenes().next())
        .ok_or_else(|| "asset glTF sem cena".to_string())?;
    let identity = [[1.0,0.0,0.0,0.0],[0.0,1.0,0.0,0.0],[0.0,0.0,1.0,0.0],[0.0,0.0,0.0,1.0]];
    let mut out = VfoxGltfScene { primitives: Vec::new(), bounds: VfoxGltfBounds::default() };
    for node in scene.nodes() { append_node(node, identity, &buffers, &mut out)?; }
    if out.primitives.is_empty() { return Err("cena glTF sem primitivas triangulares com POSITION".into()); }
    Ok(out)
}

unsafe fn write_error(dst: *mut c_char, cap: usize, message: &str) {
    if dst.is_null() || cap == 0 { return; }
    let bytes = message.as_bytes();
    let n = bytes.len().min(cap - 1);
    ptr::copy_nonoverlapping(bytes.as_ptr(), dst.cast::<u8>(), n);
    *dst.add(n) = 0;
}

/// Loads a `.gltf` or `.glb` scene. Returned memory remains valid until free.
#[no_mangle]
pub unsafe extern "C" fn vfox_gltf_load(path: *const c_char,
                                        error_out: *mut c_char,
                                        error_capacity: usize) -> *mut VfoxGltfScene {
    if path.is_null() {
        write_error(error_out, error_capacity, "caminho nulo");
        return ptr::null_mut();
    }
    let path = match CStr::from_ptr(path).to_str() {
        Ok(p) => p,
        Err(_) => { write_error(error_out, error_capacity, "caminho não UTF-8"); return ptr::null_mut(); }
    };
    match std::panic::catch_unwind(|| import(Path::new(path))) {
        Ok(Ok(scene)) => Box::into_raw(Box::new(scene)),
        Ok(Err(e)) => { write_error(error_out, error_capacity, &e); ptr::null_mut() }
        Err(_) => { write_error(error_out, error_capacity, "panic interno no importador glTF"); ptr::null_mut() }
    }
}

#[no_mangle]
pub unsafe extern "C" fn vfox_gltf_primitive_count(scene: *const VfoxGltfScene) -> usize {
    scene.as_ref().map_or(0, |s| s.primitives.len())
}

#[no_mangle]
pub unsafe extern "C" fn vfox_gltf_get_primitive(scene: *const VfoxGltfScene,
                                                   index: usize,
                                                   out: *mut VfoxGltfPrimitiveView) -> bool {
    if scene.is_null() || out.is_null() { return false; }
    let scene = &*scene;
    let Some(p) = scene.primitives.get(index) else { return false; };
    *out = VfoxGltfPrimitiveView {
        vertices: p.vertices.as_ptr(), vertex_count: p.vertices.len(),
        indices: p.indices.as_ptr(), index_count: p.indices.len(),
        base_color: p.base_color, metallic: p.metallic, roughness: p.roughness,
    };
    true
}

#[no_mangle]
pub unsafe extern "C" fn vfox_gltf_copy_primitive_vertices(scene: *const VfoxGltfScene,
                                                               index: usize,
                                                               dst: *mut VfoxGltfVertex,
                                                               capacity: usize) -> usize {
    if scene.is_null() || dst.is_null() { return 0; }
    let Some(p) = (&(*scene).primitives).get(index) else { return 0; };
    if capacity < p.vertices.len() { return 0; }
    ptr::copy_nonoverlapping(p.vertices.as_ptr(), dst, p.vertices.len());
    p.vertices.len()
}

#[no_mangle]
pub unsafe extern "C" fn vfox_gltf_copy_primitive_indices(scene: *const VfoxGltfScene,
                                                              index: usize,
                                                              dst: *mut u32,
                                                              capacity: usize) -> usize {
    if scene.is_null() || dst.is_null() { return 0; }
    let Some(p) = (&(*scene).primitives).get(index) else { return 0; };
    if capacity < p.indices.len() { return 0; }
    ptr::copy_nonoverlapping(p.indices.as_ptr(), dst, p.indices.len());
    p.indices.len()
}

#[no_mangle]
pub unsafe extern "C" fn vfox_gltf_get_bounds(scene: *const VfoxGltfScene,
                                                out: *mut VfoxGltfBounds) -> bool {
    if scene.is_null() || out.is_null() { return false; }
    *out = (*scene).bounds;
    true
}

#[no_mangle]
pub unsafe extern "C" fn vfox_gltf_free(scene: *mut VfoxGltfScene) {
    if !scene.is_null() { drop(Box::from_raw(scene)); }
}

/// Helper to make C-side copies from borrowed slices while the scene is alive.
#[no_mangle]
pub unsafe extern "C" fn vfox_gltf_copy_vertices(view: *const VfoxGltfPrimitiveView,
                                                   dst: *mut VfoxGltfVertex,
                                                   capacity: usize) -> usize {
    if view.is_null() || dst.is_null() { return 0; }
    let view = &*view;
    if capacity < view.vertex_count { return 0; }
    ptr::copy_nonoverlapping(view.vertices, dst, view.vertex_count);
    view.vertex_count
}

#[no_mangle]
pub unsafe extern "C" fn vfox_gltf_copy_indices(view: *const VfoxGltfPrimitiveView,
                                                  dst: *mut u32,
                                                  capacity: usize) -> usize {
    if view.is_null() || dst.is_null() { return 0; }
    let view = &*view;
    if capacity < view.index_count { return 0; }
    let src = slice::from_raw_parts(view.indices, view.index_count);
    ptr::copy_nonoverlapping(src.as_ptr(), dst, src.len());
    src.len()
}
