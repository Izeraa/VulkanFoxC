// ###################################################################
/*
🦊 build.rs — Squirrel Build System (VulkanFox)

Pipeline (sempre nesta ordem):
  WolfStormGLSL (Cargo + Naga: GLSL → SPIR-V)
  → WolfStorm   (DSL .c → FrontEnd_*.txt)
  → Wayland     (xdg-shell)
  → Backends    (Turtle + Hare em .bin; DataRabbit e headers disponíveis)
  → Hamster     (engine → VulkanFox.bin)
  → Output/<modo>/  (montagem do layout do modo)

REGRA DE RESILIÊNCIA (vale para todo o build):
  O Build System é resiliente a falhas. Um erro de compilação é
  REGISTRADO (terminal + build.log), mas NUNCA encerra o programa nem
  impede a construção das outras partes da UI. Toda etapa roda dentro
  de step(): se devolver false ou der panic, o build avisa e segue.
  No fim, summary() lista as etapas que falharam.

Tudo é gerado UMA vez em Output/.stage/ e depois cada modo só copia
o que precisa. Assim "compilar tudo" não recompila a engine 5 vezes.

Modos (Output/<pasta>):
  2D     camadas 151-200   layout Libraries
  1D     camada  201       layout Flat
  9L     camadas 202-210   layout Flat
  3D     camadas 1-150     layout Libraries (segue o 2D)
  3DMAX  camadas 1-200     layout Libraries (segue o 2D) — o antigo 200L
*/
// ###################################################################

#![allow(dead_code)]

use std::cell::Cell;
use std::env;
use std::fs::{self, OpenOptions};
use std::io::{self, Write};
use std::path::{Path, PathBuf};
use std::process::Command;
use std::panic::{self, AssertUnwindSafe};
use std::sync::atomic::{AtomicUsize, Ordering};
use std::sync::Mutex;

/// Identidade da interface e do runtime que a apresenta.
const UI_NAME: &str = "Squirrel";
const UI_RUNTIME_NAME: &str = "Hamster";

#[path = "Hamster_Window/SyntaxHamster.rs"]
mod syntax_hamster;

#[path = "WolfStorm/ConexaoWolfStorm.rs"]
mod syntax_wolfstorm;

#[path = "Hamster_Window/SyntaxWayland.rs"]
mod syntax_wayland;

/* ===================================================================
Cores, contadores e log
=================================================================== */
const NC: &str = "\x1b[0m";
const RED: &str = "\x1b[31m";
const GREEN: &str = "\x1b[32m";
const YELLOW: &str = "\x1b[33m";
const BLUE: &str = "\x1b[34m";
const MAGENTA: &str = "\x1b[35m";
const CYAN: &str = "\x1b[36m";
const BOLD: &str = "\x1b[1m";

static WARNS: AtomicUsize = AtomicUsize::new(0);
static ERRS: AtomicUsize = AtomicUsize::new(0);
/// Etapas que falharam na ação atual (mostradas no summary)
static FAILED: Mutex<Vec<String>> = Mutex::new(Vec::new());

fn init_log() {
    if let Ok(mut f) = OpenOptions::new()
        .create(true)
        .write(true)
        .truncate(true)
        .open("build.log")
    {
        let _ = writeln!(f, "🦊 Squirrel Build System — log iniciado");
    }
}

fn log_write(msg: &str) {
    if let Ok(mut f) = OpenOptions::new().create(true).append(true).open("build.log") {
        let _ = writeln!(f, "{}", msg);
    }
}

fn info(msg: impl AsRef<str>) {
    println!("{GREEN}[✓]{NC} {}", msg.as_ref());
    log_write(&format!("[✓] {}", msg.as_ref()));
}

fn warn(msg: impl AsRef<str>) {
    WARNS.fetch_add(1, Ordering::Relaxed);
    println!("{YELLOW}[!]{NC} {}", msg.as_ref());
    log_write(&format!("[!] {}", msg.as_ref()));
}

fn err(msg: impl AsRef<str>) {
    ERRS.fetch_add(1, Ordering::Relaxed);
    println!("{RED}[✗]{NC} {}", msg.as_ref());
    log_write(&format!("[✗] {}", msg.as_ref()));
}

fn log(msg: impl AsRef<str>) {
    println!("{CYAN}[i]{NC} {}", msg.as_ref());
    log_write(&format!("[i] {}", msg.as_ref()));
}

fn section(title: &str) {
    println!("\n{CYAN}{BOLD}═══ {} ═══{NC}\n", title);
    log_write(&format!("\n═══ {} ═══", title));
}

fn reset_counters() {
    WARNS.store(0, Ordering::Relaxed);
    ERRS.store(0, Ordering::Relaxed);
    if let Ok(mut v) = FAILED.lock() {
        v.clear();
    }
}

fn failed_count() -> usize {
    FAILED.lock().map(|v| v.len()).unwrap_or(0)
}

/// REGRA DE RESILIÊNCIA: executa uma etapa sem deixar que ela derrube o build.
/// - devolveu false  → registra a falha e segue
/// - deu panic       → intercepta, registra e segue
fn step<F: FnOnce() -> bool>(name: &str, f: F) -> bool {
    let ok = match panic::catch_unwind(AssertUnwindSafe(f)) {
        Ok(v) => v,
        Err(_) => {
            err(format!("{}: erro interno (panic) interceptado", name));
            false
        }
    };

    if !ok {
        if let Ok(mut v) = FAILED.lock() {
            v.push(name.to_string());
        }
        println!("{YELLOW}[→]{NC} etapa '{}' falhou — seguindo com as próximas", name);
        log_write(&format!("[→] etapa '{}' falhou — seguindo com as próximas", name));
    }
    ok
}

fn summary() {
    let (w, e) = (WARNS.load(Ordering::Relaxed), ERRS.load(Ordering::Relaxed));
    let failed = FAILED.lock().map(|v| v.clone()).unwrap_or_default();

    if e == 0 && w == 0 && failed.is_empty() {
        println!("\n{GREEN}{BOLD}✅ Concluído sem avisos{NC}");
        return;
    }

    println!(
        "\n{BOLD}Resultado:{NC} {RED}{} erro(s){NC}, {YELLOW}{} aviso(s){NC} — detalhes em build.log",
        e, w
    );
    if !failed.is_empty() {
        println!("{BOLD}Etapas que falharam (o build seguiu mesmo assim):{NC}");
        for f in &failed {
            println!("  {RED}✗{NC} {}", f);
        }
    }
}

fn pause() {
    println!("\n{BOLD}Pressione ENTER para continuar...{NC}");
    io::stdout().flush().ok();
    let mut buf = String::new();
    let _ = io::stdin().read_line(&mut buf);
}

fn ask(prompt: &str) -> String {
    print!("{BOLD}{}{NC}", prompt);
    io::stdout().flush().ok();
    let mut s = String::new();
    let _ = io::stdin().read_line(&mut s);
    s.trim().to_string()
}

