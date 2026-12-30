//! The library cargo built for this run (`libvyne.so`), as the title's host sees it: a stand-in
//! for PengVIn's mod host loads it, ticks it and draws its overlay. A host function the stand-in
//! does not provide aborts the process, so the test also shows which ones VYNE touches.
//!
//! With `VYNE_TITLE_EXE` naming the title's executable (build 1794606036), the stand-in maps it as
//! PengVIn does, and VYNE's signatures, hooks and menu are tested on the real code, with a player
//! in story mode and natives that all answer 0. Without it, the test is of the refusal of a title
//! that VYNE cannot read.
//!
//! One test: the library can be loaded only once per process.
use pengvin_mod::{
    ABI_VERSION, EntryFn, HostApi, ModCallbacks, Utf8,
    code::{CODE_MISMATCH, CODE_OK, CodeApi, CodePatch},
    detours::{DetourDesc, DetoursApi, DetoursMoreApi, HOOK_OK},
    hooks::{GuardedFn, MemoryApi, MemoryExtApi, NativesApi, ScriptObserverFn},
    input::{InputApi, InputMoreApi, Pad, PadVendor},
    keyboard::KeyboardApi,
    overlay::{MeshVertex, Overlay},
    regions::{MemoryRegion, RegionsApi},
};
use std::{
    collections::BTreeMap,
    ffi::{CStr, CString, c_char, c_int, c_void},
    path::PathBuf,
    sync::{
        Mutex, OnceLock,
        atomic::{AtomicU64, AtomicUsize, Ordering::SeqCst},
    },
    thread,
    time::Duration,
};

const BUILD: u32 = 1794606036;
const RTLD_NOW: c_int = 2;
const SIGSEGV: c_int = 11;
const SA_SIGINFO: c_int = 4;
const SA_NODEFER: c_int = 0x4000_0000;
const PROT_READ: c_int = 1;
const PROT_WRITE: c_int = 2;
const PROT_EXEC: c_int = 4;
const MAP_PRIVATE: c_int = 2;
const MAP_ANONYMOUS: c_int = 0x20;
const MAP_FIXED_NOREPLACE: c_int = 0x10_0000;
const PAGE: usize = 4096;
const VK_F4: u8 = 0x73;

// The title's globals the signatures lead to in build 1794606036.
const MODE: usize = 0xAAE_3B70;
/// `script_call`, where PengVIn puts its own 14-byte jump.
const SCRIPT_CALL: usize = 0x3DE_1F10;
/// Functions of the title that PengVIn's own mods hook too, and how much of each they replace:
/// Wasted Extender's timer, and some of Villain Wear's item natives.
const OTHER_MODS: [(usize, usize); 7] = [
    (0x3E8_57D0, 12),
    (0x3E8_9D00, 13),
    (0x3E8_A640, 13),
    (0x3E9_09E0, 13),
    (0x4A8_3450, 13),
    (0x4A8_4790, 13),
    (0x3E8_DFD0, 13),
];
/// Gives an entity its reference. The stand-in player has none of what the title's own needs.
const MAKE_REF: usize = 0x2A_6520;
const PLAYER_PED: usize = 0xAB5_6E38;
const PLAYER_PED_ID: u64 = 0x6471_F11F_F69D_8A77;
/// The radio mods, Kerosene and PengVIn call this one to see whether the wheel is open.
const WHEEL_OPEN: usize = 0x12_AC20;
/// How much memory the title streams into, and the title's own number for it.
const STREAM_BUDGET: usize = 0x9C3_E060;
const OWN_BUDGET: u64 = 0x1_85C0_0000;
const STORY_MODE: u32 = 0x5B5E_EFFE;
/// One of the modes `kOtherContentModes` names.
const ONLINE: u32 = 0x609A_E393;

/// glibc's `struct sigaction` on x86-64.
#[repr(C)]
struct SigAction {
    handler: usize,
    mask: [u64; 16],
    flags: c_int,
    restorer: usize,
}

unsafe extern "C" {
    fn dlopen(file: *const c_char, mode: c_int) -> *mut c_void;
    fn dlsym(handle: *mut c_void, name: *const c_char) -> *mut c_void;
    fn dlerror() -> *const c_char;
    fn sigaction(sig: c_int, act: *const SigAction, old: *mut SigAction) -> c_int;
    fn mmap(address: *mut c_void, len: usize, prot: c_int, flags: c_int, fd: c_int, offset: i64) -> *mut c_void;
    fn mprotect(address: *mut c_void, len: usize, prot: c_int) -> c_int;
    fn alarm(seconds: u32) -> u32;
    fn syscall(number: i64, ...) -> i64;
}

// ---- the stand-in ABI v1 host -----------------------------------------------------------

static LOG: Mutex<Vec<String>> = Mutex::new(Vec::new());
static TEXTS: Mutex<Vec<String>> = Mutex::new(Vec::new());
static NATIVES: Mutex<BTreeMap<u64, usize>> = Mutex::new(BTreeMap::new());
/// Targets hooked, and whether each is on.
static HOOKS: Mutex<Vec<(usize, bool)>> = Mutex::new(Vec::new());
/// The detour on [`WHEEL_OPEN`].
static WHEEL_DETOUR: AtomicUsize = AtomicUsize::new(0);
/// What PLAYER_PED_ID answers.
static PED: AtomicU64 = AtomicU64::new(0);
/// Where the title's code was written over.
static PATCHED: Mutex<Vec<usize>> = Mutex::new(Vec::new());
static ROUTED: AtomicUsize = AtomicUsize::new(0);
static OVERLAY_RECTS: AtomicUsize = AtomicUsize::new(0);
static KEY: AtomicU64 = AtomicU64::new(0);
static IMAGE: AtomicUsize = AtomicUsize::new(0);
static IMAGE_SIZE: AtomicUsize = AtomicUsize::new(0);
static THREAD: AtomicUsize = AtomicUsize::new(0);
static TLS: AtomicUsize = AtomicUsize::new(0);
static OBSERVER: AtomicUsize = AtomicUsize::new(0);

