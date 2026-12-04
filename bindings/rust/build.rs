use std::env;
use std::path::PathBuf;
use std::process::Command;

fn main() {
    println!("cargo:rerun-if-env-changed=CETUS_PREFIX");
    println!("cargo:rerun-if-env-changed=CETUS_LIBRARY_PATH");
    let mut search_dirs: Vec<PathBuf> = Vec::new();

    if let Ok(dir) = env::var("CETUS_LIBRARY_PATH") {
        if !dir.trim().is_empty() {
            search_dirs.push(PathBuf::from(dir));
        }
    }
    if let Ok(prefix) = env::var("CETUS_PREFIX") {
        let root = PathBuf::from(prefix);
        search_dirs.push(root.join("lib"));
        println!("cargo:rustc-env=CETUS_RUNTIME_DIR={}", root.join("bin").display());
    }
    if search_dirs.is_empty() {
        // Standard discoverability for an installed library.
        if let Ok(output) = Command::new("pkg-config")
            .args(["--variable=libdir", "cetus"])
            .output()
        {
            if output.status.success() {
                if let Ok(text) = String::from_utf8(output.stdout) {
                    let dir = text.trim();
                    if !dir.is_empty() {
                        search_dirs.push(PathBuf::from(dir));
                    }
                }
            }
        }
    }

    for dir in search_dirs {
        println!("cargo:rustc-link-search=native={}", dir.display());
    }
    println!("cargo:rustc-link-lib=dylib=cetus");
}