/* ===================================================================
Modos de operação
=================================================================== */
#[derive(Clone, Copy, PartialEq)]
enum Layout {
    /// VulkanFox.bin + Turtle/Hare backends + conf/ + Screen/
    Flat,
    /// Flat + Libraries/{FrontEnd,BackEnd,fonts,conf,data} + Filebox + Music
    Libraries,
}

struct Mode {
    dir: &'static str,
    title: &'static str,
    activate: &'static str,
    activation_call: &'static str,
    activation_alias: &'static str,
    layers: (u16, u16),
    layout: Layout,
    /// Recursos declarados do modo (vazio = backend completo)
    resources: &'static [&'static str],
    /// Pastas extras, relativas à raiz do output
    extra_dirs: &'static [&'static str],
}

static MODES: &[Mode] = &[
    Mode {
        dir: "2D",
        title: "Squirrel UI 2D",
        activate: "2D_Activate",
        activation_call: "2D_Activate()",
        activation_alias: "",
        layers: (151, 200),
        layout: Layout::Libraries,
        resources: &[],
        extra_dirs: &[],
    },
    Mode {
        dir: "1D",
        title: "MiniApp",
        activate: "1D_Activate",
        activation_call: "1D_Activate()",
        activation_alias: "",
        layers: (201, 201),
        layout: Layout::Flat,
        resources: &["TurtleBackend.bin", "Turtle/TurtleBackend.h", "DataRabbit.h", "stb_truetype.h"],
        extra_dirs: &[],
    },
    Mode {
        dir: "9L",
        title: "LightApps",
        activate: "9L_Activate",
        activation_call: "9L_Activate()",
        activation_alias: "",
        layers: (202, 210),
        layout: Layout::Flat,
        resources: &["DataRabbit.h"],
        extra_dirs: &[],
    },
    Mode {
        dir: "3D",
        title: "Games 3D",
        activate: "3D_Activate",
        activation_call: "3D_Activate()",
        activation_alias: "",
        layers: (1, 150),
        layout: Layout::Libraries,
        resources: &[],
        extra_dirs: &["Libraries/models"],
    },
    Mode {
        dir: "3DMAX",
        title: "Edição 3D (200L)",
        activate: "200L_Activate",
        activation_call: "200L_Activate()",
        activation_alias: "3Dmax()",
        layers: (1, 200),
        layout: Layout::Libraries,
        resources: &[],
        extra_dirs: &["Libraries/models", "Libraries/textures", "Libraries/scenes"],
    },
];

fn find_mode(s: &str) -> Option<&'static Mode> {
    let mut u = s.trim().to_uppercase();
    if u == "200L" {
        u = "3DMAX".to_string();
    }
    MODES.iter().find(|m| m.dir == u)
}

/// O modo tem camadas 3D (1..150)? Só esses modos recebem shaders 3D e o importador glTF;
/// os outros (2D, 1D, 9L) rodam com a UI leve.
fn mode_has_3d(m: &Mode) -> bool {
    m.layers.0 <= 150
}

/// O que a linha de ativação liga na engine (mostrado no menu e no log).
fn mode_features(m: &Mode) -> &'static str {
    if mode_has_3d(m) {
        "UI + 3D (profundidade, malhas, glTF)"
    } else {
        "UI leve (sem 3D)"
    }
}

/// Ícones do menu, na ordem de MODES.
const MODE_ICONS: &[&str] = &["🖼️ ", "📱", "💡", "🎮", "🏗️ "];

fn mode_names() -> String {
    MODES.iter().map(|m| m.dir).collect::<Vec<_>>().join("/")
}

fn pick_mode(arg: Option<&str>) -> Option<&'static Mode> {
    let s = match arg {
        Some(a) => a.to_string(),
        None => ask(&format!("Modo ({}): ", mode_names())),
    };
    let m = find_mode(&s);
    if m.is_none() {
        err(format!("modo inválido: '{}' (use {})", s, mode_names()));
    }
    m
}

/* ===================================================================
Caminhos e contexto
=================================================================== */
const SCREEN_COUNT: usize = 2;

const WOLF_FILES: &[&str] = &["FrontEnd_Vulkan.txt", "FrontEnd_Wayland.txt", "Style.txt"];
const GHOST: &[&str] = &["ghost.vert", "ghost.frag", "ghost.textfrag"];
const PRESETS: &[&str] = &["button.vert", "button.frag", "text.frag", "image.frag"];
/// Shaders 3D soltos (um .spv por arquivo; fontes em Creator/GLSL/shaders/3d/).
const SHADERS_3D: &[&str] = &["mesh3d.vert", "unlit.frag"];
const FONTS: &[&str] = &["Comfortaa-Bold.ttf", "Emoji.ttf"];
const SCREEN_BACKEND: &[&str] = &["BackEnD.h", "Extras.h", "Basic.h", "DataRabbit.h"];
const TURTLE_SOURCE: &str = "Turtle/TurtleBackend.c";
const TURTLE_HEADER: &str = "Turtle/TurtleBackend.h";

/// (nomes aceitos do header em backend/, nome do arquivo na saída)
/// Headers antigos independentes ficam disponíveis para os programas.
const BACKEND_UNITS: &[(&[&str], &str)] = &[
    (&["Module_ONE.h"], "Module_ONE.h"),
    (&["Module_TWO.h"], "Module_TWO.h"),
    (&["Module_TREE.h"], "Module_TREE.h"),
    (&["EagleHeart.h", "EgleHeart.h", "egleheart.h"], "EagleHeart.h"),
    (&["DBHEART.h"], "DBHEART.h"),
    (&["BackEnD.h"], "BackEnD.h"),
    (&["Extras.h"], "Extras.h"),
    (&["Basic.h"], "Basic.h"),
    (&["DataRabbit.h"], "DataRabbit.h"),
    (&["datarabbit_arraydynamic.h"], "datarabbit_arraydynamic.h"),
];

struct Ctx {
    root: PathBuf,
    backend: PathBuf,
    libs: PathBuf,
    fonts: PathBuf,
    shaders_src: PathBuf,
    glsl_dir: PathBuf,
    glsl_out: PathBuf,
    wolf_out: PathBuf,
    output: PathBuf,
    stage: PathBuf,
    prepared: Cell<bool>,
}

fn is_root(p: &Path) -> bool {
    p.join("Hamster_Window").is_dir()
}

fn find_root() -> PathBuf {
    let cwd = env::current_dir().unwrap_or_default();
    if is_root(&cwd) {
        return cwd;
    }
    if let Ok(exe) = env::current_exe() {
        if let Some(d) = exe.parent() {
            if is_root(d) {
                return d.to_path_buf();
            }
        }
    }
    warn("pasta Hamster_Window/ não encontrada — usando o diretório atual como raiz");
    cwd
}

impl Ctx {
    fn new() -> Self {
        let root = find_root();
        // O criador de shaders mora em Creator/GLSL (igual ao Rust);
        // WolfStormGLSL na raiz e o nome antigo, aceito como fallback.
        let glsl_dir = if root.join("Creator/GLSL/Cargo.toml").exists() {
            root.join("Creator/GLSL")
        } else {
            root.join("WolfStormGLSL")
        };
        let output = root.join("Output");
        Ctx {
            backend: root.join("backend"),
            libs: root.join("Libs"),
            fonts: root.join("Fonts"),
            shaders_src: root.join("shaders"),
            glsl_out: glsl_dir.join("output"),
            glsl_dir,
            wolf_out: root.join("WolfStorm").join("Output"),
            stage: output.join(".stage"),
            output,
            root,
            prepared: Cell::new(false),
        }
    }
}