fn missing() -> ! {
    eprintln!("the port called a host function the stand-in does not provide\n{}", log_lines());
    std::process::abort()
}
extern "C" fn trap() {
    missing()
}

unsafe extern "C" fn host_log(_: usize, _: u8, msg: Utf8) {
    // SAFETY: the mod lends `msg` for this synchronous call.
    if let Some(text) = unsafe { msg.text(8192) } {
        LOG.lock().unwrap().push(text.to_owned());
    }
}
unsafe extern "C" fn host_toast(_: usize, _: Utf8, _: u32) {}

unsafe extern "C" fn natives_resolve(_: Utf8) -> u64 {
    0
}
extern "C" fn natives_exists(_: u64) -> bool {
    true
}
unsafe extern "C" fn natives_invoke(hash: u64, _: *const u64, _: usize, out: *mut u64, n: usize) -> bool {
    *NATIVES.lock().unwrap().entry(hash).or_default() += 1;
    // SAFETY: the mod's result cells.
    unsafe { std::ptr::write_bytes(out, 0, n) };
    if n > 0 && hash == PLAYER_PED_ID {
        // SAFETY: as above.
        unsafe { out.write(PED.load(SeqCst)) };
    }
    true
}
extern "C" fn natives_on_script_thread() -> bool {
    true
}
extern "C" fn natives_script_thread() -> usize {
    THREAD.load(SeqCst)
}

fn in_image(addr: usize, len: usize) -> bool {
    let base = IMAGE.load(SeqCst);
    addr >= base && addr + len <= base + IMAGE_SIZE.load(SeqCst)
}
unsafe extern "C" fn memory_read(addr: usize, out: *mut u8, len: usize) -> bool {
    // SAFETY: inside the mapped image; the mod's own buffer.
    in_image(addr, len) && {
        unsafe { std::ptr::copy_nonoverlapping(addr as *const u8, out, len) };
        true
    }
}
unsafe extern "C" fn memory_write(_: usize, _: *const u8, _: usize) -> bool {
    false
}
extern "C" fn memory_is_readable(addr: usize, len: usize) -> bool {
    in_image(addr, len)
}
unsafe extern "C" fn memory_find_pattern(_: usize, _: usize, _: Utf8) -> usize {
    0
}
unsafe extern "C" fn memory_call_win64(_: usize, _: *const u64, _: usize, _: *mut u64, _: *mut u32) -> bool {
    false
}
extern "C" fn memory_title_tls_block() -> usize {
    TLS.load(SeqCst)
}
extern "C" fn memory_win32_tid() -> u32 {
    1
}
unsafe extern "C" fn ext_run_guarded(_: usize, _: GuardedFn, _: usize, _: *mut u32, _: *mut usize) -> bool {
    missing()
}
unsafe extern "C" fn ext_script_thread(_: usize) -> usize {
    THREAD.load(SeqCst)
}
unsafe extern "C" fn ext_observe(_: usize, cb: Option<ScriptObserverFn>, _: usize) -> u64 {
    OBSERVER.store(cb.map_or(0, |f| f as *const () as usize), SeqCst);
    1
}
unsafe extern "C" fn ext_unobserve(_: usize, _: u64) -> bool {
    true
}
unsafe extern "C" fn ext_patch_live(_: usize, _: usize, _: *const u8, _: *const u8, _: usize) -> bool {
    missing()
}
unsafe extern "C" fn ext_output_size(_: usize, w: *mut u32, h: *mut u32) {
    // SAFETY: the mod's own integers.
    unsafe {
        w.write(1280);
        h.write(720);
    }
}

/// The title's memory is one writable region in this process, everything else is free.
unsafe extern "C" fn regions_query(_: usize, addr: usize, out: *mut MemoryRegion) -> bool {
    let (base, size) = (IMAGE.load(SeqCst), IMAGE_SIZE.load(SeqCst));
    let page = addr & !(PAGE - 1);
    let mut r = MemoryRegion { size: size_of::<MemoryRegion>() as u32, base: page, ..MemoryRegion::default() };
    if in_image(addr, 1) {
        r.allocation_base = base;
        r.region_size = (base + size - page) as u64;
        (r.state, r.protect, r.kind) = (0x1000, 0x04, 0x100_0000);
    } else {
        r.state = 0x10000;
        r.region_size = if page < base { base - page } else { (1 << 47) - page } as u64;
    }
    // SAFETY: the mod's own region.
    unsafe { out.write(r) };
    addr < 1 << 47
}

