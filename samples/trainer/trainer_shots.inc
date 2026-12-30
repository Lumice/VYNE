namespace shots {

struct Pic { int w = 0, h = 0; std::vector<unsigned char> px; };
struct Box { float x0 = 1, y0 = 1, x1 = 0, y1 = 0; };
static std::atomic<int> g_job{0};
static Box g_box;
static int g_step = -1, g_done = 0, g_bad = 0;
static unsigned long long g_at = 0;
static std::vector<int> g_rows, g_path;
static bool g_wasOpen = false, g_stop = false;
static std::string g_dir;

static HWND GameWindow() {
    struct Find { DWORD pid; HWND best; long long area; } f{GetCurrentProcessId(), nullptr, 0};
    EnumWindows([](HWND h, LPARAM p) -> BOOL {
        auto& f = *reinterpret_cast<Find*>(p);
        DWORD pid = 0;
        RECT r{};
        GetWindowThreadProcessId(h, &pid);
        if (pid != f.pid || !IsWindowVisible(h) || IsIconic(h) || !GetClientRect(h, &r)) return TRUE;
        const long long a = static_cast<long long>(r.right) * r.bottom;
        if (a > f.area) f.area = a, f.best = h;
        return TRUE;
    }, reinterpret_cast<LPARAM>(&f));
    return f.area >= 320 * 240 ? f.best : nullptr;
}
static bool Dark(const Pic& p) {
    for (std::size_t i = 0; i + 3 < p.px.size(); i += 4 * 97) if (p.px[i] > 12 || p.px[i + 1] > 12 || p.px[i + 2] > 12) return false;
    return true;
}
static bool Copy(HWND h, Pic& out) {
    RECT r{};
    if (!GetClientRect(h, &r) || r.right < 16 || r.bottom < 16) return false;
    out.w = r.right, out.h = r.bottom;
    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    HBITMAP bmp = CreateCompatibleBitmap(screen, out.w, out.h);
    bool ok = false;
    if (mem && bmp) {
        HGDIOBJ old = SelectObject(mem, bmp);
        ok = PrintWindow(h, mem, 1 | 2) != 0;
        SelectObject(mem, old);
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER), bi.bmiHeader.biWidth = out.w, bi.bmiHeader.biHeight = -out.h;
        bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32, bi.bmiHeader.biCompression = BI_RGB;
        out.px.assign(static_cast<std::size_t>(out.w) * out.h * 4, 0);
        ok = ok && GetDIBits(mem, bmp, 0, static_cast<UINT>(out.h), out.px.data(), &bi, DIB_RGB_COLORS) == out.h;
    }
    if (bmp) DeleteObject(bmp);
    if (mem) DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    return ok && !Dark(out);
}
static bool Save(const Pic& p, int x, int y, int w, int h, const std::string& file) {
    if (w <= 0 || h <= 0 || x < 0 || y < 0 || x + w > p.w || y + h > p.h) return false;
    IWICImagingFactory* f = nullptr;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f)))) return false;
    IWICStream* s = nullptr;
    IWICBitmapEncoder* e = nullptr;
    IWICBitmapFrameEncode* fr = nullptr;
    wchar_t wide[MAX_PATH * 2] = {};
    MultiByteToWideChar(CP_ACP, 0, file.c_str(), -1, wide, MAX_PATH * 2 - 1);
    std::vector<unsigned char> rgb(static_cast<std::size_t>(w) * h * 3);
    for (int j = 0; j < h; ++j) {
        const unsigned char* a = p.px.data() + (static_cast<std::size_t>(y + j) * p.w + x) * 4;
        unsigned char* b = rgb.data() + static_cast<std::size_t>(j) * w * 3;
        for (int i = 0; i < w; ++i, a += 4, b += 3) b[0] = a[0], b[1] = a[1], b[2] = a[2];
    }
    WICPixelFormatGUID fmt = GUID_WICPixelFormat24bppBGR;
    const bool ok = SUCCEEDED(f->CreateStream(&s)) && SUCCEEDED(s->InitializeFromFilename(wide, GENERIC_WRITE)) && SUCCEEDED(f->CreateEncoder(GUID_ContainerFormatPng, nullptr, &e)) &&
                    SUCCEEDED(e->Initialize(s, WICBitmapEncoderNoCache)) && SUCCEEDED(e->CreateNewFrame(&fr, nullptr)) && SUCCEEDED(fr->Initialize(nullptr)) &&
                    SUCCEEDED(fr->SetSize(static_cast<UINT>(w), static_cast<UINT>(h))) && SUCCEEDED(fr->SetPixelFormat(&fmt)) && fmt == GUID_WICPixelFormat24bppBGR &&
                    SUCCEEDED(fr->WritePixels(static_cast<UINT>(h), static_cast<UINT>(w * 3), static_cast<UINT>(rgb.size()), rgb.data())) && SUCCEEDED(fr->Commit()) && SUCCEEDED(e->Commit());
    if (fr) fr->Release();
    if (e) e->Release();
    if (s) s->Release();
    f->Release();
    return ok;
}
static bool Shoot(const std::string& dir, const std::string& name, Box b) {
    const HRESULT co = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    Pic p;
    bool ok = false;
    if (HWND h = GameWindow()) for (int i = 0; i < 3 && !ok; ++i) { if (i) Sleep(150); ok = Copy(h, p); }
    ok = ok && Save(p, 0, 0, p.w, p.h, dir + name + ".png");
    if (ok && b.x1 > b.x0 && b.y1 > b.y0) {
        const int m = 0;
        const int x0 = std::clamp(static_cast<int>(b.x0 * p.w) - m, 0, p.w), y0 = std::clamp(static_cast<int>(b.y0 * p.h) - m, 0, p.h);
        const int x1 = std::clamp(static_cast<int>(b.x1 * p.w) + m, 0, p.w), y1 = std::clamp(static_cast<int>(b.y1 * p.h) + m, 0, p.h);
        ok = Save(p, x0, y0, x1 - x0, y1 - y0, dir + "menu only\\" + name + ".png");
    }
    if (SUCCEEDED(co)) CoUninitialize();
    return ok;
}

