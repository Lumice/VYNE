//! PNG and JPEG pictures as straight RGBA, for VYNE's banners and vehicle pictures.
use crate::host;
use std::{
    ffi::{CStr, c_char},
    io::Cursor,
    path::{Component, Path, PathBuf},
};

/// The menu's images are screen-sized at most.
const MAX_SIDE: u32 = 4096;
const MAX_FILE: u64 = 32 << 20;

/// A Windows path in the mod's data folder; `None` for one outside it.
fn jailed(windows: &str, dir: &Path) -> Option<PathBuf> {
    let path = PathBuf::from(windows.replace('\\', "/"));
    let inside = path.starts_with(dir) && !path.components().any(|c| c == Component::ParentDir);
    inside.then_some(path)
}

fn decode(bytes: &[u8]) -> Option<(u32, u32, Vec<u8>)> {
    let mut reader = image::ImageReader::new(Cursor::new(bytes)).with_guessed_format().ok()?;
    let mut limits = image::Limits::default();
    limits.max_image_width = Some(MAX_SIDE);
    limits.max_image_height = Some(MAX_SIDE);
    reader.limits(limits);
    let rgba = reader.decode().ok()?.into_rgba8();
    Some((rgba.width(), rgba.height(), rgba.into_raw()))
}

/// The picture's pixels, `4 * w * h` bytes for `vyne_free_image`, or null.
///
/// # Safety
/// A nul-terminated path, and two writable sizes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn vyne_decode_image(path: *const c_char, w: *mut u32, h: *mut u32) -> *mut u8 {
    host::guarded(std::ptr::null_mut(), || {
        if path.is_null() || w.is_null() || h.is_null() {
            return std::ptr::null_mut();
        }
        // SAFETY: the caller's promise.
        let path = unsafe { CStr::from_ptr(path) }.to_str().ok();
        let picture = host::data_dir_path()
            .and_then(|dir| jailed(path?, dir))
            .filter(|p| p.metadata().is_ok_and(|m| m.is_file() && m.len() <= MAX_FILE))
            .and_then(|p| std::fs::read(p).ok())
            .and_then(|bytes| decode(&bytes));
        let Some((width, height, pixels)) = picture else { return std::ptr::null_mut() };
        // SAFETY: checked above; the caller's promise.
        unsafe {
            w.write(width);
            h.write(height);
        }
        Box::into_raw(pixels.into_boxed_slice()).cast()
    })
}

/// # Safety
/// A picture of `vyne_decode_image` with its own sizes, once; or null.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn vyne_free_image(pixels: *mut u8, w: u32, h: u32) {
    if !pixels.is_null() {
        let len = w as usize * h as usize * 4;
        // SAFETY: the box `vyne_decode_image` gave away.
        drop(unsafe { Box::from_raw(std::ptr::slice_from_raw_parts_mut(pixels, len)) });
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn a_png_decodes_to_straight_rgba() {
        let mut png = Vec::new();
        image::RgbaImage::from_raw(2, 1, vec![255, 0, 0, 255, 0, 0, 255, 128])
            .unwrap()
            .write_to(&mut Cursor::new(&mut png), image::ImageFormat::Png)
            .unwrap();
        assert_eq!(decode(&png), Some((2, 1, vec![255, 0, 0, 255, 0, 0, 255, 128])));
        assert_eq!(decode(&png[..20]), None);
        assert_eq!(decode(b"not a picture"), None);
    }

    #[test]
    fn only_paths_in_the_data_folder_open() {
        let dir = Path::new("/data/vyne");
        assert_eq!(jailed("\\data\\vyne\\a\\b.png", dir), Some(PathBuf::from("/data/vyne/a/b.png")));
        assert_eq!(jailed("/data/vyne-other/b.png", dir), None);
        assert_eq!(jailed("/data/vyne/../b.png", dir), None);
        assert_eq!(jailed("C:\\b.png", dir), None);
    }
}
