/*
 * ConexaoWolfStorm.rs — telefone do WolfStorm para o Build.
 * Antes morava em Lib_Wolf/SyntaxWolfstorm.rs; o nome certo e
 * Conexao, como os outros telefones do projeto. Compila a fonte
 * da screen (wolf.c ou a escolhida) e gera os FrontEnd_*.txt.
 */
//	###################################################################
/*
🐺🦀 SyntaxWolfstorm.rs — Módulo de compilação da DSL WolfStorm
═══════════════════════════════════════════════════════════════════════
Responsabilidades:
• Listar arquivos .c disponíveis na raiz
• Compilar um .c com gcc + WolfStorm (headless, sem Wayland/Vulkan)
• Executar o binário temporário para gerar FrontEnd_*.txt
• Verificar se os .txt foram gerados com sucesso

USO:
Este módulo é incluído pelo build.rs via:
#[path = "WolfStorm/ConexaoWolfStorm.rs"]
mod syntax_wolfstorm;
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

use std::fs::{self, OpenOptions};
use std::io::Write;
use std::path::Path;
use std::process::Command;

pub const WOLFSTORM_BIN_TMP: &str = "wolfstorm_gen.tmp";
pub const WOLF_OUTPUT_DIR: &str = "WolfStorm/Output";
pub const FRONTEND_VULKAN_TXT: &str = "FrontEnd_Vulkan.txt";
pub const FRONTEND_WAYLAND_TXT: &str = "FrontEnd_Wayland.txt";

#[derive(Debug, Clone)]
pub struct WolfstormResult {
    pub vulkan_txt_exists: bool,
    pub wayland_txt_exists: bool,
    pub vulkan_txt_size: u64,
    pub wayland_txt_size: u64,
    pub src_file: String,
}

impl WolfstormResult {
    pub fn is_success(&self) -> bool {
        self.vulkan_txt_exists && self.wayland_txt_exists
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

pub fn list_c_files(root: &Path) -> Vec<String> {
    let mut files = Vec::new();
    match fs::read_dir(root) {
        Ok(entries) => {
            for entry in entries.flatten() {
                let path = entry.path();
                if path.is_file() {
                    if let Some(ext) = path.extension() {
                        if ext == "c" {
                            if let Some(name) = path.file_name() {
                                files.push(name.to_string_lossy().to_string());
                            }
                        }
                    }
                }
            }
        }
        Err(e) => {
            log_err(&format!("não consegui ler diretório raiz: {}", e));
        }
    }
    files.sort();
    files
}

pub fn check_generated_files(root: &Path) -> WolfstormResult {
    check_generated_files_in(&root.join(WOLF_OUTPUT_DIR))
}

fn check_generated_files_in(out_dir: &Path) -> WolfstormResult {
    let vulkan = out_dir.join(FRONTEND_VULKAN_TXT);
    let wayland = out_dir.join(FRONTEND_WAYLAND_TXT);
    
    WolfstormResult {
        vulkan_txt_exists: vulkan.exists(),
        wayland_txt_exists: wayland.exists(),
        vulkan_txt_size: fs::metadata(&vulkan).map(|m| m.len()).unwrap_or(0),
        wayland_txt_size: fs::metadata(&wayland).map(|m| m.len()).unwrap_or(0),
        src_file: String::new(),
    }
}

pub fn compile_and_run(root: &Path, src_file: &str) -> Result<WolfstormResult, String> {
    compile_and_run_to(root, src_file, &root.join(WOLF_OUTPUT_DIR))
}

pub fn compile_and_run_to(root: &Path, src_file: &str, output_dir: &Path) -> Result<WolfstormResult, String> {
    let src_path = root.join(src_file);
    if !src_path.exists() {
        return Err(format!("arquivo {} não encontrado", src_file));
    }

    let out_dir = if output_dir.is_absolute() { output_dir.to_path_buf() } else { root.join(output_dir) };
    fs::create_dir_all(&out_dir)
        .map_err(|e| format!("não consegui criar {}: {}", out_dir.display(), e))?;

    let bin_path = root.join(WOLFSTORM_BIN_TMP);
    log_msg(&format!("🐺 compilando {} → {}", src_file, WOLFSTORM_BIN_TMP));

    let mut cmd = Command::new("gcc");
    cmd.current_dir(root);
    cmd.args([
        "-std=c11",
        "-Wall",
        "-Wextra",
        "-Wno-unused-parameter",
        "-O2",
        "-I.",
        "-IWolfStorm",
        "-ICreator/DogHat",
        "-ICreator/BatGalaxy",
        "-Ibackend",
        "-ILibs",
    ]);
    cmd.arg(&src_path);
    cmd.arg("-o").arg(&bin_path);
    cmd.args(["-lm"]);

    let output = cmd.output()
        .map_err(|e| format!("falha ao executar gcc: {}", e))?;

    if !output.status.success() {
        let stderr = String::from_utf8_lossy(&output.stderr);
        log_err("❌ gcc falhou na compilação da DSL");
        eprintln!("{}", stderr);
        append_build_log(&format!("[✗] gcc stderr:\n{}", stderr));
        return Err("gcc falhou".to_string());
    }

    log_info(&format!("✅ {} compilado com sucesso", src_file));
    log_msg("executando gerador (headless)...");

    let log_file = OpenOptions::new()
        .create(true)
        .append(true)
        .open("build.log")
        .ok();

    let status = if let Some(f) = log_file {
        Command::new(&bin_path)
            .arg(&out_dir)
            .current_dir(root)
            .stdout(f.try_clone().unwrap())
            .stderr(f)
            .status()
    } else {
        Command::new(&bin_path)
            .arg(&out_dir)
            .current_dir(root)
            .status()
    };

    match status {
        Ok(s) if s.success() => log_info("✅ gerador executado com sucesso"),
        Ok(s) => {
            let code = s.code().unwrap_or(-1);
            log_warn(&format!("⚠️  gerador saiu com código {}", code));
        }
        Err(e) => {
            log_err(&format!("falha ao executar gerador: {}", e));
        }
    }

    if bin_path.exists() {
        let _ = fs::remove_file(&bin_path);
        log_msg("binário temporário removido");
    }

    let mut result = check_generated_files_in(&out_dir);
    result.src_file = src_file.to_string();

    if result.vulkan_txt_exists {
        log_info(&format!("{}  ({} bytes)", FRONTEND_VULKAN_TXT, result.vulkan_txt_size));
    } else {
        log_err(&format!("{} NÃO gerado", FRONTEND_VULKAN_TXT));
    }

    if result.wayland_txt_exists {
        log_info(&format!("{} ({} bytes)", FRONTEND_WAYLAND_TXT, result.wayland_txt_size));
    } else {
        log_err(&format!("{} NÃO gerado", FRONTEND_WAYLAND_TXT));
    }

    if result.is_success() {
        Ok(result)
    } else {
        Err("alguns arquivos .txt não foram gerados".to_string())
    }
}

pub fn compile_default(root: &Path) -> Result<WolfstormResult, String> {
    let wolf_c = "wolf.c";
    let wolf_path = root.join(wolf_c);
    if !wolf_path.exists() {
        return Err("wolf.c não encontrado na raiz".to_string());
    }
    compile_and_run(root, wolf_c)
}

pub fn print_result(result: &WolfstormResult) {
    println!();
    if result.is_success() {
        println!("✅ WOLFSTORM concluído!");
    } else {
        println!("⚠️  WOLFSTORM concluído com problemas");
    }
    println!("  📂 {}/", WOLF_OUTPUT_DIR);
    if result.vulkan_txt_exists {
        println!("     ├── 📄 {}  ({} bytes)", FRONTEND_VULKAN_TXT, result.vulkan_txt_size);
    } else {
        println!("     ├── ❌ {}  (AUSENTE)", FRONTEND_VULKAN_TXT);
    }
    if result.wayland_txt_exists {
        println!("     └── 📄 {} ({} bytes)", FRONTEND_WAYLAND_TXT, result.wayland_txt_size);
    } else {
        println!("     └── ❌ {}  (AUSENTE)", FRONTEND_WAYLAND_TXT);
    }
}

pub fn interactive_select(root: &Path) -> Option<String> {
    let files = list_c_files(root);
    if files.is_empty() {
        log_err("Nenhum arquivo .c encontrado na raiz!");
        return None;
    }

    println!();
    println!("📂 Arquivos .c disponíveis na raiz:");
    println!();
    for (i, f) in files.iter().enumerate() {
        println!("  {:2}) 📄 {}", i + 1, f);
    }
    println!();
    print!("Escolha o arquivo .c que usa a DSL WolfStorm [1-{}]: ", files.len());
    std::io::Write::flush(&mut std::io::stdout()).ok();

    let mut input = String::new();
    if std::io::stdin().read_line(&mut input).is_err() {
        log_err("erro ao ler entrada");
        return None;
    }

    match input.trim().parse::<usize>() {
        Ok(n) if n >= 1 && n <= files.len() => Some(files[n - 1].clone()),
        Ok(_) => {
            log_err("opção fora do intervalo");
            None
        }
        Err(_) => {
            log_err("entrada inválida");
            None
        }
    }
}
