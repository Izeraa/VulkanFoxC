//	###################################################################
/*
🐹🦀 SyntaxHamster.rs — Módulo de compilação da Engine Hamster
═══════════════════════════════════════════════════════════════════════
Responsabilidades:
• Compilar Hamster_EntryPoint.c + Hamster_*.c → Hamster_Window/output/VulkanFox.bin
• Linkar com Wayland, Vulkan, xkbcommon, dl, m
• Copiar o binário para o destino pedido pelo build.rs (Output/.stage/)
• Verificar se o binário foi gerado com sucesso

USO:
Este módulo é incluído pelo build.rs via:
    #[path = "Hamster_Window/SyntaxHamster.rs"]
    mod syntax_hamster;

CORREÇÕES APLICADAS:
✅ Removidos espaços extras nas strings de HAMSTER_SOURCES
   (ex: "Hamster_EntryPoint.c " → "Hamster_EntryPoint.c")
✅ Indentação padronizada
✅ Removidos espaços extras em mensagens de log
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

use std::fs::{self, OpenOptions};
use std::io::Write;
use std::path::Path;
use std::process::Command;

pub const HAMSTER_DIR: &str = "Hamster_Window";
/// Saída própria da engine: Hamster_Window/output/
pub const HAMSTER_OUTPUT_DIR: &str = "output";
pub const TURTLE_BIN: &str = "VulkanFox.bin";

pub const HAMSTER_SOURCES: &[&str] = &[
    "Hamster_EntryPoint.c",
    "Hamster_Window.c",
    "Hamster_Wayland.c",
    "Hamster_Vulkan.c",
    "Hamster_Parse.c",
    "Hamster_Gltf.c",
    "Hamster_Render.c",
    "Hamster_Input.c",
    "Hamster_Paths.c",
];

pub const HAMSTER_LIBS: &[&str] = &[
    "-lwayland-client",
    "-lvulkan",
    "-lxkbcommon",
    "-ldl",
    "-lm",
];

#[derive(Debug, Clone)]
pub struct HamsterResult {
    pub bin_exists: bool,
    pub bin_size: u64,
    pub bin_path: String,
    /// Cópia local gerada em Hamster_Window/output/
    pub local_bin: String,
    pub sources_compiled: Vec<String>,
}

impl HamsterResult {
    pub fn is_success(&self) -> bool {
        self.bin_exists
    }
}

pub fn log_info(msg: &str) {
    println!("[✓] {}", msg);
    append_build_log(&format!("[✓] {}", msg));
}

pub fn log_warn(msg: &str) {
    println!("[!] {}", msg);
    append_build_log(&format!("[!] {}", msg));
}

pub fn log_err(msg: &str) {
    println!("[✗] {}", msg);
    append_build_log(&format!("[✗] {}", msg));
}

pub fn log_msg(msg: &str) {
    println!("[i] {}", msg);
    append_build_log(&format!("[i] {}", msg));
}

fn append_build_log(msg: &str) {
    if let Ok(mut f) = OpenOptions::new()
        .create(true)
        .append(true)
        .open("build.log")
    {
        let _ = writeln!(f, "{}", msg);
    }
}

pub fn check_generated_bin(_root: &Path, dest_bin: &Path) -> HamsterResult {
    HamsterResult {
        bin_exists: dest_bin.exists(),
        bin_size: fs::metadata(dest_bin).map(|m| m.len()).unwrap_or(0),
        bin_path: dest_bin.to_string_lossy().to_string(),
        local_bin: String::new(),
        sources_compiled: Vec::new(),
    }
}

pub fn compile_engine(root: &Path, dest_bin: &Path, enable_gltf: bool) -> Result<HamsterResult, String> {
    let hw = root.join(HAMSTER_DIR);
    let entry = hw.join("Hamster_EntryPoint.c");

    if !entry.exists() {
        return Err(format!("{}/Hamster_EntryPoint.c não encontrado", HAMSTER_DIR));
    }

    // A engine é sempre gerada primeiro em Hamster_Window/output/
    let local_dir = hw.join(HAMSTER_OUTPUT_DIR);
    let local_bin = local_dir.join(TURTLE_BIN);

    log_msg(&format!("🐿️ compilando runtime Hamster da Squirrel UI → {}", local_bin.display()));

    fs::create_dir_all(&local_dir)
        .map_err(|e| format!("não consegui criar {}: {}", local_dir.display(), e))?;

    let mut cmd = Command::new("gcc");
    cmd.args(["-std=c11", "-Wall", "-Wextra", "-Wno-unused-parameter", "-O2"]);
    if !enable_gltf { cmd.arg("-DVFOX_NO_GLTF=1"); }
    // Includes absolutos: não dependem do diretório de onde o build foi chamado
    cmd.arg(format!("-I{}", hw.display()));
    cmd.arg(format!("-I{}", root.join("Libs").display()));
    cmd.arg(format!("-I{}", root.join("backend").display()));
    cmd.arg(format!("-I{}", root.join("Creator/BatGalaxy").display()));
    cmd.arg(root.join("Creator/BatGalaxy/BatGalaxy.c"));

    let mut sources_compiled = Vec::new();
    for src in HAMSTER_SOURCES {
        if !enable_gltf && *src == "Hamster_Gltf.c" { continue; }
        let path = hw.join(src);
        if path.exists() {
            cmd.arg(&path);
            sources_compiled.push(src.to_string());
            log_msg(&format!("  📄 {}", src));
        } else {
            log_warn(&format!("  ⚠️  {} ausente", src));
        }
    }

    let xdg = root.join("Libs").join("xdg-shell-protocol.c");
    if xdg.exists() {
        cmd.arg(&xdg);
        sources_compiled.push("xdg-shell-protocol.c".to_string());
    }

    cmd.arg("-o").arg(&local_bin);
    for lib in HAMSTER_LIBS {
        cmd.arg(lib);
    }

    let output = cmd.output()
        .map_err(|e| format!("falha ao executar gcc: {}", e))?;

    if !output.status.success() {
        let stderr = String::from_utf8_lossy(&output.stderr);
        log_err("❌ gcc falhou ao compilar o runtime Hamster da Squirrel UI");
        eprintln!("{}", stderr);
        append_build_log(&format!("[✗] gcc stderr:\n{}", stderr));
        return Err("gcc falhou".to_string());
    }

    log_info("✅ runtime Hamster da Squirrel UI compilado com sucesso");
    log_info(&format!("ELF local: {}", local_bin.display()));

    // Copia para o destino pedido por quem chamou (ex.: Output/.stage/)
    if dest_bin != local_bin.as_path() {
        if let Some(parent) = dest_bin.parent() {
            fs::create_dir_all(parent)
                .map_err(|e| format!("não consegui criar {}: {}", parent.display(), e))?;
        }
        fs::copy(&local_bin, dest_bin)
            .map_err(|e| format!("não consegui copiar para {}: {}", dest_bin.display(), e))?;
        log_info(&format!("ELF copiado: {}", dest_bin.display()));
    }

    let mut result = check_generated_bin(root, dest_bin);
    result.local_bin = local_bin.to_string_lossy().to_string();
    result.sources_compiled = sources_compiled;

    if result.bin_exists {
        log_info(&format!("{} ({} bytes)", TURTLE_BIN, result.bin_size));
        Ok(result)
    } else {
        Err("binário não foi gerado".to_string())
    }
}

pub fn compile_default(root: &Path) -> Result<HamsterResult, String> {
    // Só a saída própria: Hamster_Window/output/VulkanFox.bin
    let dest_bin = root.join(HAMSTER_DIR).join(HAMSTER_OUTPUT_DIR).join(TURTLE_BIN);
    compile_engine(root, &dest_bin, true)
}

pub fn print_result(result: &HamsterResult) {
    println!();
    if result.is_success() {
        println!("✅ SQUIRREL UI (runtime Hamster) compilada!");
    } else {
        println!("❌ compilação da Squirrel UI falhou");
    }
    println!("  📄 {} ({} bytes)", result.bin_path, result.bin_size);
    if !result.local_bin.is_empty() {
        println!("  📁 saída local: {}", result.local_bin);
    }
    println!("  📚 {} arquivos compilados:", result.sources_compiled.len());
    for src in &result.sources_compiled {
        println!("     ├── {}", src);
    }
}

pub fn list_sources(root: &Path) -> Vec<(String, bool)> {
    let hw = root.join(HAMSTER_DIR);
    let mut sources = Vec::new();
    for src in HAMSTER_SOURCES {
        let path = hw.join(src);
        sources.push((src.to_string(), path.exists()));
    }
    let xdg = root.join("Libs").join("xdg-shell-protocol.c");
    sources.push(("xdg-shell-protocol.c".to_string(), xdg.exists()));
    sources
}
