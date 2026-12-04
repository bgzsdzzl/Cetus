use cetus::{initialize, shutdown, Backend, Instance};

fn main() -> Result<(), Box<dyn std::error::Error>> {
    initialize()?;
    let instance = Instance::new(Backend::Auto)?;
    println!("Rust consumer OK: {}", instance.name());
    shutdown();
    Ok(())
}