/* ===================================================================
Helpers de arquivo
=================================================================== */
fn mkdir(p: &Path) -> bool {
    match fs::create_dir_all(p) {
        Ok(_) => true,
        Err(e) => {
            err(format!("não consegui criar {}: {}", p.display(), e));
            false
        }
    }
}

/// Copia um arquivo. Se `required` e a origem não existe, avisa.
fn copy_file(src: &Path, dst: &Path, required: bool) -> bool {
    if !src.exists() {
        if required {
            warn(format!("ausente: {}", src.display()));
        }
        return false;
    }
    if let Some(parent) = dst.parent() {
        let _ = fs::create_dir_all(parent);
    }
    match fs::copy(src, dst) {
        Ok(_) => true,
        Err(e) => {
            warn(format!("falha ao copiar {} → {}: {}", src.display(), dst.display(), e));
            false
        }
    }
}

fn copy_dir(src: &Path, dst: &Path) -> usize {
    let rd = match fs::read_dir(src) {
        Ok(r) => r,
        Err(_) => return 0,
    };
    let _ = fs::create_dir_all(dst);
    let mut n = 0;
    for e in rd.flatten() {
        let from = e.path();
        let to = dst.join(e.file_name());
        if from.is_dir() {
            n += copy_dir(&from, &to);
        } else if copy_file(&from, &to, false) {
            n += 1;
        }
    }
    n
}

fn have(cmd: &str, arg: &str) -> bool {
    Command::new(cmd).arg(arg).output().is_ok()
}

/* ===================================================================
Verificações
=================================================================== */
fn check_tools() -> bool {
    section("Verificando ferramentas");
    let mut ok = true;

    for (cmd, arg) in [("gcc", "--version"), ("cargo", "--version"), ("wayland-scanner", "--version"), ("pkg-config", "--version")] {
        if have(cmd, arg) {
            info(format!("{} encontrado", cmd));
        } else {
            err(format!("{} NÃO encontrado (obrigatório)", cmd));
            ok = false;
        }
    }

    for (cmd, arg, uso) in [
        ("glslangValidator", "--version", "fallback para shaders ghost.*"),
        ("sqlite3", "--version", "gerar rabbit.txt a partir de rabbit.sqlite"),
    ] {
        if have(cmd, arg) {
            info(format!("{} encontrado", cmd));
        } else {
            log(format!("{} ausente (opcional: {})", cmd, uso));
        }
    }

    ok
}

fn check_deps(c: &Ctx) -> bool {
    section("Verificando dependências");

    let critical = [
        "Libs/stb_truetype.h",
        "Hamster_Window/Hamster_Types.h",
        "Hamster_Window/Hamster_Window.h",
        "Hamster_Window/Hamster_Window.c",
        "Hamster_Window/Hamster_Wayland.h",
        "Hamster_Window/Hamster_Wayland.c",
        "Hamster_Window/Hamster_Vulkan.h",
        "Hamster_Window/Hamster_Vulkan.c",
        "Hamster_Window/Hamster_Parse.h",
        "Hamster_Window/Hamster_Parse.c",
        "Hamster_Window/Hamster_Render.h",
        "Hamster_Window/Hamster_Render.c",
        "Hamster_Window/Hamster_Input.h",
        "Hamster_Window/Hamster_Input.c",
        "Hamster_Window/Hamster_Font.h",
        "Hamster_Window/Hamster_Paths.h",
        "Hamster_Window/Hamster_Paths.c",
        "Hamster_Window/Hamster_EntryPoint.c",
        "WolfStorm/WolfStormSyntax.h",
        "WolfStorm/ConexaoWolfStorm.rs",
    ];

    let mut missing = 0;
    for f in critical {
        if !c.root.join(f).exists() {
            warn(format!("{} NÃO encontrado", f));
            missing += 1;
        }
    }
    if missing == 0 {
        info(format!("{} arquivos críticos presentes", critical.len()));
    }
    missing == 0
}

/* ===================================================================
ETAPA 1 — Creator/GLSL (Cargo + Naga) e shaders
=================================================================== */
fn run_glsl(c: &Ctx) -> bool {
    if !c.glsl_dir.join("Cargo.toml").exists() {
        warn("Creator/GLSL/Cargo.toml não encontrado");
        return false;
    }
    log(format!("cargo run --release em {}/ (Naga: GLSL → SPIR-V)", c.glsl_dir.display()));
    match Command::new("cargo")
        .args(["run", "--release"])
        .current_dir(&c.glsl_dir)
        .status()
    {
        Ok(s) if s.success() => {
            info("Creator/GLSL executado");
            true
        }
        _ => {
            // Naga é a rota preferida, mas os shaders desta etapa têm fallback
            // via glslangValidator; uma falha aqui não invalida o build da UI.
            warn("Creator/GLSL/Naga falhou; tentando os shaders pelo glslangValidator");
            false
        }
    }
}

fn glslang_compile(src: &Path, dst: &Path, name: &str) -> bool {
    let stage = if name.contains("vert") { "vert" } else { "frag" };
    matches!(
        Command::new("glslangValidator")
            .args(["-V", "-S", stage])
            .arg(src)
            .arg("-o")
            .arg(dst)
            .status(),
        Ok(s) if s.success()
    )
}

fn stage_shaders(c: &Ctx) -> bool {
    section("Shaders: GLSL → SPIR-V");
    run_glsl(c);

    let dst = c.stage.join("shaders");
    let dst_presets = dst.join("presets");
    if !mkdir(&dst_presets) {
        return false;
    }

    let mut ok = true;

    // ghost.*: primeiro o que o Naga gerou; senão glslangValidator sobre o .glsl
    let glsl_roots = [c.shaders_src.clone(), c.glsl_dir.join("shaders").join("base")];
    for g in GHOST {
        let spv = format!("{}.spv", g);
        let out = dst.join(&spv);
        let from_naga = c.glsl_out.join("base").join(&spv);

        if copy_file(&from_naga, &out, false) {
            info(format!("{} (Naga)", spv));
            continue;
        }

        let glsl = glsl_roots
            .iter()
            .map(|r| r.join(format!("{}.glsl", g)))
            .find(|p| p.exists());

        match glsl {
            Some(src) if have("glslangValidator", "--version") => {
                if glslang_compile(&src, &out, g) {
                    info(format!("{} (glslangValidator)", spv));
                } else {
                    err(format!("falha ao compilar {}", src.display()));
                    ok = false;
                }
            }
            Some(src) => {
                err(format!("{} existe mas não há Naga nem glslangValidator", src.display()));
                ok = false;
            }
            None => {
                err(format!("{} não gerado e {}.glsl não encontrado", spv, g));
                ok = false;
            }
        }
    }

    // Presets são declarados com texture2D + sampler separados, forma aceita
    // pelo frontend GLSL do Naga e pelo modelo Vulkan de recursos separados.
    // glslangValidator continua como fallback caso o artefato Naga não exista.
    let preset_src_dir = c.glsl_dir.join("shaders").join("presets");
    for p in PRESETS {
        let spv = format!("{}.spv", p);
        let out = dst_presets.join(&spv);

        if copy_file(&c.glsl_out.join("presets").join(&spv), &out, false) {
            info(format!("presets/{} (Naga)", spv));
            continue;
        }

        let src = preset_src_dir.join(format!("{}.glsl", p));
        if src.exists() && have("glslangValidator", "--version") {
            if glslang_compile(&src, &out, p) {
                info(format!("presets/{} (glslangValidator)", spv));
            } else {
                err(format!("falha ao compilar {}", src.display()));
                ok = false;
            }
        } else {
            warn(format!("preset {} ausente (sem Naga e sem {})", spv, src.display()));
        }
    }

    ok
}

