#include <windows.h>
#include <cstdio>
#include "trainer_tv.h"
#ifdef _WIN32
#include <mfapi.h>
#include <mfmediaengine.h>
#include <wincodec.h>
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")
namespace tvplay {
class Notify final : public IMFMediaEngineNotify {
public:
    explicit Notify(std::shared_ptr<Shared> s) : s_(std::move(s)) {}
    STDMETHODIMP QueryInterface(REFIID r, void** p) override {
        if (r == __uuidof(IUnknown) || r == __uuidof(IMFMediaEngineNotify)) { *p = static_cast<IMFMediaEngineNotify*>(this); AddRef(); return S_OK; }
        *p = nullptr;
        return E_NOINTERFACE;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return ++ref_; }
    STDMETHODIMP_(ULONG) Release() override { const ULONG r = --ref_; if (!r) delete this; return r; }
    STDMETHODIMP EventNotify(DWORD e, DWORD_PTR p1, DWORD p2) override {
        if (e == MF_MEDIA_ENGINE_EVENT_ERROR) {
            char b[96];
            std::snprintf(b, sizeof(b), "the stream could not be played (media error %u, 0x%08X)", static_cast<unsigned>(p1), static_cast<unsigned>(p2));
            { std::lock_guard<std::mutex> g(s_->m); s_->err = b; }
            s_->state = -1;
        } else if (e == MF_MEDIA_ENGINE_EVENT_PLAYING) s_->state = 2;
        else if (e == MF_MEDIA_ENGINE_EVENT_ENDED) s_->state = 3;
        return S_OK;
    }
private:
    std::atomic<ULONG> ref_{1};
    std::shared_ptr<Shared> s_;
};
void Run(std::shared_ptr<Shared> s) {
    const bool com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
    MFStartup(MF_VERSION);
    IMFMediaEngineClassFactory* f = nullptr;
    IMFAttributes* a = nullptr;
    IMFMediaEngine* e = nullptr;
    IWICImagingFactory* wic = nullptr;
    IWICBitmap* bmp = nullptr;
    auto* n = new Notify(s);
    constexpr int W = 854, H = 480;
    HRESULT hr = CoCreateInstance(CLSID_MFMediaEngineClassFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f));
    if (SUCCEEDED(hr)) hr = MFCreateAttributes(&a, 2);
    if (SUCCEEDED(hr)) hr = a->SetUnknown(MF_MEDIA_ENGINE_CALLBACK, n);
    if (SUCCEEDED(hr)) hr = a->SetUINT32(MF_MEDIA_ENGINE_VIDEO_OUTPUT_FORMAT, 87);
    if (SUCCEEDED(hr)) hr = f->CreateInstance(0, a, &e);
    if (SUCCEEDED(hr)) hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic));
    if (SUCCEEDED(hr)) hr = wic->CreateBitmap(W, H, GUID_WICPixelFormat32bppBGRA, WICBitmapCacheOnDemand, &bmp);
    if (SUCCEEDED(hr)) {
        std::wstring u(s->url.begin(), s->url.end());
        BSTR b = SysAllocString(u.c_str());
        hr = e->SetSource(b);
        SysFreeString(b);
    }
    if (SUCCEEDED(hr)) hr = e->Play();
    if (FAILED(hr)) {
        char b[96];
        std::snprintf(b, sizeof(b), "the player could not start (0x%08X)", static_cast<unsigned>(hr));
        { std::lock_guard<std::mutex> g(s->m); s->err = b; }
        s->state = -1;
    } else if (s->state == 0) s->state = 1;
    std::vector<std::uint8_t> tmp;
    float vol = -1.0f;
    while (!s->stop && s->state >= 0) {
        if (vol != s->volume) { vol = s->volume; e->SetVolume(vol); }
        LONGLONG pts = 0;
        if (e->OnVideoStreamTick(&pts) == S_OK) {
            MFVideoNormalizedRect from{0.0f, 0.0f, 1.0f, 1.0f};
            RECT to{0, 0, W, H};
            MFARGB black{0, 0, 0, 255};
            if (SUCCEEDED(e->TransferVideoFrame(bmp, &from, &to, &black))) {
                IWICBitmapLock* lk = nullptr;
                WICRect r{0, 0, W, H};
                if (SUCCEEDED(bmp->Lock(&r, WICBitmapLockRead, &lk))) {
                    UINT size = 0, stride = 0;
                    BYTE* p = nullptr;
                    lk->GetStride(&stride);
                    lk->GetDataPointer(&size, &p);
                    if (p && stride >= W * 4u) {
                        tmp.resize(std::size_t(W) * H * 4);
                        for (int y = 0; y < H; ++y) {
                            const BYTE* row = p + std::size_t(y) * stride;
                            std::uint8_t* o = tmp.data() + std::size_t(y) * W * 4;
                            for (int x = 0; x < W; ++x) o[x * 4] = row[x * 4 + 2], o[x * 4 + 1] = row[x * 4 + 1], o[x * 4 + 2] = row[x * 4], o[x * 4 + 3] = 255;
                        }
                        std::lock_guard<std::mutex> g(s->m);
                        s->px.swap(tmp);
                        s->w = W, s->h = H;
                        ++s->ver;
                    }
                    lk->Release();
                }
            }
        }
        Sleep(8);
    }
    if (e) { e->Shutdown(); e->Release(); }
    if (bmp) bmp->Release();
    if (wic) wic->Release();
    if (a) a->Release();
    if (f) f->Release();
    n->Release();
    MFShutdown();
    if (com) CoUninitialize();
}
}
#endif