/// What a chain hands a detour as the original: a Win64 function that returns 0.
extern "win64" fn original() -> u64 {
    0
}
extern "win64" fn wheel_is_open() -> u64 {
    1
}
unsafe extern "C" fn detours_install(_: usize, desc: *const DetourDesc, handle: *mut u64) -> u32 {
    // SAFETY: the mod's own request and handle.
    unsafe {
        let d = &*desc;
        assert!(in_image(d.target, 16), "a hook outside the title at {:#x}", d.target);
        // Functions of this title are 16-byte aligned: anything else is a wrong address.
        assert_eq!(d.target % 16, 0, "a hook inside a function at {:#x}", d.target - IMAGE.load(SeqCst));
        let wheel = d.target == IMAGE.load(SeqCst) + WHEEL_OPEN;
        if wheel {
            WHEEL_DETOUR.store(d.detour, SeqCst);
        }
        if !d.out_original.is_null() {
            d.out_original.write(if wheel { wheel_is_open } else { original } as *const () as usize);
        }
        let mut hooks = HOOKS.lock().unwrap();
        hooks.push((d.target, true));
        handle.write(hooks.len() as u64);
    }
    HOOK_OK
}
/// The title as its file has it, without the jump `map_title` writes.
static OWN: OnceLock<Vec<u8>> = OnceLock::new();
unsafe extern "C" fn own_bytes(_: usize, target: usize, out: *mut u8, len: usize) -> bool {
    let own = target.checked_sub(IMAGE.load(SeqCst)).and_then(|rva| OWN.get()?.get(rva..rva + len));
    // SAFETY: the mod's own buffer.
    own.map(|b| unsafe { std::ptr::copy_nonoverlapping(b.as_ptr(), out, len) }).is_some()
}
unsafe extern "C" fn detours_remove(_: usize, _: u64) -> u32 {
    HOOK_OK
}
unsafe extern "C" fn detours_set(_: usize, handle: u64, on: bool) -> u32 {
    HOOKS.lock().unwrap()[handle as usize - 1].1 = on;
    HOOK_OK
}
unsafe extern "C" fn detours_set_target(_: usize, _: usize, _: bool) -> u32 {
    missing()
}

unsafe extern "C" fn code_alloc(_: usize, len: usize, _: u32) -> usize {
    let mut at = (IMAGE.load(SeqCst) + IMAGE_SIZE.load(SeqCst)).next_multiple_of(0x10000);
    loop {
        // SAFETY: only where nothing is mapped.
        let p = unsafe {
            mmap(at as *mut c_void, len, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0)
        } as usize;
        if p == at {
            return p;
        }
        at += 0x10000;
    }
}
unsafe extern "C" fn code_protect(_: usize, addr: usize, len: usize, access: u32) -> bool {
    assert_eq!(access, 0x20, "a code page left writable");
    // SAFETY: a block of `code_alloc`.
    unsafe { mprotect(addr as *mut c_void, len, PROT_READ | PROT_EXEC) == 0 }
}
unsafe extern "C" fn code_free(_: usize, _: usize) -> bool {
    true
}
unsafe extern "C" fn code_patch(_: usize, patches: *const CodePatch, n: usize, _: u32) -> u32 {
    // SAFETY: the mod's own patches.
    for p in unsafe { std::slice::from_raw_parts(patches, n) } {
        assert!(in_image(p.addr, p.len as usize), "a patch outside the title");
        assert!(!p.expected.is_null(), "a patch that does not look at what is there");
        // SAFETY: `len` bytes of the title, and of the mod's own buffer.
        let same = unsafe {
            std::slice::from_raw_parts(p.addr as *const u8, p.len as usize) == std::slice::from_raw_parts(p.expected, p.len as usize)
        };
        if !same {
            return CODE_MISMATCH;
        }
        PATCHED.lock().unwrap().push(p.addr);
        let page = p.addr & !(PAGE - 1);
        // SAFETY: the test's own copy of the title; no other thread runs it.
        unsafe {
            assert_eq!(mprotect(page as *mut c_void, 2 * PAGE, PROT_READ | PROT_WRITE), 0);
            std::ptr::copy_nonoverlapping(p.bytes, p.addr as *mut u8, p.len as usize);
            assert_eq!(mprotect(page as *mut c_void, 2 * PAGE, PROT_READ | PROT_EXEC), 0);
        }
    }
    CODE_OK
}
unsafe extern "C" fn code_add_table(_: usize, _: *const c_void, _: u32, _: u64) -> bool {
    missing()
}
unsafe extern "C" fn code_delete_table(_: usize, _: *const c_void) -> bool {
    missing()
}

extern "C" fn input_focus(_: usize, _: bool) -> bool {
    false
}
extern "C" fn input_block_title(_: usize, _: u32) {}
extern "C" fn input_is_key_down(vk: u8) -> bool {
    KEY.load(SeqCst) == u64::from(vk)
}
unsafe extern "C" fn input_pad_state(_: u32, _: *mut Pad) -> bool {
    false
}
extern "C" fn input_pad_vendor(_: u32) -> u8 {
    PadVendor::Generic as u8
}
unsafe extern "C" fn input_pointer_pos(_: *mut f32, _: *mut f32) -> bool {
    false
}
extern "C" fn input_set_cursor_visible(_: usize, _: bool) {}
extern "C" fn input_window_focused() -> bool {
    true
}
unsafe extern "C" fn more_mouse(_: usize) -> u32 {
    0
}
unsafe extern "C" fn keyboard_text(_: usize, vk: u8, _: u8, out: *mut u8, cap: usize) -> usize {
    if !vk.is_ascii_alphanumeric() || cap == 0 {
        return 0;
    }
    // SAFETY: at least one byte.
    unsafe { out.write(vk.to_ascii_lowercase()) };
    1
}

