//! The files VYNE ships (the natives' names and its map lists), built into the library: the launcher
//! installs only this folder of the repository. VYNE reads them, and writes its own settings, in
//! the data folder PengVIn gives the mod. They are put there before the plug-in starts.
use std::{fs, io, path::Path};

macro_rules! shipped {
    ($($name:literal),* $(,)?) => {
        [$(($name, include_bytes!(concat!("../../../data/", $name)).as_slice())),*]
    };
}

pub const FILES: [(&str, &[u8]); 4] = shipped![
    "leonida/hiddenmaps.dat",
    "leonida/maps.txt",
    "natives/1794606036.json",
    "weapons_anywhere_flags.txt",
];

/// Writes `files` into `to`, replacing only those that differ, and returns how many it wrote.
/// Files in `to` that are not shipped (settings, bookmarks, the player's own themes) are not
/// touched.
pub fn install(files: &[(&str, &[u8])], to: &Path) -> io::Result<usize> {
    let mut written = 0;
    for (name, bytes) in files {
        let target = to.join(name);
        // As the host does for its data folders: never write through a link.
        for folder in [to, target.parent().unwrap_or(to)] {
            fs::create_dir_all(folder)?;
            if !folder.symlink_metadata()?.is_dir() {
                return Err(io::Error::other(format!("{} is not a folder", folder.display())));
            }
        }
        if !same(bytes, &target)? {
            replace(bytes, &target)?;
            written += 1;
        }
    }
    Ok(written)
}

fn same(bytes: &[u8], to: &Path) -> io::Result<bool> {
    match to.symlink_metadata() {
        Ok(meta) if meta.is_file() && meta.len() == bytes.len() as u64 => Ok(fs::read(to)? == bytes),
        Ok(_) => Ok(false),
        Err(e) if e.kind() == io::ErrorKind::NotFound => Ok(false),
        Err(e) => Err(e),
    }
}

/// Renames a finished copy over `to`, so a half-written file is never left under its name.
fn replace(bytes: &[u8], to: &Path) -> io::Result<()> {
    let mut name = to.file_name().unwrap_or_default().to_owned();
    name.push(".new");
    let copy = to.with_file_name(name);
    match fs::remove_file(&copy) {
        Err(e) if e.kind() != io::ErrorKind::NotFound => return Err(e),
        _ => {}
    }
    fs::write(&copy, bytes)?;
    fs::rename(&copy, to).inspect_err(|_| {
        let _ = fs::remove_file(&copy);
    })
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::path::PathBuf;

    struct TempDir(PathBuf);
    impl TempDir {
        fn new(name: &str) -> Self {
            let path = std::env::temp_dir().join(format!("vyne-{name}-{}", std::process::id()));
            let _ = fs::remove_dir_all(&path);
            fs::create_dir_all(&path).unwrap();
            Self(path)
        }
    }
    impl Drop for TempDir {
        fn drop(&mut self) {
            let _ = fs::remove_dir_all(&self.0);
        }
    }

    fn write(path: &Path, text: &str) {
        fs::create_dir_all(path.parent().unwrap()).unwrap();
        fs::write(path, text).unwrap();
    }

    #[test]
    fn shipped_files_replace_old_ones_and_the_players_own_stay() {
        let temp = TempDir::new("shipped");
        let to = temp.0.join(".pengvin/data/vyne");
        let files: [(&str, &[u8]); 3] =
            [("vehicles.txt", b"new"), ("locales/en-US.ini", b"words"), ("peds.txt", b"same")];
        write(&to.join("vehicles.txt"), "old");
        write(&to.join("peds.txt"), "same");
        write(&to.join("settings.ini"), "language=fr-FR");
        write(&to.join("themes/mine.ini"), "mine");

        assert_eq!(install(&files, &to).unwrap(), 2);

        for (file, text) in [
            ("vehicles.txt", "new"),
            ("locales/en-US.ini", "words"),
            ("peds.txt", "same"),
            ("settings.ini", "language=fr-FR"),
            ("themes/mine.ini", "mine"),
        ] {
            assert_eq!(fs::read_to_string(to.join(file)).unwrap(), text, "{file}");
        }
        assert!(!to.join("vehicles.txt.new").exists());
        assert_eq!(install(&files, &to).unwrap(), 0, "a second start writes nothing");
    }

    #[test]
    fn a_linked_data_folder_is_refused() {
        let temp = TempDir::new("linked");
        let (real, link) = (temp.0.join("real"), temp.0.join("link"));
        fs::create_dir_all(&real).unwrap();
        std::os::unix::fs::symlink(&real, &link).unwrap();
        assert!(install(&[("vehicles.txt", b"new")], &link).is_err());
        let to = temp.0.join("data");
        fs::create_dir_all(&to).unwrap();
        std::os::unix::fs::symlink(&real, to.join("leonida")).unwrap();
        assert!(install(&[("leonida/maps.txt", b"new")], &to).is_err());
        assert_eq!(fs::read_dir(&real).unwrap().count(), 0);
    }

    #[test]
    fn everything_vyne_needs_is_shipped() {
        assert!(FILES.iter().all(|(name, bytes)| !bytes.is_empty() && !name.starts_with('/')));
    }
}
