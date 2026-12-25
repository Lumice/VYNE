#include <windows.h>
#include <objbase.h>
#include <shlwapi.h>
#include <wincodec.h>
#include <wrl.h>
#include <cstdio>
#include <cstring>
#include <string>
#include "WebView2.h"
#include "trainer_web.h"
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "user32.lib")

using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;

namespace webplay {
namespace {
std::wstring Wide(const std::string& s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}
std::string Narrow(const wchar_t* w) {
    if (!w) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<std::size_t>(n > 0 ? n - 1 : 0), '\0');
    if (n > 1) WideCharToMultiByte(CP_UTF8, 0, w, -1, s.data(), n, nullptr, nullptr);
    return s;
}
void Fail(Shared& s, const char* what, HRESULT hr) {
    char b[160];
    std::snprintf(b, sizeof(b), "%s (0x%08X)", what, static_cast<unsigned>(hr));
    { std::lock_guard<std::mutex> g(s.m); s.err = b; }
    s.state = -1;
}
void Decode(Shared& s, IWICImagingFactory* wic, IStream* png) {
    LARGE_INTEGER zero{};
    png->Seek(zero, STREAM_SEEK_SET, nullptr);
    ComPtr<IWICBitmapDecoder> dec;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICFormatConverter> conv;
    if (FAILED(wic->CreateDecoderFromStream(png, nullptr, WICDecodeMetadataCacheOnDemand, &dec)) || FAILED(dec->GetFrame(0, &frame))) return;
    if (FAILED(wic->CreateFormatConverter(&conv)) ||
        FAILED(conv->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom)))
        return;
    UINT w = 0, h = 0;
    conv->GetSize(&w, &h);
    std::vector<std::uint8_t> px(std::size_t(kW) * kH * 4, 255);
    const UINT cw = w < UINT(kW) ? w : UINT(kW), ch = h < UINT(kH) ? h : UINT(kH);
    WICRect r{0, 0, INT(cw), INT(ch)};
    std::vector<std::uint8_t> tmp(std::size_t(cw) * ch * 4);
    if (FAILED(conv->CopyPixels(&r, cw * 4, static_cast<UINT>(tmp.size()), tmp.data()))) return;
    for (UINT y = 0; y < ch; ++y) std::memcpy(px.data() + std::size_t(y) * kW * 4, tmp.data() + std::size_t(y) * cw * 4, std::size_t(cw) * 4);
    std::lock_guard<std::mutex> g(s.m);
    s.px.swap(px);
    ++s.ver;
}
}