/// A full ABI v1 `HostApi`: every table VYNE does not use points at `trap`.
fn mock_host_api(timestamp: u32, data_dir: &'static str, mod_dir: &'static str) -> Box<HostApi> {
    let mut h = Box::<HostApi>::new_uninit();
    let p = h.as_mut_ptr();
    // SAFETY: the box holds a `HostApi`; every word is written before it is read.
    unsafe {
        let words = p.cast::<usize>();
        for i in 0..size_of::<HostApi>() / size_of::<usize>() {
            words.add(i).write(trap as *const () as usize);
        }
        (&raw mut (*p).abi_version).write(ABI_VERSION);
        (&raw mut (*p).size).write(size_of::<HostApi>() as u32);
        (&raw mut (*p).title_base).write(IMAGE.load(SeqCst));
        (&raw mut (*p).title_image_size).write(IMAGE_SIZE.load(SeqCst) as u32);
        (&raw mut (*p).title_timestamp).write(timestamp);
        (&raw mut (*p).mod_id).write(Utf8::new("vyne"));
        (&raw mut (*p).data_dir).write(Utf8::new(data_dir));
        (&raw mut (*p).mod_dir).write(Utf8::new(mod_dir));
        (&raw mut (*p).title_dir).write(Utf8::new(""));
        (&raw mut (*p).ctx).write(0);
        (&raw mut (*p).log).write(host_log);
        (&raw mut (*p).toast).write(host_toast);
        (&raw mut (*p).natives).write(NativesApi {
            resolve: natives_resolve,
            exists: natives_exists,
            invoke: natives_invoke,
            on_script_thread: natives_on_script_thread,
            script_thread: natives_script_thread,
        });
        (&raw mut (*p).memory).write(MemoryApi {
            read: memory_read,
            write: memory_write,
            is_readable: memory_is_readable,
            find_pattern: memory_find_pattern,
            call_win64: memory_call_win64,
            title_tls_block: memory_title_tls_block,
            win32_tid: memory_win32_tid,
        });
        (&raw mut (*p).memory_ext).write(MemoryExtApi {
            ctx: 0,
            run_guarded: ext_run_guarded,
            current_script_thread: ext_script_thread,
            register_script_observer: ext_observe,
            unregister_script_observer: ext_unobserve,
            patch_live: ext_patch_live,
            output_size: ext_output_size,
        });
        (&raw mut (*p).regions).write(RegionsApi { ctx: 0, query: regions_query });
        (&raw mut (*p).detours).write(DetoursApi {
            ctx: 1,
            install: detours_install,
            remove: detours_remove,
            set_enabled: detours_set,
            set_target_enabled: detours_set_target,
        });
        (&raw mut (*p).detours_more).write(DetoursMoreApi { ctx: 1, original_bytes: own_bytes });
        (&raw mut (*p).code).write(CodeApi {
            ctx: 1,
            near_alloc: code_alloc,
            near_protect: code_protect,
            near_free: code_free,
            patch_paused: code_patch,
            add_function_table: code_add_table,
            delete_function_table: code_delete_table,
        });
        (&raw mut (*p).input).write(InputApi {
            ctx: 0,
            focus: input_focus,
            block_title: input_block_title,
            is_key_down: input_is_key_down,
            pad_state: input_pad_state,
            pad_vendor: input_pad_vendor,
            pointer_pos: input_pointer_pos,
            set_cursor_visible: input_set_cursor_visible,
            window_focused: input_window_focused,
        });
        (&raw mut (*p).input_more).write(InputMoreApi { mouse_buttons: more_mouse, ..InputMoreApi::unsupported(0) });
        (&raw mut (*p).keyboard).write(KeyboardApi { key_text: keyboard_text, ..KeyboardApi::unsupported(0) });
        h.assume_init()
    }
}

#[allow(clippy::too_many_arguments)]
mod mock_overlay_fns {
    use super::*;

    pub unsafe extern "C" fn rect(
        _: usize,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
    ) {
        OVERLAY_RECTS.fetch_add(1, SeqCst);
    }
    pub unsafe extern "C" fn outline(
        _: usize,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
    ) {
    }
    pub unsafe extern "C" fn line(
        _: usize,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
    ) {
    }
    pub unsafe extern "C" fn text(
        _: usize,
        _: f32,
        _: f32,
        text: Utf8,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: i32,
    ) {
        // SAFETY: lent for this call.
        if let Some(text) = unsafe { text.text(1024) } {
            TEXTS.lock().unwrap().push(text.to_owned());
        }
    }
    pub unsafe extern "C" fn measure(_: usize, text: Utf8, scale: f32, w: *mut f32, h: *mut f32) {
        // A font 8 pixels a letter and 18 a line.
        // SAFETY: the mod's own floats and text, valid for this call.
        unsafe {
            w.write(text.len as f32 * 8.0 * scale);
            h.write(18.0 * scale);
        }
    }
    pub unsafe extern "C" fn image(
        _: usize,
        _: Utf8,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
    ) -> i32 {
        1
    }
    pub unsafe extern "C" fn push_clip(_: usize, _: f32, _: f32, _: f32, _: f32) {}
    pub unsafe extern "C" fn pop_clip(_: usize) {}
    pub unsafe extern "C" fn canvas_create(_: usize, _: u32, _: u32) -> u32 {
        0
    }
    pub unsafe extern "C" fn canvas_update(
        _: usize,
        _: u32,
        _: *const u8,
        _: usize,
        _: u32,
    ) -> i32 {
        0
    }
    pub unsafe extern "C" fn canvas_draw(
        _: usize,
        _: u32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
    ) -> i32 {
        0
    }
    pub unsafe extern "C" fn canvas_destroy(_: usize, _: u32) {}
    pub unsafe extern "C" fn image_release(_: usize, _: Utf8) -> i32 {
        0
    }
    pub unsafe extern "C" fn image_load_memory(
        _: usize,
        _: u64,
        _: *const u8,
        _: usize,
        _: *mut u32,
        _: *mut u32,
    ) -> i32 {
        0
    }
    pub unsafe extern "C" fn image_draw_memory(
        _: usize,
        _: u64,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: i32,
    ) -> i32 {
        0
    }
    pub unsafe extern "C" fn image_release_memory(_: usize, _: u64) -> i32 {
        0
    }
    pub unsafe extern "C" fn canvas_update_rect(
        _: usize,
        _: u32,
        _: u32,
        _: u32,
        _: u32,
        _: u32,
        _: *const u8,
        _: usize,
        _: u32,
    ) -> i32 {
        0
    }
    pub unsafe extern "C" fn circle(
        _: usize,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
    ) {
    }
    pub unsafe extern "C" fn triangle(
        _: usize,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
    ) {
    }
    pub unsafe extern "C" fn rect_gradient(
        _: usize,
        _: f32,
        _: f32,
        _: f32,
        _: f32,
        _: *const [f32; 4],
    ) {
    }
    pub unsafe extern "C" fn draw_mesh(
        _: usize,
        _: u32,
        _: *const MeshVertex,
        _: usize,
        _: *const u32,
        _: usize,
    ) {
    }
}