static void Eye() {
    static std::atomic<bool> busy{false};
    if (busy.exchange(true)) return;
    std::thread([] {
        Pic p;
        float look = -1.0f;
        if (HWND h = GameWindow(); h && (Copy(h, p) || !p.px.empty())) {
            unsigned count[256] = {}, n = 0;
            unsigned long long sum = 0;
            int most = 0;
            for (int y = p.h * 45 / 100; y < p.h * 88 / 100; y += 5)
                for (int x = p.w * 25 / 100; x < p.w * 72 / 100; x += 5) {
                    const unsigned char* c = p.px.data() + (static_cast<std::size_t>(y) * p.w + x) * 4;
                    const int l = (c[0] * 29 + c[1] * 150 + c[2] * 77) >> 8;
                    ++count[l], ++n, sum += static_cast<unsigned>(l), most = std::max(most, l);
                }
            unsigned half = 0;
            int mid = 0;
            while (mid < 255 && (half += count[mid]) * 2 < n) ++mid;
            if (n && most > 3) look = 0.5f * (static_cast<float>(sum) / static_cast<float>(n) + static_cast<float>(mid));
        }
        skyhook::eyeSeen.store(look), busy.store(false), skyhook::eyeDone.fetch_add(1);
    }).detach();
}

static bool Busy() { return g_step >= 0; }
static void Solid(shvi::ui::DrawList& l, shvi::ui::Color panel) {
    if (!Busy() || l.empty()) return;
    Box b;
    for (const auto& d : l) {
        if (d.kind == shvi::ui::DrawCmd::Text || d.w <= 0 || d.h <= 0) continue;
        b.x0 = std::min(b.x0, d.x), b.y0 = std::min(b.y0, d.y), b.x1 = std::max(b.x1, d.x + d.w), b.y1 = std::max(b.y1, d.y + d.h);
    }
    if (b.x1 <= b.x0 || b.y1 <= b.y0) return;
    shvi::ui::DrawCmd c;
    c.x = b.x0, c.y = b.y0, c.w = b.x1 - b.x0, c.h = b.y1 - b.y0, c.color = panel, c.color.a = 255;
    l.insert(l.begin(), c);
}
static void Seen(const shvi::ui::DrawList& l) {
    if (!Busy()) return;
    Box b;
    for (const auto& d : l) {
        if (d.kind == shvi::ui::DrawCmd::Text || d.w <= 0 || d.h <= 0) continue;
        b.x0 = std::min(b.x0, d.x), b.y0 = std::min(b.y0, d.y), b.x1 = std::max(b.x1, d.x + d.w), b.y1 = std::max(b.y1, d.y + d.h);
    }
    g_box = b;
}
static void Keys(std::vector<shvi::ui::Action>& a) {
    if (!Busy()) return;
    for (auto k : a) if (k == shvi::ui::Action::Back || k == shvi::ui::Action::Open) g_stop = true;
    a.clear();
}
static std::string FileName(int n, std::string s) {
    for (char& c : s) if (!std::isalnum(static_cast<unsigned char>(c)) && c != ' ' && c != '-') c = '-';
    char b[8];
    std::snprintf(b, sizeof(b), "%02d ", n);
    return b + s;
}
static void Step(trainer::Trainer& t, shvi::ui::Menu& m) {
    using shvi::ui::Action;
    const unsigned long long now = GetTickCount64();
    const auto home = [&] { m.SetOpen(true); for (int i = 0; i < 12 && m.Path().size() > 1; ++i) m.Handle(Action::Back); };
    if (wardhook::menuPics.exchange(false) && !Busy()) {
        const std::string root = wardhook::menuPicsDir;
        if (root.empty()) { t.Say("MENU PICTURES: COULD NOT FIND THE FOLDER", 5000); return; }
        SYSTEMTIME st;
        GetLocalTime(&st);
        char d[40];
        std::snprintf(d, sizeof(d), "%04d-%02d-%02d %02d-%02d-%02d\\", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
        g_dir = root + d;
        CreateDirectoryA(root.c_str(), nullptr), CreateDirectoryA(g_dir.c_str(), nullptr), CreateDirectoryA((g_dir + "menu only").c_str(), nullptr);
        g_wasOpen = m.IsOpen(), g_path = m.Path(), g_stop = false, g_done = g_bad = 0, g_rows.assign(1, -1);
        t.RootSearchSetActive(false), t.VsType(false);
        home();
        const auto& items = m.Current().Items();
        for (std::size_t i = 0; i < items.size(); ++i) if (items[i].kind == shvi::ui::Item::Submenu && items[i].page) g_rows.push_back(static_cast<int>(i));
        m.SetCursor(g_rows.size() > 1 ? g_rows[1] : 0);
        g_step = 0, g_at = now + 700, g_job = 0;
        return;
    }
    if (!Busy()) return;
    const int job = g_job.load();
    if (job == 1) return;
    if (job) {
        (job == 2 ? g_done : g_bad)++;
        g_job = 0, ++g_step;
        if (g_step < static_cast<int>(g_rows.size()) && !g_stop && g_bad < 2) {
            home();
            m.SetCursor(g_rows[static_cast<std::size_t>(g_step)]);
            m.Handle(Action::Select);
            g_at = now + 600;
            return;
        }
        g_stop = true;
    }
    if (g_stop) {
        home();
        m.RestorePath(g_path), m.SetOpen(g_wasOpen);
        char b[420];
        std::snprintf(b, sizeof(b), "trainer: menu pictures: %d taken, %d failed, in %s", g_done, g_bad, g_dir.c_str());
        shvi::api()->log(b);
        if (g_bad) t.Say("MENU PICTURES: COULD NOT COPY THE GAME WINDOW", 6000);
        else t.Say("MENU PICTURES: " + std::to_string(g_done) + " IN VYNE\\PICTURES", 6000);
        g_step = -1;
        return;
    }
    if (now < g_at) return;
    const std::string name = FileName(g_step, g_step ? m.Current().Title() : std::string("Home"));
    g_job = 1;
    std::thread([dir = g_dir, name, box = g_box] { g_job = Shoot(dir, name, box) ? 2 : 3; }).detach();
}

}