/// Compila UM arquivo GLSL pelo modo arquivo do Creator/GLSL (Naga).
fn glsl_file_naga(c: &Ctx, src: &Path, dst: &Path) -> bool {
    matches!(
        Command::new("cargo")
            .args(["run", "--release", "--quiet", "--"])
            .arg(src)
            .arg(dst)
            .current_dir(&c.glsl_dir)
            .status(),
        Ok(s) if s.success()
    )
}

/// Shaders 3D (mesh3d.vert, unlit.frag, ...). Ficam em Output/.stage/shaders3d/ e só
/// são copiados para os modos com camadas 3D (ver mode_has_3d).
fn stage_shaders_3d(c: &Ctx) -> bool {
    section("Shaders 3D: GLSL → SPIR-V");
    let dst = c.stage.join("shaders3d");
    if !mkdir(&dst) {
        return false;
    }

    let src_dir = c.glsl_dir.join("shaders").join("3d");
    let mut ok = true;
    for name in SHADERS_3D {
        let out = dst.join(format!("{}.spv", name));
        let found = vec![src_dir.join(name), src_dir.join(format!("{}.glsl", name))]
            .into_iter()
            .find(|p| p.exists());
        let src = match found {
            Some(s) => s,
            None => {
                warn(format!("{} não encontrado em {}", name, src_dir.display()));
                ok = false;
                continue;
            }
        };

        if glsl_file_naga(c, &src, &out) {
            info(format!("{}.spv (Naga)", name));
        } else if have("glslangValidator", "--version") && glslang_compile(&src, &out, name) {
            info(format!("{}.spv (glslangValidator)", name));
        } else {
            err(format!("falha ao compilar {}", src.display()));
            ok = false;
        }
    }
    ok
}

/* ===================================================================
ETAPA 2 — WolfStorm (DSL → FrontEnd_*.txt)
=================================================================== */

/*
 * Escolha do arquivo main da Screen 0.
 * Por padrao era sempre wolf.c; agora quem escolhe e o Anderson:
 *   1. variavel de ambiente VULKANFOX_SCREEN0=<arquivo.c>
 *   2. arquivo screen0.txt na raiz, com o caminho do .c na 1a linha
 *   3. padrao antigo: wolf.c (fallback wolf.c)
 * O caminho e relativo a raiz do projeto, sem caminho absoluto.
 */
fn escolha_screen0(c: &Ctx) -> String {
    if let Ok(escolha) = env::var("VULKANFOX_SCREEN0") {
        let escolha = escolha.trim().to_string();
        if !escolha.is_empty() {
            return escolha;
        }
    }
    if let Ok(texto) = fs::read_to_string(c.root.join("screen0.txt")) {
        if let Some(linha) = texto.lines().next() {
            let escolha = linha.trim().to_string();
            if !escolha.is_empty() && !escolha.starts_with('#') {
                return escolha;
            }
        }
    }
    if c.root.join("wolf.c").exists() {
        "wolf.c".to_string()
    } else {
        "wolf.c".to_string()
    }
}

fn stage_wolf(c: &Ctx) -> bool {
    section("🐺 WolfStorm: fonte principal da Screen 0");
    let fonte_screen0 = escolha_screen0(c);
    info(format!("Screen 0 main: {}", fonte_screen0));

    if !c.root.join(&fonte_screen0).exists() {
        let screen_zero_source = c.root.join("wolf.c").exists()
            || c.root.join("Screen/0/FrontEnd/FrontEnd_Vulkan.txt").exists();
        if screen_zero_source {
            info("fonte escolhida ausente; usando preset alternativo da Screen/0");
            return true;
        }
        err(format!("fonte {} e preset próprio de Screen/0 estão ausentes",
                    fonte_screen0));
        return false;
    }

    match syntax_wolfstorm::compile_and_run(&c.root, &fonte_screen0) {
        Ok(r) => {
            if !r.is_success() {
                warn("WolfStorm terminou com falhas parciais");
            }
        }
        Err(e) => err(format!("WolfStorm falhou: {}", e)),
    }

    let mut ok = true;
    for n in WOLF_FILES {
        if c.wolf_out.join(n).exists() {
            info(format!("{} gerado", n));
        } else if *n == "Style.txt" {
            info("Style.txt ainda não declarado (opcional para esta tela)");
        } else {
            warn(format!("{} não existe em WolfStorm/Output/", n));
            ok = false;
        }
    }
    ok
}

/* ===================================================================
ETAPA 3 — Wayland (xdg-shell)
=================================================================== */

/* BatGalaxy: gera BatGalaxy.h + BatGalaxy.c em Creator/BatGalaxy/Output/
   e compila BatGalaxy.bin para o Output do modo (ideia do Anderson,
   igual ao Rust: tabela gerada compilada e carregada em runtime). */
fn stage_batgalaxy(c: &Ctx) -> bool {
    section("BatGalaxy: gerando tabela e BatGalaxy.bin");
    let out_dir = c.root.join("Creator/BatGalaxy/Output");
    if !mkdir(&out_dir) { return false; }
    let gerado = c.wolf_out.join("BatGalaxyGerado.h");
    if !gerado.exists() {
        warn("BatGalaxyGerado.h nao existe em WolfStorm/Output/".to_string());
        return false;
    }
    let ok_h = copy_file(&gerado, &out_dir.join("BatGalaxy.h"), true);
    let conteudo_c = "/* GERADO PELO BUILD - NAO EDITAR NA MAO. */\n#include \"BatGalaxy.h\"\n\nvoid batgalaxy_screen_start(void) {\n    batgalaxy_start(batgalaxy_eventos, BATGALAXY_EVENTOS_COUNT);\n}\n";
    let ok_c = std::fs::write(out_dir.join("BatGalaxy.c"), conteudo_c).is_ok();
    if ok_h && ok_c {
        info("Creator/BatGalaxy/Output/BatGalaxy.h + BatGalaxy.c gerados".to_string());
    }
    let bin = c.stage.join("BatGalaxy.bin");
    let status = std::process::Command::new("gcc")
        .args(["-std=c11", "-O2", "-fPIC", "-shared"])
        .arg(format!("-I{}", c.root.join("Creator/BatGalaxy").display()))
        .arg(format!("-I{}", out_dir.display()))
        .arg(c.root.join("Creator/BatGalaxy/BatGalaxy.c"))
        .arg(out_dir.join("BatGalaxy.c"))
        .arg("-o").arg(&bin)
        .status();
    match status {
        Ok(st) if st.success() && bin.exists() => {
            info("BatGalaxy.bin compilado".to_string());
            true
        }
        _ => { err("falha compilando BatGalaxy.bin".to_string()); false }
    }
}