fn mock_overlay(width: f32, height: f32) -> Overlay {
    Overlay {
        size: size_of::<Overlay>() as u32,
        ctx: 0,
        width,
        height,
        rect: mock_overlay_fns::rect,
        outline: mock_overlay_fns::outline,
        line: mock_overlay_fns::line,
        text: mock_overlay_fns::text,
        measure: mock_overlay_fns::measure,
        image: mock_overlay_fns::image,
        push_clip: mock_overlay_fns::push_clip,
        pop_clip: mock_overlay_fns::pop_clip,
        canvas_create: mock_overlay_fns::canvas_create,
        canvas_update: mock_overlay_fns::canvas_update,
        canvas_draw: mock_overlay_fns::canvas_draw,
        canvas_destroy: mock_overlay_fns::canvas_destroy,
        image_add: mock_overlay_fns::image,
        image_release: mock_overlay_fns::image_release,
        image_load_memory: mock_overlay_fns::image_load_memory,
        image_draw_memory: mock_overlay_fns::image_draw_memory,
        image_release_memory: mock_overlay_fns::image_release_memory,
        canvas_update_rect: mock_overlay_fns::canvas_update_rect,
        canvas_draw_add: mock_overlay_fns::canvas_draw,
        circle: mock_overlay_fns::circle,
        triangle: mock_overlay_fns::triangle,
        rect_gradient: mock_overlay_fns::rect_gradient,
        draw_mesh: mock_overlay_fns::draw_mesh,
    }
}

/// PengVIn's fault router. Nothing in this test may fault outside VYNE's own guards.
extern "C" fn router(_: c_int, info: *const u8, ucontext: *mut c_void) {
    ROUTED.fetch_add(1, SeqCst);
    // SAFETY: the kernel's siginfo_t and ucontext_t: si_addr at 16, RIP at 40 + 16 * 8.
    let (address, rip) =
        unsafe { (info.add(16).cast::<usize>().read(), ucontext.cast::<u8>().add(168).cast::<usize>().read()) };
    let base = IMAGE.load(SeqCst);
    eprintln!("an unguarded fault on {address:#x} at {rip:#x} (title {:#x})\n{}", rip.wrapping_sub(base), log_lines());
    std::process::abort();
}

fn log_lines() -> String {
    LOG.try_lock().map(|l| l.join("\n")).unwrap_or_default()
}

fn map(at: usize, len: usize) -> usize {
    let fixed = if at == 0 { 0 } else { MAP_FIXED_NOREPLACE };
    // SAFETY: a fresh anonymous mapping.
    let p = unsafe {
        mmap(at as *mut c_void, len, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | fixed, -1, 0)
    };
    assert!(p as isize != -1 && (at == 0 || p as usize == at), "mmap at {at:#x}");
    p as usize
}