void Run(std::shared_ptr<Shared> sp) {
    Shared& s = *sp;
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) { Fail(s, "COM did not start", E_FAIL); return; }
    WNDCLASSW wc{};
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"ShviPhoneBrowser";
    RegisterClassW(&wc);
    HWND hwnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, wc.lpszClassName, L"phone browser", WS_POPUP, -30000, -30000, kW, kH, nullptr, nullptr,
                                wc.hInstance, nullptr);
    if (!hwnd) { Fail(s, "no window for the browser", HRESULT_FROM_WIN32(GetLastError())); CoUninitialize(); return; }
    ShowWindow(hwnd, SW_SHOWNOACTIVATE);
    ComPtr<IWICImagingFactory> wic;
    CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic));
    ComPtr<ICoreWebView2Controller> controller;
    ComPtr<ICoreWebView2> view;
    std::string first;
    { std::lock_guard<std::mutex> g(s.m); first = s.url; }
    const std::wstring dataDir = Wide(s.dataDir);
    HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(
        nullptr, dataDir.empty() ? nullptr : dataDir.c_str(), nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>([&](HRESULT r, ICoreWebView2Environment* env) -> HRESULT {
            if (FAILED(r) || !env) { Fail(s, "WebView2 did not start (is the Edge WebView2 runtime installed?)", r); return S_OK; }
            env->CreateCoreWebView2Controller(hwnd, Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                [&](HRESULT r2, ICoreWebView2Controller* c) -> HRESULT {
                    if (FAILED(r2) || !c) { Fail(s, "the browser view was refused", r2); return S_OK; }
                    controller = c;
                    controller->get_CoreWebView2(&view);
                    RECT b{0, 0, kW, kH};
                    controller->put_Bounds(b);
                    controller->put_IsVisible(TRUE);
                    if (view) {
                        ComPtr<ICoreWebView2Settings> st;
                        if (SUCCEEDED(view->get_Settings(&st)) && st) { st->put_AreDevToolsEnabled(FALSE); st->put_AreDefaultContextMenusEnabled(FALSE); }
                        EventRegistrationToken tok{};
                        view->add_NavigationCompleted(Callback<ICoreWebView2NavigationCompletedEventHandler>(
                            [&](ICoreWebView2* w, ICoreWebView2NavigationCompletedEventArgs* a) -> HRESULT {
                                BOOL ok = FALSE;
                                a->get_IsSuccess(&ok);
                                LPWSTR u = nullptr, t = nullptr;
                                w->get_Source(&u);
                                w->get_DocumentTitle(&t);
                                std::lock_guard<std::mutex> g(s.m);
                                s.url = Narrow(u), s.title = Narrow(t);
                                if (!ok) {
                                    COREWEBVIEW2_WEB_ERROR_STATUS e{};
                                    a->get_WebErrorStatus(&e);
                                    char m[96];
                                    std::snprintf(m, sizeof(m), "This site can't be reached (error %d)", static_cast<int>(e));
                                    s.err = m;
                                } else s.err.clear();
                                CoTaskMemFree(u), CoTaskMemFree(t);
                                return S_OK;
                            }).Get(), &tok);
                        view->Navigate(Wide(first.empty() ? "https://duckduckgo.com/" : first).c_str());
                    }
                    s.state = 1;
                    return S_OK;
                }).Get());
            return S_OK;
        }).Get());
    if (FAILED(hr)) Fail(s, "WebView2 did not start (is the Edge WebView2 runtime installed?)", hr);
    bool capturing = false;
    ULONGLONG nextShot = 0;
    while (!s.stop && s.state >= 0) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
        if (view) {
            std::deque<Cmd> cmds;
            { std::lock_guard<std::mutex> g(s.m); cmds.swap(s.cmds); }
            for (const Cmd& c : cmds) {
                if (c.kind == Cmd::Navigate) view->Navigate(Wide(c.text).c_str());
                else if (c.kind == Cmd::Script) view->ExecuteScript(Wide(c.text).c_str(), nullptr);
                else if (c.kind == Cmd::Back) view->GoBack();
                else if (c.kind == Cmd::Forward) view->GoForward();
                else view->Reload();
            }
            const ULONGLONG now = GetTickCount64();
            if (!capturing && now >= nextShot && wic) {
                ComPtr<IStream> png;
                if (SUCCEEDED(CreateStreamOnHGlobal(nullptr, TRUE, &png))) {
                    capturing = true;
                    IStream* raw = png.Get();
                    raw->AddRef();
                    if (FAILED(view->CapturePreview(COREWEBVIEW2_CAPTURE_PREVIEW_IMAGE_FORMAT_PNG, raw,
                                                    Callback<ICoreWebView2CapturePreviewCompletedHandler>([&, raw](HRESULT r) -> HRESULT {
                                                        if (SUCCEEDED(r)) Decode(s, wic.Get(), raw);
                                                        raw->Release();
                                                        capturing = false;
                                                        nextShot = GetTickCount64() + 120;
                                                        return S_OK;
                                                    }).Get()))) {
                        raw->Release();
                        capturing = false;
                        nextShot = now + 500;
                    }
                }
            }
        }
        MsgWaitForMultipleObjects(0, nullptr, FALSE, 15, QS_ALLINPUT);
    }
    if (controller) controller->Close();
    view.Reset();
    controller.Reset();
    DestroyWindow(hwnd);
    CoUninitialize();
}
}