fn stage_protocol(c: &Ctx) -> bool {
    section("Wayland: protocolo xdg-shell");

    match syntax_wayland::generate(&c.root) {
        Ok(r) => r.is_success(),
        Err(e) => {
            err(format!("protocolo Wayland: {}", e));
            false
        }
    }
}

/* ===================================================================
ETAPA 4 — Turtle/Hare compartilhados + headers DataRabbit
=================================================================== */
fn compile_shared_backend(source: &Path, output: &Path, include_dirs: &[PathBuf], extra_flags: &[String]) -> bool {
    let _ = fs::remove_file(output);
    let mut cmd = Command::new("gcc");
    cmd.args(["-std=c11", "-Wall", "-Wextra", "-O2", "-fPIC", "-shared"]);
    for dir in include_dirs { cmd.arg(format!("-I{}", dir.display())); }
    cmd.arg(source);
    cmd.args(extra_flags);
    cmd.arg("-o").arg(output);
    match cmd.output() {
        Ok(result) if result.status.success() => true,
        Ok(result) => {
            let stderr = String::from_utf8_lossy(&result.stderr);
            err(format!("falha compilando backend {}", source.display()));
            eprintln!("{}", stderr);
            log_write(&format!("[✗] gcc {}:\n{}", source.display(), stderr));
            false
        }
        Err(e) => { err(format!("gcc {}: {}", source.display(), e)); false }
    }
}

fn stage_backend(c: &Ctx) -> bool {
    section("Backends da UI: Turtle, Hare e DataRabbit");

    let dst = c.stage.join("backend");
    if !mkdir(&dst) {
        return false;
    }

    let mut built = 0;
    let mut ok = true;
    for (candidates, out) in BACKEND_UNITS {
        let src = match candidates.iter().map(|n| c.backend.join(n)).find(|p| p.exists()) {
            Some(s) => s,
            None => {
                warn(format!("{}: nenhum de [{}] em backend/", out, candidates.join(", ")));
                continue;
            }
        };

        if copy_file(&src, &dst.join(out), true) {
            info(format!("{} (.h copiado)", out));
            built += 1;
        } else {
            err(format!("falha ao copiar {}", src.display()));
        }
    }

    let turtle_src = c.backend.join(TURTLE_SOURCE);
    let turtle_include = c.backend.join("Turtle");
    let turtle_out = dst.join("TurtleBackend.bin");
    let turtle_ok = copy_file(&c.backend.join(TURTLE_HEADER), &dst.join("Turtle").join("TurtleBackend.h"), true)
        && compile_shared_backend(&turtle_src, &turtle_out, &[turtle_include, c.backend.clone()], &[]);
    if turtle_ok { info("TurtleBackend.bin compilado (Screen/Filebox + DataRabbit)"); built += 1; }
    else { ok = false; }

    // A UI declarativa não depende do backend dinâmico Hare nesta etapa.
    // O código e as dependências dele ficam fora do build até o trabalho de FoxHat.
    info("Hare ignorado: backend dinâmico fora do escopo atual da UI");

    ok && built > 0
}

/* ===================================================================
ETAPA 5 — Hamster (engine)
=================================================================== */
fn stage_engine(c: &Ctx, enable_gltf: bool) -> bool {
    section("🐹 Hamster: compilando o runtime da Squirrel UI");

    let out = c.stage.join("VulkanFox.bin");
    let r = syntax_hamster::compile_engine(&c.root, &out, enable_gltf);

    if r.is_ok() && out.exists() {
        info("VulkanFox.bin compilado");
        true
    } else {
        err("runtime Hamster da Squirrel UI não compilado");
        false
    }
}

/* ===================================================================
Importador glTF 2.0 — Rust cdylib (somente nos modos com camadas 3D)
=================================================================== */
fn stage_gltf_importer(c: &Ctx, output_backend: &Path) -> bool {
    let manifest = c.root.join("WolfStormGLTF/Cargo.toml");
    if !manifest.exists() {
        warn("WolfStormGLTF/Cargo.toml ausente; build 2D segue sem importador 3D");
        return false;
    }
    let status = Command::new("cargo")
        .arg("build").arg("--release").arg("--manifest-path").arg(&manifest)
        .current_dir(&c.root)
        .status();
    if !matches!(status, Ok(s) if s.success()) {
        warn("importador WolfStormGLTF não compilou; o restante do build continua");
        return false;
    }
    let lib = c.root.join("WolfStormGLTF/target/release/libwolfstorm_gltf.so");
    if !mkdir(output_backend) { return false; }
    let ok = copy_file(&lib, &output_backend.join("libwolfstorm_gltf.so"), true);
    if ok { info("libwolfstorm_gltf.so empacotada no BackEnd do modo 3D"); }
    ok
}

/* ===================================================================
Preparação (uma vez por execução de menu)
=================================================================== */
fn prepare(c: &Ctx) {
    if c.prepared.get() {
        return;
    }

    // Nenhuma etapa impede as outras: cada uma falha sozinha e o build segue.
    step("ferramentas", || check_tools());
    step("dependências", || check_deps(c));
    step("pasta Output/.stage", || mkdir(&c.stage));

    step("shaders", || stage_shaders(c));
    step("shaders 3D", || stage_shaders_3d(c));
    step("WolfStorm (FrontEnd_*.txt)", || stage_wolf(c));
    step("BatGalaxy (BatGalaxy.bin)", || stage_batgalaxy(c));
    step("protocolo Wayland", || stage_protocol(c));
    step("backend (.h)", || stage_backend(c));
    c.prepared.set(true);
}

/* ===================================================================
Montagem de um modo
=================================================================== */
fn write_mode_conf(m: &Mode, conf_dir: &Path) {
    let resources = if m.resources.is_empty() {
        "all".to_string()
    } else {
        m.resources.join(",")
    };
    let text = format!(
        "ui_name={}\nui_runtime={}\nstorage=DataRabbit\nturtle_backend=TurtleBackend.bin\ndynamic_backends=disabled\nmode={}\nactivate={}\nactivation_call={}\nactivation_alias={}\nlayer_min={}\nlayer_max={}\nlayout={}\nresources={}\n",
        UI_NAME,
        UI_RUNTIME_NAME,
        m.dir.to_lowercase(),
        m.activate,
        m.activation_call,
        m.activation_alias,
        m.layers.0,
        m.layers.1,
        if m.layout == Layout::Flat { "flat" } else { "libraries" },
        resources
    );
    if mkdir(conf_dir) {
        if let Err(e) = fs::write(conf_dir.join("mode.conf"), text) {
            warn(format!("mode.conf: {}", e));
        } else {
            info(format!(
                "mode.conf → Hamster: {} ({})",
                m.activation_call,
                mode_features(m)
            ));
        }
    }
}

