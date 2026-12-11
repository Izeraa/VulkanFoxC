//	###################################################################
/*
🖥️🦀 SyntaxWayland.rs — Módulo de geração do protocolo Wayland
═══════════════════════════════════════════════════════════════════════
Responsabilidades:
• Localizar o XML do protocolo (wayland-protocols)
• Rodar wayland-scanner: client-header + private-code
• Gravar os arquivos gerados em Libs/

Gera, para cada protocolo de PROTOCOLS:
    Libs/<nome>-client-protocol.h
    Libs/<nome>-protocol.c

Onde procura o XML (nesta ordem):
    1. variável de ambiente WAYLAND_PROTOCOLS_DIR
    2. /usr/share/wayland-protocols
    3. pkg-config --variable=pkgdatadir wayland-protocols

Se o XML não existir mas os arquivos já estiverem em Libs/, reaproveita
os existentes (aviso, não erro).

USO:
    #[path = "Hamster_Window/SyntaxWayland.rs"]
    mod syntax_wayland;

    syntax_wayland::generate(&root)
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

use std::fs::{self, OpenOptions};
use std::io::Write;
use std::path::{Path, PathBuf};
use std::process::Command;

pub const OUTPUT_DIR: &str = "Libs";
pub const SCANNER: &str = "wayland-scanner";
const DEFAULT_PROTOCOLS_DIR: &str = "/usr/share/wayland-protocols";

/// (nome, caminho do XML relativo ao diretório do wayland-protocols)
pub const PROTOCOLS: &[(&str, &str)] = &[("xdg-shell", "stable/xdg-shell/xdg-shell.xml")];

#[derive(Debug, Clone)]
pub struct WaylandFile {
    pub name: String,
    pub header: PathBuf,
    pub source: PathBuf,
    /// true = gerado agora; false = reaproveitado de Libs/
    pub regenerated: bool,
}

#[derive(Debug, Clone)]
pub struct WaylandResult {
    pub files: Vec<WaylandFile>,
}

impl WaylandResult {
    pub fn is_success(&self) -> bool {
        !self.files.is_empty() && self.files.iter().all(|f| f.header.exists() && f.source.exists())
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
    if let Ok(mut f) = OpenOptions::new().create(true).append(true).open("build.log") {
        let _ = writeln!(f, "{}", msg);
    }
}

/// Procura o XML do protocolo nas pastas conhecidas.
pub fn find_xml(rel: &str) -> Option<PathBuf> {
    let mut bases: Vec<PathBuf> = Vec::new();

    if let Ok(d) = std::env::var("WAYLAND_PROTOCOLS_DIR") {
        if !d.is_empty() {
            bases.push(PathBuf::from(d));
        }
    }
    bases.push(PathBuf::from(DEFAULT_PROTOCOLS_DIR));

    if let Ok(o) = Command::new("pkg-config")
        .args(["--variable=pkgdatadir", "wayland-protocols"])
        .output()
    {
        let d = String::from_utf8_lossy(&o.stdout).trim().to_string();
        if !d.is_empty() {
            bases.push(PathBuf::from(d));
        }
    }

    bases.into_iter().map(|b| b.join(rel)).find(|p| p.exists())
}

fn run_scanner(kind: &str, xml: &Path, out: &Path) -> Result<(), String> {
    let o = Command::new(SCANNER)
        .arg(kind)
        .arg(xml)
        .arg(out)
        .output()
        .map_err(|e| format!("falha ao executar {}: {}", SCANNER, e))?;

    if o.status.success() {
        return Ok(());
    }

    let stderr = String::from_utf8_lossy(&o.stderr);
    log_err(&format!("{} {} falhou", SCANNER, kind));
    eprintln!("{}", stderr);
    append_build_log(&format!("[✗] {} stderr:\n{}", SCANNER, stderr));
    Err(format!("{} {} falhou", SCANNER, kind))
}

/// Gera (ou reaproveita) os arquivos de todos os protocolos de PROTOCOLS.
pub fn generate(root: &Path) -> Result<WaylandResult, String> {
    let out_dir = root.join(OUTPUT_DIR);
    fs::create_dir_all(&out_dir)
        .map_err(|e| format!("não consegui criar {}: {}", out_dir.display(), e))?;

    let mut files = Vec::new();

    for (name, rel) in PROTOCOLS {
        let header = out_dir.join(format!("{}-client-protocol.h", name));
        let source = out_dir.join(format!("{}-protocol.c", name));

        match find_xml(rel) {
            Some(xml) => {
                log_msg(&format!("🖥️  {} ← {}", name, xml.display()));
                run_scanner("client-header", &xml, &header)?;
                run_scanner("private-code", &xml, &source)?;
                log_info(&format!("protocolo {} gerado em {}", name, out_dir.display()));
                files.push(WaylandFile {
                    name: name.to_string(),
                    header,
                    source,
                    regenerated: true,
                });
            }
            None if header.exists() && source.exists() => {
                log_warn(&format!("XML de {} não encontrado — reaproveitando {}", name, out_dir.display()));
                files.push(WaylandFile {
                    name: name.to_string(),
                    header,
                    source,
                    regenerated: false,
                });
            }
            None => {
                return Err(format!(
                    "{} não encontrado (instale wayland-protocols ou defina WAYLAND_PROTOCOLS_DIR)",
                    rel
                ));
            }
        }
    }

    Ok(WaylandResult { files })
}

pub fn print_result(result: &WaylandResult) {
    println!();
    if result.is_success() {
        println!("✅ PROTOCOLO WAYLAND pronto!");
    } else {
        println!("❌ PROTOCOLO WAYLAND incompleto");
    }
    for f in &result.files {
        let how = if f.regenerated { "gerado" } else { "reaproveitado" };
        println!("  🖥️  {} ({})", f.name, how);
        println!("     ├── {}", f.header.display());
        println!("     └── {}", f.source.display());
    }
}
