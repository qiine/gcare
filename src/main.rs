use std::env;
use std::fs;
use std::path::Path;
use std::process::ExitCode;

mod sdf;

use sdf::Sdf;

fn zip_list(path: &Path) -> ExitCode {
    let file = match fs::File::open(path) {
        Ok(f) => f,
        Err(e) => {
            eprintln!("open {}: {}", path.display(), e);
            return ExitCode::FAILURE;
        }
    };
    let mut archive = match zip::ZipArchive::new(file) {
        Ok(a) => a,
        Err(e) => {
            eprintln!("{}: not a zip archive: {}", path.display(), e);
            return ExitCode::FAILURE;
        }
    };
    println!("{} entries in {}", archive.len(), path.display());
    for i in 0..archive.len() {
        match archive.by_index(i) {
            Ok(f) => println!("{:>12}  {}", f.size(), f.name()),
            Err(e) => eprintln!("entry {}: {}", i, e),
        }
    }
    ExitCode::SUCCESS
}

fn sdf_extract(path: &Path, outdir: &str) -> ExitCode {
    let raw = match fs::read(path) {
        Ok(b) => b,
        Err(e) => {
            eprintln!("read {}: {}", path.display(), e);
            return ExitCode::FAILURE;
        }
    };
    println!("file: {} ({} bytes)", path.display(), raw.len());
    let sdf = match Sdf::parse(&raw) {
        Some(s) => s,
        None => {
            eprintln!("not an SDF archive (bad magic)");
            return ExitCode::FAILURE;
        }
    };
    println!(
        "version={} file_size={} (matches: {}) entries={}",
        sdf.version,
        sdf.file_size,
        sdf.file_size as usize == raw.len(),
        sdf.entries.len()
    );
    fs::create_dir_all(outdir).ok();
    let mut ok = 0;
    extract_entries(&sdf, &raw, &sdf.entries.clone(), Path::new(outdir), &mut ok);
    println!("extracted {} files -> {}", ok, outdir);
    ExitCode::SUCCESS
}

fn extract_entries(sdf: &Sdf, raw: &[u8], entries: &[sdf::Entry], dir: &Path, ok: &mut usize) {
    for e in entries {
        let rel = e.name.replace('\\', "/");
        let out = dir.join(&rel);
        if e.flags & 1 != 0 {
            // directory entry: raw payload at file_offset is a nested directory
            let start = e.file_offset as usize;
            let end = start + e.comp_size as usize;
            if end > raw.len() {
                eprintln!("extract failed: {}", rel);
                continue;
            }
            if let Some(sub) = sdf.parse_dir_blob(&raw[start..], e.comp_size) {
                if let Some(parent) = out.parent() {
                    fs::create_dir_all(parent).ok();
                }
                fs::create_dir_all(&out).ok();
                extract_entries(sdf, raw, &sub, &out, ok);
            } else {
                eprintln!("dir parse failed: {}", rel);
            }
        } else {
            let data = match sdf.extract(raw, e) {
                Some(d) => d,
                None => {
                    eprintln!("extract failed: {}", rel);
                    continue;
                }
            };
            if let Some(parent) = out.parent() {
                fs::create_dir_all(parent).ok();
            }
            match fs::write(&out, &data) {
                Ok(()) => {
                    *ok += 1;
                    println!("{:>10}  {}", data.len(), out.display());
                }
                Err(err) => eprintln!("write {}: {}", out.display(), err),
            }
        }
    }
}

fn main() -> ExitCode {
    let args: Vec<String> = env::args().collect();
    if args.len() < 2 {
        eprintln!("usage: gcsdf <file.sdf> [outdir] | gcsdf <file.zip>");
        return ExitCode::from(2);
    }
    let path = Path::new(&args[1]);
    if path.extension().map(|e| e == "zip").unwrap_or(false) {
        return zip_list(path);
    }
    let outdir = args.get(2).cloned().unwrap_or_else(|| "out".to_string());
    sdf_extract(path, &outdir)
}