fn copy_wolf_txts(c: &Ctx, dst: &Path) {
    for n in WOLF_FILES {
        copy_file(&c.wolf_out.join(n), &dst.join(n), false);
    }
}

fn copy_data(c: &Ctx, dst: &Path) {
    if !mkdir(dst) {
        return;
    }

    let find = |name: &str| -> Option<PathBuf> {
        [c.root.join("data"), c.backend.clone()]
            .iter()
            .map(|d| d.join(name))
            .find(|p| p.exists())
    };

    let sqlite = find("rabbit.sqlite");
    if let Some(s) = &sqlite {
        copy_file(s, &dst.join("rabbit.sqlite"), false);
    } else {
        warn("rabbit.sqlite não encontrado em data/ nem backend/");
    }

    if let Some(t) = find("rabbit.txt") {
        copy_file(&t, &dst.join("rabbit.txt"), false);
    } else if let (Some(s), true) = (&sqlite, have("sqlite3", "--version")) {
        match Command::new("sqlite3").arg(s).arg(".dump").output() {
            Ok(o) if o.status.success() => {
                let _ = fs::write(dst.join("rabbit.txt"), o.stdout);
                info("rabbit.txt gerado a partir de rabbit.sqlite");
            }
            _ => warn("falha ao gerar rabbit.txt via sqlite3"),
        }
    }
}

fn build_screen(c: &Ctx, screens: &Path, id: usize, mode: &Mode) -> bool {
    let s = screens.join(id.to_string());
    let fe = s.join("FrontEnd");
    let be = s.join("BackEnd");
    // A fonte da primeira tela (Screen 0) e escolhida pelo Anderson:
    // VULKANFOX_SCREEN0, screen0.txt, ou o padrao wolf.c.
    let screen0_escolhida = escolha_screen0(c);
    let screen_dsl: &str = if id == 0 {
        &screen0_escolhida
    } else if id == 1 {
        "WolfStorm/Screen_1.c"
    } else {
        ""
    };
    let generated_fe = c.stage.join("screen_sources").join(id.to_string()).join("FrontEnd");

    let mut ok = mkdir(&fe.join("shaders").join("presets"));
    ok &= mkdir(&be);

    let has_screen_dsl = !screen_dsl.is_empty() && c.root.join(screen_dsl).exists();
    let generated = if has_screen_dsl {
        match syntax_wolfstorm::compile_and_run_to(c.root.as_path(), screen_dsl, &generated_fe) {
            Ok(result) if result.is_success() => true,
            Ok(_) => { err(format!("preset WolfStorm da Screen/{} incompleto", id)); false }
            Err(e) => { err(format!("preset WolfStorm da Screen/{}: {}", id, e)); false }
        }
    } else { false };
    if has_screen_dsl && !generated { ok = false; }

    for name in WOLF_FILES {
        let generated_file = generated_fe.join(name);
        if generated && copy_file(&generated_file, &fe.join(name), false) {
            continue;
        }
        if !copy_file(&c.wolf_out.join(name), &fe.join(name), false)
            && *name == "FrontEnd_Vulkan.txt" {
            err(format!("Screen/{} sem preset FrontEnd_Vulkan.txt", id));
            ok = false;
        }
    }
    // BatGalaxy da tela: o DogHat gera a tabela de eventos
    // (BatGalaxyGerado.h) junto do frontend; o Build conversa com
    // ele e coloca no BackEnd da screen os dois arquivos:
    //   BatGalaxyGerado.h  tabela id -> acao (gerado, nao editar)
    //   BatGalaxy.c        liga a tabela ao runtime do BatGalaxy
    {
        let gerado_stage = generated_fe.join("BatGalaxyGerado.h");
        let gerado_wolf = c.wolf_out.join("BatGalaxyGerado.h");
        let destino_h = be.join("BatGalaxyGerado.h");
        let copiou = (generated && copy_file(&gerado_stage, &destino_h, false))
            || copy_file(&gerado_wolf, &destino_h, false);
        if copiou {
            let batgalaxy_c = format!(
                "/*\n * ARQUIVO GERADO PELO BUILD — NAO EDITAR NA MAO.\n\
                 * BatGalaxy da Screen/{id}: liga a tabela de eventos\n\
                 * gerada pelo DogHat ao runtime do BatGalaxy.\n */\n\
                 #include \"BatGalaxyGerado.h\"\n\n\
                 void batgalaxy_screen_start(void)\n\
                 {{\n    batgalaxy_start(batgalaxy_eventos,\
                 BATGALAXY_EVENTOS_COUNT);\n}}\n",
                id = id
            );
            match fs::write(be.join("BatGalaxy.c"), batgalaxy_c) {
                Ok(()) => info(format!(
                    "BatGalaxy da Screen/{}: BatGalaxyGerado.h + BatGalaxy.c no BackEnd",
                    id
                )),
                Err(e) => {
                    err(format!("BatGalaxy.c da Screen/{}: {}", id, e));
                    ok = false;
                }
            }
        } else {
            warn(format!(
                "Screen/{} sem BatGalaxyGerado.h (a fonte nao gerou eventos)",
                id
            ));
        }
    }
    copy_dir(&c.stage.join("shaders"), &fe.join("shaders"));
    if mode_has_3d(mode) {
        copy_dir(&c.stage.join("shaders3d"), &fe.join("shaders"));
    }
    for b in SCREEN_BACKEND {
        if mode.resources.is_empty() || mode.resources.contains(b) {
            copy_file(&c.stage.join("backend").join(b), &be.join(b), false);
        }
    }
    ok
}