/// Maps the executable at its preferred base, its sections protected as they ask, with a player
/// in story mode.
fn map_title(path: &str) {
    let file = std::fs::read(path).expect("VYNE_TITLE_EXE");
    let u16_at = |at: usize| usize::from(u16::from_le_bytes(file[at..at + 2].try_into().unwrap()));
    let u32_at = |at: usize| u32::from_le_bytes(file[at..at + 4].try_into().unwrap()) as usize;
    let nt = u32_at(0x3C);
    assert_eq!(u32_at(nt + 8), BUILD as usize, "another build of the title");
    let base = usize::try_from(u64::from_le_bytes(file[nt + 48..nt + 56].try_into().unwrap())).unwrap();
    let (size, headers) = (u32_at(nt + 80), u32_at(nt + 84));
    let image = map(base, size);
    IMAGE.store(image, SeqCst);
    IMAGE_SIZE.store(size, SeqCst);
    // SAFETY: the mapping above; every section lies in it.
    unsafe {
        std::ptr::copy_nonoverlapping(file.as_ptr(), image as *mut u8, headers);
        for i in 0..u16_at(nt + 6) {
            let s = nt + 24 + u16_at(nt + 20) + 40 * i;
            let (len, rva, raw_len, raw) = (u32_at(s + 8), u32_at(s + 12), u32_at(s + 16), u32_at(s + 20));
            let n = raw_len.min(len);
            std::ptr::copy_nonoverlapping(file[raw..raw + n].as_ptr(), (image + rva) as *mut u8, n);
            if u32_at(s + 36) & 0x2000_0000 != 0 {
                if (rva..rva + len).contains(&SCRIPT_CALL) {
                    let own = std::slice::from_raw_parts(image as *const u8, size).to_vec();
                    assert!(OWN.set(own).is_ok());
                    let jump = [0xFF, 0x25, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8];
                    std::ptr::copy_nonoverlapping(jump.as_ptr(), (image + SCRIPT_CALL) as *mut u8, 14);
                    // Another mod's hooks, there before VYNE: a jump over the first instructions.
                    for (rva, len) in OTHER_MODS {
                        let mut jump = vec![0xE9, 0, 0, 0, 0];
                        jump.resize(len, 0x90);
                        std::ptr::copy_nonoverlapping(jump.as_ptr(), (image + rva) as *mut u8, len);
                    }
                    // mov qword ptr [rdx], 1; mov rax, rdx; ret
                    let make_ref = [0x48, 0xC7, 0x02, 1, 0, 0, 0, 0x48, 0x89, 0xD0, 0xC3];
                    assert!((rva..rva + len).contains(&MAKE_REF));
                    std::ptr::copy_nonoverlapping(make_ref.as_ptr(), (image + MAKE_REF) as *mut u8, make_ref.len());
                }
                assert_eq!(mprotect((image + rva) as *mut c_void, len, PROT_READ | PROT_EXEC), 0);
            }
        }
        let mode = map(0, PAGE);
        ((mode + 0x40) as *mut u32).write(STORY_MODE);
        ((mode + 0x48) as *mut u32).write(STORY_MODE);
        ((image + MODE) as *mut usize).write(mode);
        ((image + PLAYER_PED) as *mut usize).write(map(0, 4 * PAGE));
        ((image + STREAM_BUDGET) as *mut u64).write(OWN_BUDGET);
    }
}

/// `gs` as Win64 code finds it: the TEB, with the array of thread-local blocks.
fn enter_title_thread() {
    let teb = map(0, 2 * PAGE);
    // SAFETY: the mapping above; ARCH_SET_GS on this thread only, which glibc does not use.
    unsafe {
        ((teb + PAGE) as *mut usize).write(TLS.load(SeqCst));
        ((teb + 0x58) as *mut usize).write(teb + PAGE);
        ((teb + 0x30) as *mut usize).write(teb);
        assert_eq!(syscall(158, 0x1001, teb), 0, "arch_prctl");
    }
}

/// The title's functions, as they are now.
fn code() -> Vec<u8> {
    // SAFETY: the code section of `map_title`, which starts one page into the image.
    unsafe { std::slice::from_raw_parts((IMAGE.load(SeqCst) + PAGE) as *const u8, SCRIPT_CALL + 0x200_0000) }.to_vec()
}
fn stream_budget() -> u64 {
    // SAFETY: a global of the mapped title, which VYNE's thread writes whole.
    unsafe { ((IMAGE.load(SeqCst) + STREAM_BUDGET) as *const u64).read_volatile() }
}

struct TempDir(PathBuf);
impl Drop for TempDir {
    fn drop(&mut self) {
        let _ = std::fs::remove_dir_all(&self.0);
    }
}

fn library() -> PathBuf {
    let exe = std::env::current_exe().unwrap();
    for folder in exe.ancestors().skip(1) {
        let units = std::fs::read_dir(folder.join("build/vyne")).into_iter().flatten().flatten();
        let mut found: Vec<PathBuf> = units
            .map(|unit| unit.path().join("out/libvyne.so"))
            .chain([folder.join("deps/libvyne.so")])
            .filter(|path| path.is_file())
            .collect();
        found.sort_by_key(|path| std::fs::metadata(path).and_then(|m| m.modified()).ok());
        if let Some(newest) = found.pop() {
            return newest;
        }
    }
    panic!("no libvyne.so beside {}", exe.display())
}

#[test]
fn the_library_exports_only_the_mod_entry() {
    use object::{Object, ObjectSymbol};
    let bytes = std::fs::read(library()).unwrap();
    let elf = object::File::parse(&*bytes).unwrap();
    let exported: Vec<&str> = elf
        .dynamic_symbols()
        .filter(|s| s.is_definition() && s.is_global())
        .map(|s| s.name().unwrap())
        .collect();
    assert_eq!(exported, ["pengvin_mod_entry"]);
}

