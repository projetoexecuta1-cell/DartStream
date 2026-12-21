#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>
#include <cstring>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

using Microsoft::WRL::ComPtr;

namespace {
constexpr wchar_t kClassName[] = L"DartStreamMainWindow";
constexpr UINT_PTR kPreviewTimer = 1;
constexpr UINT kPreviewIntervalMs = 100;
constexpr int ID_START = 101;
constexpr int ID_STOP = 102;
constexpr int ID_CLEAR = 103;

HFONT g_font = nullptr;
HWND g_preview = nullptr;
HWND g_status = nullptr;
HBITMAP g_capture = nullptr;
bool g_running = false;

ComPtr<ID3D11Device> g_device;
ComPtr<ID3D11DeviceContext> g_context;
ComPtr<IDXGIOutputDuplication> g_duplication;
ComPtr<ID3D11Texture2D> g_staging;
UINT g_frameWidth = 0;
UINT g_frameHeight = 0;

void SetFont(HWND control) {
    if (control && g_font) SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(g_font), TRUE);
}
HWND Label(HWND parent, const wchar_t* text, int x, int y, int w, int h) {
    HWND c = CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE,
        x, y, w, h, parent, nullptr, GetModuleHandleW(nullptr), nullptr);
    SetFont(c);
    return c;
}
HWND Button(HWND parent, const wchar_t* text, int id, int x, int y, int w, int h, bool enabled = true) {
    HWND c = CreateWindowExW(0, L"BUTTON", text,
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | (enabled ? 0 : WS_DISABLED),
        x, y, w, h, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);
    SetFont(c);
    return c;
}
void SetStatus(const wchar_t* text) {
    if (g_status) SetWindowTextW(g_status, text);
}
void ClearBitmap() {
    if (g_capture) {
        DeleteObject(g_capture);
        g_capture = nullptr;
    }
    if (g_preview) InvalidateRect(g_preview, nullptr, TRUE);
}
void ShutdownCapture() {
    if (g_context) g_context->Flush();
    g_staging.Reset();
    g_duplication.Reset();
    g_context.Reset();
    g_device.Reset();
    g_frameWidth = 0;
    g_frameHeight = 0;
}
HRESULT InitializeCapture() {
    ShutdownCapture();

    ComPtr<IDXGIFactory1> factory;
    HRESULT hr = CreateDXGIFactory1(IID_PPV_ARGS(&factory));
    if (FAILED(hr)) return hr;

    ComPtr<IDXGIAdapter1> adapter;
    hr = factory->EnumAdapters1(0, &adapter);
    if (FAILED(hr)) return hr;

    D3D_FEATURE_LEVEL obtained{};
    const D3D_FEATURE_LEVEL levels[] = {
        D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0
    };
    hr = D3D11CreateDevice(adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr,
        D3D11_CREATE_DEVICE_BGRA_SUPPORT, levels, ARRAYSIZE(levels),
        D3D11_SDK_VERSION, &g_device, &obtained, &g_context);
    if (hr == E_INVALIDARG) {
        const D3D_FEATURE_LEVEL fallback[] = {
            D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0
        };
        hr = D3D11CreateDevice(adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr,
            D3D11_CREATE_DEVICE_BGRA_SUPPORT, fallback, ARRAYSIZE(fallback),
            D3D11_SDK_VERSION, &g_device, &obtained, &g_context);
    }
    if (FAILED(hr)) {
        ShutdownCapture();
        return hr;
    }

    ComPtr<IDXGIOutput> output;
    hr = adapter->EnumOutputs(0, &output);
    if (FAILED(hr)) {
        ShutdownCapture();
        return hr;
    }
    ComPtr<IDXGIOutput1> output1;
    hr = output.As(&output1);
    if (FAILED(hr)) {
        ShutdownCapture();
        return hr;
    }
    hr = output1->DuplicateOutput(g_device.Get(), &g_duplication);
    if (FAILED(hr)) {
        ShutdownCapture();
        return hr;
    }

    DXGI_OUTDUPL_DESC duplicationDesc{};
    g_duplication->GetDesc(&duplicationDesc);
    // Desktop Duplication normally exposes BGRA8. The preview copy below
    // assumes four bytes per pixel, so reject unsupported formats explicitly.
    if (duplicationDesc.ModeDesc.Format != DXGI_FORMAT_B8G8R8A8_UNORM) {
        ShutdownCapture();
        return DXGI_ERROR_UNSUPPORTED;
    }

    g_frameWidth = duplicationDesc.ModeDesc.Width;
    g_frameHeight = duplicationDesc.ModeDesc.Height;
    if (!g_frameWidth || !g_frameHeight ||
        g_frameWidth > static_cast<UINT>(LONG_MAX) ||
        g_frameHeight > static_cast<UINT>(LONG_MAX) ||
        static_cast<size_t>(g_frameWidth) > (static_cast<size_t>(-1) / 4)) {
        ShutdownCapture();
        return E_INVALIDARG;
    }

    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = g_frameWidth;
    desc.Height = g_frameHeight;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = duplicationDesc.ModeDesc.Format;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_STAGING;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    hr = g_device->CreateTexture2D(&desc, nullptr, &g_staging);
    if (FAILED(hr)) ShutdownCapture();
    return hr;
}
bool CaptureFrame() {
    if (!g_duplication || !g_context || !g_staging) return false;

    DXGI_OUTDUPL_FRAME_INFO frameInfo{};
    ComPtr<IDXGIResource> resource;
    HRESULT hr = g_duplication->AcquireNextFrame(0, &frameInfo, &resource);
    if (hr == DXGI_ERROR_WAIT_TIMEOUT) return true;
    if (hr == DXGI_ERROR_ACCESS_LOST) {
        hr = InitializeCapture();
        return SUCCEEDED(hr);
    }
    if (FAILED(hr)) return false;

    ComPtr<ID3D11Texture2D> desktopTexture;
    hr = resource.As(&desktopTexture);
    if (SUCCEEDED(hr)) {
        g_context->CopyResource(g_staging.Get(), desktopTexture.Get());
        D3D11_MAPPED_SUBRESOURCE mapped{};
        hr = g_context->Map(g_staging.Get(), 0, D3D11_MAP_READ, 0, &mapped);
        if (SUCCEEDED(hr)) {
            BITMAPINFO info{};
            info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            info.bmiHeader.biWidth = static_cast<LONG>(g_frameWidth);
            info.bmiHeader.biHeight = -static_cast<LONG>(g_frameHeight);
            info.bmiHeader.biPlanes = 1;
            info.bmiHeader.biBitCount = 32;
            info.bmiHeader.biCompression = BI_RGB;

            void* pixels = nullptr;
            HBITMAP bitmap = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS,
                &pixels, nullptr, 0);
            if (bitmap && pixels) {
                const size_t rowBytes = static_cast<size_t>(g_frameWidth) * 4;
                for (UINT y = 0; y < g_frameHeight; ++y) {
                    std::memcpy(static_cast<BYTE*>(pixels) + y * rowBytes,
                        static_cast<const BYTE*>(mapped.pData) + y * mapped.RowPitch,
                        rowBytes);
                }
                if (g_capture) DeleteObject(g_capture);
                g_capture = bitmap;
                if (g_preview) InvalidateRect(g_preview, nullptr, FALSE);
            } else {
                if (bitmap) DeleteObject(bitmap);
                hr = E_OUTOFMEMORY;
            }
            g_context->Unmap(g_staging.Get(), 0);
        }
    }

    g_duplication->ReleaseFrame();
    return SUCCEEDED(hr);
}
void StopPreview(HWND owner) {
    if (g_running) KillTimer(owner, kPreviewTimer);
    g_running = false;
    ShutdownCapture();
}
LRESULT CALLBACK PreviewProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc{};
        GetClientRect(hwnd, &rc);
        HBRUSH bg = CreateSolidBrush(RGB(13, 17, 23));
        FillRect(dc, &rc, bg);
        DeleteObject(bg);
        if (g_capture) {
            HDC mem = CreateCompatibleDC(dc);
            HGDIOBJ previous = SelectObject(mem, g_capture);
            BITMAP bm{};
            GetObjectW(g_capture, sizeof(bm), &bm);
            SetStretchBltMode(dc, HALFTONE);
            StretchBlt(dc, 0, 0, rc.right, rc.bottom,
                mem, 0, 0, bm.bmWidth, bm.bmHeight, SRCCOPY);
            SelectObject(mem, previous);
            DeleteDC(mem);
        } else {
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, RGB(154, 168, 182));
            const wchar_t* message =
                L"Pré-visualização aguardando captura\n\nClique em Iniciar prévia.";
            DrawTextW(dc, message, -1, &rc, DT_CENTER | DT_VCENTER | DT_WORDBREAK);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        g_font = CreateFontW(-17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        Label(hwnd, L"DARTSTREAM  |  PAINEL COMPACTO", 20, 18, 500, 28);
        Label(hwnd, L"PRÉ-VISUALIZAÇÃO", 20, 62, 560, 22);
        g_preview = CreateWindowExW(WS_EX_CLIENTEDGE, L"DartStreamPreview", L"",
            WS_CHILD | WS_VISIBLE, 20, 90, 560, 360, hwnd, nullptr,
            GetModuleHandleW(nullptr), nullptr);
        Button(hwnd, L"Iniciar prévia", ID_START, 20, 462, 180, 36);
        Button(hwnd, L"Parar prévia", ID_STOP, 210, 462, 160, 36);
        Button(hwnd, L"Limpar", ID_CLEAR, 380, 462, 120, 36);
        Label(hwnd, L"CONTROLES", 610, 62, 260, 22);
        Label(hwnd, L"Perfil inicial: 720p / 30 FPS", 610, 96, 260, 24);
        Label(hwnd, L"CENAS", 610, 140, 260, 22);
        Button(hwnd, L"Cena principal", 201, 610, 168, 250, 34, false);
        Button(hwnd, L"Cena vertical", 202, 610, 210, 250, 34, false);
        Label(hwnd, L"FONTES PLANEJADAS", 610, 260, 260, 22);
        Label(hwnd, L"Captura de tela e janela\nWebcam\nImagem e vídeo\nTexto e logotipo\nMicrofone e áudio do sistema",
            610, 290, 270, 120);
        Button(hwnd, L"Iniciar gravação", 203, 610, 430, 250, 36, false);
        Button(hwnd, L"Iniciar transmissão", 204, 610, 474, 250, 36, false);
        g_status = Label(hwnd,
            L"Captura contínua via DXGI Desktop Duplication. Sem gravação ou transmissão.",
            20, 535, 870, 32);
        SetWindowDisplayAffinity(hwnd, WDA_EXCLUDEFROMCAPTURE);
        return 0;
    }
    case WM_TIMER:
        if (wp == kPreviewTimer && g_running) {
            if (!CaptureFrame()) {
                StopPreview(hwnd);
                SetStatus(L"Falha na captura. Verifique suporte da GPU, sessão e monitor.");
            }
            return 0;
        }
        break;
    case WM_COMMAND:
        if (LOWORD(wp) == ID_START) {
            if (!g_running) {
                HRESULT hr = InitializeCapture();
                if (FAILED(hr)) {
                    SetStatus(L"DXGI Desktop Duplication indisponível neste dispositivo/sessão.");
                    return 0;
                }
                g_running = SetTimer(hwnd, kPreviewTimer, kPreviewIntervalMs, nullptr) != 0;
                if (g_running) {
                    CaptureFrame();
                    SetStatus(L"Prévia DXGI ativa. Protótipo a 10 atualizações/s; não é o encoder final.");
                } else {
                    ShutdownCapture();
                    SetStatus(L"Não foi possível iniciar o temporizador.");
                }
            }
            return 0;
        }
        if (LOWORD(wp) == ID_STOP) {
            StopPreview(hwnd);
            SetStatus(L"Prévia interrompida.");
            return 0;
        }
        if (LOWORD(wp) == ID_CLEAR) {
            StopPreview(hwnd);
            ClearBitmap();
            SetStatus(L"Prévia limpa e interrompida.");
            return 0;
        }
        return 0;
    case WM_DESTROY:
        StopPreview(hwnd);
        ClearBitmap();
        if (g_font) DeleteObject(g_font);
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    WNDCLASSEXW previewClass{ sizeof(WNDCLASSEXW) };
    previewClass.lpfnWndProc = PreviewProc;
    previewClass.hInstance = instance;
    previewClass.lpszClassName = L"DartStreamPreview";
    previewClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    previewClass.hbrBackground = reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    if (!RegisterClassExW(&previewClass)) return 1;

    WNDCLASSEXW wc{ sizeof(WNDCLASSEXW) };
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = instance;
    wc.lpszClassName = kClassName;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (!RegisterClassExW(&wc)) return 2;

    HWND hwnd = CreateWindowExW(0, kClassName, L"DartStream",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 920, 650,
        nullptr, nullptr, instance, nullptr);
    if (!hwnd) return 3;
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}