fn assemble(c: &Ctx, m: &Mode) {
    let out = c.output.join(m.dir);
    if mode_has_3d(m) {
        // 3D/3DMAX: worlds/ (fases e cenarios) e assets/ (malhas,
        // bitmaps, modelos prontos) nascem no build, nao no repo.
        mkdir(&out.join("worlds"));
        mkdir(&out.join("assets"));
        info(format!("{}: worlds/ e assets/ criados", m.dir));
    }
    log(format!("montando {}", out.display()));

    let tag = |what: &str| format!("{}: {}", m.dir, what);

    // 2D usa as camadas 151–200. O importador Rust é requisito apenas quando
    // o modo inclui a faixa 3D (1–150), sem alterar os limites do modo.
    if m.layers.0 <= 150 {
        let backend = if m.layout == Layout::Libraries {
            out.join("Libraries/BackEnd")
        } else { out.join("BackEnd") };
        step(&tag("importador glTF 2.0 (Rust)"), || stage_gltf_importer(c, &backend));
    }

    step(&tag("pasta do output"), || mkdir(&out));

    step(&tag("binários (VulkanFox.bin)"), || {
        { let a = copy_file(&c.stage.join("VulkanFox.bin"), &out.join("VulkanFox.bin"), true); let b = copy_file(&c.stage.join("BatGalaxy.bin"), &out.join("BatGalaxy.bin"), false); a && b }
    });

    if m.resources.is_empty() || m.resources.contains(&"TurtleBackend.bin") {
        step(&tag("backend Turtle (DataRabbit)"), || {
            copy_file(&c.stage.join("backend").join("TurtleBackend.bin"), &out.join("TurtleBackend.bin"), true)
        });
    }

    match m.layout {
        Layout::Flat => {
            step(&tag("conf/"), || {
                let conf = out.join("conf");
                let ok = mkdir(&conf);
                copy_wolf_txts(c, &conf);
                write_mode_conf(m, &conf);
                ok
            });
            step(&tag("fontes 2D"), || {
                let fonts = out.join("fonts");
                let mut ok = mkdir(&fonts);
                for f in FONTS { ok &= copy_file(&c.fonts.join(f), &fonts.join(f), true); }
                ok
            });
        }
        Layout::Libraries => {
            let lib = out.join("Libraries");

            step(&tag("Libraries/FrontEnd"), || {
                let fe = lib.join("FrontEnd");
                let ok = mkdir(&fe.join("shaders").join("presets"));
                copy_wolf_txts(c, &fe);
                copy_dir(&c.stage.join("shaders"), &fe.join("shaders"));
                if mode_has_3d(m) {
                    let n = copy_dir(&c.stage.join("shaders3d"), &fe.join("shaders"));
                    log(format!("{}: {} shader(s) 3D copiado(s)", m.activation_call, n));
                }
                ok
            });

            step(&tag("Libraries/BackEnd"), || {
                let be = lib.join("BackEnd");
                let mut ok = mkdir(&be);
                ok &= copy_file(&c.libs.join("stb_truetype.h"), &be.join("stb_truetype.h"), true);
                ok &= copy_file(
                    &c.libs.join("xdg-shell-client-protocol.h"),
                    &be.join("xdg-shell-client-protocol.h"),
                    true,
                );
                ok &= copy_file(&c.libs.join("xdg-shell-protocol.c"), &be.join("xdg-shell-protocol.c"), true);
                ok
            });

            step(&tag("Libraries/fonts"), || {
                let fonts = lib.join("fonts");
                let mut ok = mkdir(&fonts);
                for f in FONTS {
                    ok &= copy_file(&c.fonts.join(f), &fonts.join(f), true);
                }
                ok
            });

            step(&tag("Libraries/conf e data"), || {
                write_mode_conf(m, &lib.join("conf"));
                copy_data(c, &lib.join("data"));
                true
            });

            step(&tag("Filebox e Music"), || {
                let a = mkdir(&out.join("Filebox").join("Category").join("Subject").join("Models"));
                let b = mkdir(&out.join("Music"));
                a && b
            });
        }
    }

    step(&tag("DataRabbit e headers estáticos"), || {
        let back_end = if m.layout == Layout::Libraries { out.join("Libraries").join("BackEnd") } else { out.join("BackEnd") };
        let mut ok = mkdir(&back_end);
        for (_, name) in BACKEND_UNITS {
            if m.resources.is_empty() || m.resources.contains(name) {
                copy_file(&c.stage.join("backend").join(name), &back_end.join(name), false);
            }
        }
        if m.resources.is_empty() || m.resources.contains(&"TurtleBackend.bin") {
            ok &= copy_file(&c.stage.join("backend").join("TurtleBackend.bin"), &back_end.join("TurtleBackend.bin"), true);
        }
        if m.resources.is_empty() || m.resources.contains(&"Turtle/TurtleBackend.h") {
            let turtle_header = c.stage.join("backend/Turtle/TurtleBackend.h");
            ok &= copy_file(&turtle_header, &back_end.join("Turtle/TurtleBackend.h"), true);
        }
        if m.resources.contains(&"stb_truetype.h") {
            ok &= copy_file(&c.libs.join("stb_truetype.h"), &back_end.join("stb_truetype.h"), true);
        }
        ok
    });

    step(&tag("pastas extras"), || {
        let mut ok = true;
        for extra in m.extra_dirs {
            ok &= mkdir(&out.join(extra));
        }
        ok
    });

    // Cada Screen é uma etapa própria: uma falhar não impede as outras.
    let screens = out.join("Screen");
    step(&tag("Screen/"), || mkdir(&screens));
    for i in 0..SCREEN_COUNT {
        step(&tag(&format!("Screen/{}", i)), || build_screen(c, &screens, i, m));
    }
}

fn build_mode(c: &Ctx, m: &Mode) -> bool {
    section(&format!(
        "Build → Output/{}/  ({} · {} · camadas {}-{})",
        m.dir, m.title, m.activate, m.layers.0, m.layers.1
    ));

    let before = failed_count();

    log(format!(
        "linha de ativação → Hamster: {}  ({})",
        m.activation_call,
        mode_features(m)
    ));

    prepare(c);
    let needs_3d = mode_has_3d(m);
    step("runtime Hamster do modo", || stage_engine(c, needs_3d));
    assemble(c, m);

    let failures = failed_count().saturating_sub(before);
    if failures == 0 {
        println!("\n{GREEN}{BOLD}✅ Output/{} pronto{NC}", m.dir);
        true
    } else {
        println!(
            "\n{YELLOW}{BOLD}⚠️  Output/{} gerado COM FALHAS ({} etapa(s)) — o resto foi construído{NC}",
            m.dir, failures
        );
        false
    }
}

/* ===================================================================
Opções do menu
=================================================================== */
fn opt_build_all(c: &Ctx) {
    section("Opção 6 — Compilar TUDO (5 modos)");
    let results: Vec<(&str, bool)> = MODES.iter().map(|m| (m.dir, build_mode(c, m))).collect();

    println!("\n{BOLD}Resumo:{NC}");
    for (name, ok) in results {
        println!("  {} Output/{}", if ok { "✅" } else { "⚠️ " }, name);
    }
}

fn opt_engine_only(c: &Ctx) {
    section("Opção 7 — Apenas runtime da Squirrel UI (Hamster)");
    step("ferramentas", || check_tools());
    step("pasta Output/.stage", || mkdir(&c.stage));
    step("protocolo Wayland", || stage_protocol(c));
    if step("runtime Hamster da Squirrel UI", || stage_engine(c, true)) {
        log(format!("binário em {}", c.stage.join("VulkanFox.bin").display()));
    }
}

fn opt_run(c: &Ctx, arg: Option<&str>) {
    section("Opção 8 — Executar");
    let m = match pick_mode(arg) {
        Some(m) => m,
        None => return,
    };
    let dir = c.output.join(m.dir);
    let bin = dir.join("VulkanFox.bin");
    if !bin.exists() {
        err(format!("{} não existe — rode a opção do modo {} primeiro", bin.display(), m.dir));
        return;
    }
    let _ = Command::new(&bin).current_dir(&dir).status();
}