#[test]
fn the_port_loads_and_its_menu_opens() {
    // SAFETY: plain libc call; a wait that never ends fails the test instead of hanging it.
    unsafe { alarm(100) };
    let title = std::env::var("VYNE_TITLE_EXE").ok();
    match &title {
        Some(path) => map_title(path),
        None => {
            IMAGE.store(map(0, 16 * PAGE), SeqCst);
            IMAGE_SIZE.store(16 * PAGE, SeqCst);
        }
    }
    let thread_object = map(0, 4 * PAGE);
    // SAFETY: the mapping above: a script thread with an instance.
    unsafe { ((thread_object + 8) as *mut usize).write(thread_object + PAGE) };
    THREAD.store(thread_object, SeqCst);
    TLS.store(map(0, 16 * PAGE), SeqCst);

    let temp = TempDir(std::env::temp_dir().join(format!("vyne-test-{}", std::process::id())));
    let data = temp.0.join(".pengvin/data/vyne");
    std::fs::create_dir_all(data.join("vyne/saves/settings")).unwrap();
    // Settings of an earlier session.
    std::fs::write(data.join("stream-budget.txt"), "1234\r\n").unwrap();
    std::fs::write(data.join("vyne/saves/settings/s_Auto save.txt"), "vyne 1\nt player.safearms 1 \nend\n").unwrap();
    let data_str: &'static str = Box::leak(data.to_str().unwrap().to_owned().into_boxed_str());
    let package = env!("CARGO_MANIFEST_DIR");
    let action = SigAction {
        handler: router as *const () as usize,
        mask: [0; 16],
        flags: SA_SIGINFO | SA_NODEFER,
        restorer: 0,
    };
    // SAFETY: the stand-in router, installed before the library as PengVIn does.
    assert_eq!(unsafe { sigaction(SIGSEGV, &action, std::ptr::null_mut()) }, 0);

    let path = CString::new(library().to_str().unwrap()).unwrap();
    // SAFETY: the library under test.
    let handle = unsafe { dlopen(path.as_ptr(), RTLD_NOW) };
    // SAFETY: dlerror's string is valid until the next dl call.
    assert!(!handle.is_null(), "dlopen: {:?}", unsafe { CStr::from_ptr(dlerror()) });
    // SAFETY: the exported entry point, with PengVIn's `EntryFn` signature.
    let entry: EntryFn = unsafe { std::mem::transmute(dlsym(handle, c"pengvin_mod_entry".as_ptr())) };

    let load = |host: &HostApi| {
        let mut callbacks = ModCallbacks::default();
        // SAFETY: a full HostApi and zeroed ModCallbacks, as PengVIn passes them.
        let accepted = unsafe { entry(host, &mut callbacks) };
        assert_eq!(accepted, callbacks.tick.is_some(), "a refused load populated callbacks");
        accepted.then_some(callbacks)
    };
    // Another build, and a PengVIn older than ABI v1.6: refused before anything is touched.
    assert!(load(&mock_host_api(BUILD + 1, data_str, package)).is_none(), "another build was accepted");
    let mut old = mock_host_api(BUILD, data_str, package);
    old.size = std::mem::offset_of!(HostApi, register_command) as u32;
    assert!(load(&old).is_none(), "ABI v1.4 was accepted");

    let before_vyne = title.as_ref().map(|_| code());
    if title.is_some() {
        thread::sleep(Duration::from_millis(300));
        assert!(LOG.lock().unwrap().iter().all(|l| !l.contains("stream budget")), "a refused VYNE ran: {}", log_lines());
        assert_eq!(stream_budget(), OWN_BUDGET, "a refused VYNE wrote to the title");
    }

    let host = mock_host_api(BUILD, data_str, package);
    let loaded = load(&host);
    if title.is_none() {
        assert!(loaded.is_none(), "a title without VYNE's signatures was accepted");
        assert!(HOOKS.lock().unwrap().is_empty());
        return;
    }
    println!("{}", log_lines());
    let callbacks = loaded.expect("refused");
    assert!(data.join("natives/1794606036.json").is_file(), "the shipped files are not in place");

    let (tick, overlay, on_key) = (callbacks.tick.unwrap(), callbacks.overlay.unwrap(), callbacks.on_key.unwrap());
    let mut frame = 0;
    // Each frame on another OS thread, as the title's job threads do.
    let mut step = |n: u32| {
        for _ in 0..n {
            frame += 1;
            // SAFETY: the callbacks stay valid until `shutdown`.
            thread::spawn(move || unsafe {
                enter_title_thread();
                tick(0, frame, 1.0 / 60.0, true);
            })
            .join()
            .unwrap();
            thread::sleep(Duration::from_millis(4));
        }
    };
    let drawn = || {
        TEXTS.lock().unwrap().clear();
        OVERLAY_RECTS.store(0, SeqCst);
        let surface = mock_overlay(1280.0, 720.0);
        // SAFETY: a full Overlay table for this synchronous call.
        unsafe { overlay(0, &raw const surface) };
        (OVERLAY_RECTS.load(SeqCst), TEXTS.lock().unwrap().clone())
    };
    let key = |vk: u8, down: bool| {
        KEY.store(if down { u64::from(vk) } else { 0 }, SeqCst);
        // SAFETY: a valid input call.
        unsafe { on_key(0, vk, down, 0, 0) };
    };

    // The guard needs 30 offline ticks before anything of VYNE runs.
    step(20);
    assert!(NATIVES.lock().unwrap().is_empty(), "VYNE ran before the online guard was armed");
    // Then VYNE waits until the player has had a reference for a second.
    let opened = || LOG.lock().unwrap().iter().any(|line| line.contains("game-ready gate open"));
    step(20);
    assert!(!opened(), "VYNE did not wait for the player to settle");
    for _ in 0..100 {
        if opened() {
            break;
        }
        step(10);
    }
    assert!(opened(), "VYNE never started");
    step(60);
    // Every screen VYNE opens needs these; another mod's hook on the same function must not stop them.
    for line in [
        "trainer: wardrobe timer hook: ok",
        "trainer: wardrobe list hooks: ok",
        "trainer: gun shop sale hooks: ok",
        "trainer: wardrobe hooks: open + prompt hooked",
        "trainer: mechanic sizes: 18 of 18 hooks on",
        "trainer: wardrobe item trace: 124 of 134 lookups watched",
    ] {
        assert!(LOG.lock().unwrap().iter().any(|l| l.contains(line)), "not in the log: {line}");
    }
    assert_eq!(stream_budget(), 1234 << 20, "the saved budget is not used");
    let before = LOG.lock().unwrap().len();
    println!("--- idle: {:?}", drawn());
    key(VK_F4, true);
    step(3);
    key(VK_F4, false);
    step(60);
    let (rects, texts) = drawn();
    println!("--- menu: {rects} rectangles, {texts:?}");
    for line in &LOG.lock().unwrap()[before.min(40)..] {
        println!("{line}");
    }
    println!("--- {} natives used, hooks {:x?}", NATIVES.lock().unwrap().len(), HOOKS.lock().unwrap());
    assert!(rects > 0 && !texts.is_empty(), "F4 did not open the menu");

    // Every page of the menu's first level opens and closes.
    for _ in 0..texts.len().min(16) {
        for vk in [0x0D, 0x08, 0x28] {
            key(vk, true);
            step(2);
            key(vk, false);
            step(6);
            println!("--- key {vk:#x}: {:?}", drawn().1);
        }
    }

    PED.store(1, SeqCst);
    // "Allow weapons anywhere" is on, from the settings above, which VYNE
    // loads 15 s after it starts. The title is told that no wheel is
    // open, and another mod that asks still hears the truth.
    for _ in 0..500 {
        if WHEEL_DETOUR.load(SeqCst) != 0 {
            break;
        }
        step(10);
    }
    let detour = WHEEL_DETOUR.load(SeqCst);
    assert!(detour != 0, "weapons anywhere is not on: {}", log_lines());
    assert!(HOOKS.lock().unwrap().contains(&(IMAGE.load(SeqCst) + WHEEL_OPEN, true)), "the hook is off");
    // SAFETY: the port's Win64 detour, which takes nothing.
    let from_a_mod = unsafe { std::mem::transmute::<usize, extern "win64" fn() -> u8>(detour) }();
    assert_eq!(from_a_mod, 1, "another mod does not see that the wheel is open");
    // sub rsp, 28h; call rcx; add rsp, 28h; ret
    let call = [0x48, 0x83, 0xEC, 0x28, 0xFF, 0xD1, 0x48, 0x83, 0xC4, 0x28, 0xC3];
    let page = (IMAGE.load(SeqCst) + PAGE) as *mut u8;
    // SAFETY: the test's own copy of the title; the bytes are put back before anything runs them.
    let from_the_title = unsafe {
        let was = std::slice::from_raw_parts(page, call.len()).to_vec();
        assert_eq!(mprotect(page.cast(), PAGE, PROT_READ | PROT_WRITE), 0);
        std::ptr::copy_nonoverlapping(call.as_ptr(), page, call.len());
        assert_eq!(mprotect(page.cast(), PAGE, PROT_READ | PROT_EXEC), 0);
        let r = std::mem::transmute::<*mut u8, extern "win64" fn(usize) -> u8>(page)(detour);
        assert_eq!(mprotect(page.cast(), PAGE, PROT_READ | PROT_WRITE), 0);
        std::ptr::copy_nonoverlapping(was.as_ptr(), page, was.len());
        assert_eq!(mprotect(page.cast(), PAGE, PROT_READ | PROT_EXEC), 0);
        r
    };
    assert_eq!(from_the_title, 0, "the title does not get VYNE's answer");

    // An online session stops VYNE until the title restarts.
    let ours = before_vyne.unwrap();
    println!("--- the title's code was changed at {:x?}", PATCHED.lock().unwrap());
    assert!(!PATCHED.lock().unwrap().is_empty() && code() != ours, "nothing to put back: the test proves nothing");
    // Another mod's hook over one of VYNE's changes, which VYNE must leave.
    let theirs = PATCHED.lock().unwrap()[0];
    let jump = [0xE9, 0x11, 0x22, 0x33, 0x44];
    let at = theirs - IMAGE.load(SeqCst) - PAGE;
    // SAFETY: the test's own copy of the title; nothing runs this code.
    unsafe {
        let page = (theirs & !(PAGE - 1)) as *mut c_void;
        assert_eq!(mprotect(page, 2 * PAGE, PROT_READ | PROT_WRITE), 0);
        std::ptr::copy_nonoverlapping(jump.as_ptr(), theirs as *mut u8, jump.len());
        assert_eq!(mprotect(page, 2 * PAGE, PROT_READ | PROT_EXEC), 0);
    }
    // SAFETY: the mode object of `map_title`.
    let mode = unsafe { ((IMAGE.load(SeqCst) + MODE) as *const usize).read() };
    // SAFETY: as above.
    unsafe { ((mode + 0x48) as *mut u32).write(ONLINE) };
    step(1);
    NATIVES.lock().unwrap().clear();
    assert_eq!(drawn(), (0, Vec::new()), "the menu stayed on the screen online");
    let on: Vec<_> = HOOKS.lock().unwrap().iter().filter(|h| h.1).map(|h| h.0).collect();
    assert!(on.is_empty(), "hooks still on online: {on:x?}");
    let now = code();
    assert_eq!(now[at..at + 5], jump, "VYNE wrote over another mod's hook");
    let left: Vec<_> = (0..now.len()).filter(|&i| now[i] != ours[i] && !(at..at + 32).contains(&i)).take(8).collect();
    assert!(left.is_empty(), "the title's code is still changed online at {left:x?}");
    thread::sleep(Duration::from_millis(700));
    assert_eq!(stream_budget(), OWN_BUDGET, "the title did not get its own budget back online");
    // SAFETY: as above.
    unsafe { ((mode + 0x48) as *mut u32).write(STORY_MODE) };
    step(60);
    assert!(NATIVES.lock().unwrap().is_empty(), "VYNE went on after an online session");

    // SAFETY: the last calls before `host` drops.
    unsafe {
        callbacks.shutdown.unwrap()(0);
        tick(0, 9999, 1.0 / 60.0, true);
    }
    assert_eq!(ROUTED.load(SeqCst), 0);
}