fn opt_clean(c: &Ctx) {
    section("Opção 9 — Limpar Output/");
    warn("Isso vai APAGAR todo o conteúdo de Output/ (inclui .stage)");
    if ask("Tem certeza? (s/N): ").to_lowercase() != "s" {
        info("operação cancelada");
        return;
    }
    if c.output.exists() {
        match fs::remove_dir_all(&c.output) {
            Ok(_) => info("Output/ removido"),
            Err(e) => err(format!("falha: {}", e)),
        }
    }
    c.prepared.set(false);
}

fn opt_list(c: &Ctx) {
    section("Opção 10 — Estrutura do projeto");
    println!("{BOLD}Raiz:{NC} {}\n", c.root.display());
    println!("{BOLD}Outputs:{NC}");
    for m in MODES {
        let dir = c.output.join(m.dir);
        let state = if dir.join("VulkanFox.bin").exists() {
            "✅"
        } else if dir.exists() {
            "⚠️ "
        } else {
            "❌"
        };
        let layout = if m.layout == Layout::Flat { "flat" } else { "libraries" };
        println!(
            "  {} Output/{:<6} camadas {:>3}-{:<3}  {:<9}  {:<16}  {}",
            state, m.dir, m.layers.0, m.layers.1, layout, m.activation_call, m.title
        );
    }
}

fn opt_glsl(c: &Ctx) {
    section("Opção 11 — Creator/GLSL (presets SPIR-V)");
    run_glsl(c);
}

fn opt_new_screen(c: &Ctx, arg: Option<&str>) {
    section("Opção 12 — Nova Screen");
    let m = match pick_mode(arg) {
        Some(m) => m,
        None => return,
    };
    let screens = c.output.join(m.dir).join("Screen");
    let base = screens.join("0");
    if !base.exists() {
        err(format!("{} não existe — compile o modo {} primeiro", base.display(), m.dir));
        return;
    }

    let next = fs::read_dir(&screens)
        .map(|rd| {
            rd.flatten()
                .filter_map(|e| e.file_name().to_string_lossy().parse::<usize>().ok())
                .max()
                .map(|n| n + 1)
                .unwrap_or(0)
        })
        .unwrap_or(0);

    let n = copy_dir(&base, &screens.join(next.to_string()));
    info(format!("Screen/{} criada a partir da Screen/0 ({} arquivos)", next, n));
}

fn opt_wolfstorm(c: &Ctx) {
    section("Opção 16 — 🐺 WolfStorm (gerar FrontEnd_*.txt)");

    let selected = match syntax_wolfstorm::interactive_select(&c.root) {
        Some(f) => f,
        None => return,
    };
    let selected_path = Path::new(&selected);

    section(&format!("Compilando {} com WolfStorm", selected_path.display()));
    match syntax_wolfstorm::compile_and_run(&c.root, &selected) {
        Ok(result) => syntax_wolfstorm::print_result(&result),
        Err(e) => err(format!("falha: {}", e)),
    }
}

fn opt_exit() -> ! {
    println!("\n{GREEN}{BOLD}🦊 Até logo, Izera!{NC}\n");
    log_write("🦊 Até logo, Izera!");
    std::process::exit(0);
}

/* ===================================================================
Menu e despacho
=================================================================== */
fn show_menu() {
    print!("\x1b[2J\x1b[H");
    println!("{BOLD}{CYAN}═══════════════════════════════════════════════════════{NC}");
    println!("{BOLD}{CYAN}  🦊 Squirrel UI Build System — VulkanFox{NC}");
    println!("{BOLD}{CYAN}═══════════════════════════════════════════════════════{NC}");
    println!("{BOLD}{GREEN}  OUTPUTS{NC}   (linha de ativação enviada ao Hamster)");
    for (i, m) in MODES.iter().enumerate() {
        println!(
            "  {:>2}) {} {:<6} {:<17} camadas {:>3}-{:<3}  {:<16} → Output/{}",
            i + 1,
            MODE_ICONS.get(i).copied().unwrap_or("•"),
            m.dir,
            m.title,
            m.layers.0,
            m.layers.1,
            m.activation_call,
            m.dir
        );
    }
    println!("{BOLD}{BLUE}  UTILITÁRIOS{NC}");
    println!("   6) 🔧 Compilar TUDO (5 modos)");
    println!("   7) 🐿️  Runtime da Squirrel UI (Hamster)");
    println!("   8) ▶️  Executar um modo");
    println!("   9) 🧹 Limpar Output/");
    println!("  10) 📁 Listar outputs");
    println!("  11) 🎨 Creator/GLSL (presets SPIR-V)");
    println!("  12) ➕ Nova Screen em um modo");
    println!("{BOLD}{MAGENTA}  DSL{NC}");
    println!("  16) 🐺 WolfStorm — escolher .c e gerar .txt");
    println!("   0) Sair");
    println!("{BOLD}{CYAN}═══════════════════════════════════════════════════════{NC}");
    println!("  Logs: build.log   ·   também aceita: build_tool.bin 2D | 6 | 8 1D");
    print!("\n{BOLD}Opção: {NC}");
    io::stdout().flush().ok();
}

fn dispatch(c: &Ctx, choice: &str, extra: Option<&str>) {
    reset_counters();
    log_write(&format!("Opção: {} {}", choice, extra.unwrap_or("")));

    let by_menu = |name: &str| {
        if let Some(m) = find_mode(name) {
            build_mode(c, m);
        }
    };

    // Mesmo que uma opção inteira dê panic, o menu continua vivo.
    step(&format!("opção {}", choice), || {
        match choice {
            "1" => by_menu("2D"),
            "2" => by_menu("1D"),
            "3" => by_menu("9L"),
            "4" => by_menu("3D"),
            "5" => by_menu("3DMAX"),
            "6" => opt_build_all(c),
            "7" => opt_engine_only(c),
            "8" => opt_run(c, extra),
            "9" => opt_clean(c),
            "10" => opt_list(c),
            "11" => opt_glsl(c),
            "12" => opt_new_screen(c, extra),
            "16" => opt_wolfstorm(c),
            "0" => opt_exit(),
            _ => err(format!("opção inválida: '{}'", choice)),
        }
        true
    });

    if !["10", "16"].contains(&choice) {
        summary();
    }
}

fn main() {
    init_log();
    let ctx = Ctx::new();

    // Uso direto: `build_tool.bin 2D`, `build_tool.bin 6`, `build_tool.bin 8 1D`
    let args: Vec<String> = env::args().skip(1).collect();
    if let Some(first) = args.first() {
        if let Some(m) = find_mode(first) {
            reset_counters();
            step(&format!("modo {}", m.dir), || {
                build_mode(&ctx, m);
                true
            });
            summary();
        } else {
            dispatch(&ctx, first, args.get(1).map(|s| s.as_str()));
        }
        return;
    }

    loop {
        show_menu();
        let mut input = String::new();
        if io::stdin().read_line(&mut input).unwrap_or(0) == 0 {
            return; // EOF
        }
        let choice = input.trim().to_string();

        // Cada ação do menu recompila do zero a preparação
        ctx.prepared.set(false);
        dispatch(&ctx, &choice, None);
        pause();
    }
}
