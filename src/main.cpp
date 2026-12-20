#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace {
constexpr wchar_t kClassName[] = L"DartStreamMainWindow";
HFONT g_font = nullptr;

void SetFont(HWND control) {
    if (control && g_font) SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(g_font), TRUE);
}
HWND Label(HWND parent, const wchar_t* text, int x, int y, int w, int h) {
    HWND c = CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE,
        x, y, w, h, parent, nullptr, GetModuleHandleW(nullptr), nullptr);
    SetFont(c); return c;
}
HWND DisabledButton(HWND parent, const wchar_t* text, int x, int y, int w, int h) {
    HWND c = CreateWindowExW(0, L"BUTTON", text, WS_CHILD | WS_VISIBLE | WS_DISABLED,
        x, y, w, h, parent, nullptr, GetModuleHandleW(nullptr), nullptr);
    SetFont(c); return c;
}
LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        g_font = CreateFontW(-17,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        Label(hwnd,L"DARTSTREAM  |  PAINEL COMPACTO",20,18,500,28);
        Label(hwnd,L"PRE-VISUALIZACAO",20,62,560,22);
        HWND preview=CreateWindowExW(WS_EX_CLIENTEDGE,L"STATIC",
            L"Pre-visualizacao inativa\n\nFontes serao ativadas sob demanda.",
            WS_CHILD|WS_VISIBLE|SS_CENTER|SS_CENTERIMAGE,20,90,560,360,hwnd,nullptr,
            GetModuleHandleW(nullptr),nullptr); SetFont(preview);
        Label(hwnd,L"CONTROLES",610,62,260,22);
        Label(hwnd,L"Perfil inicial: 720p / 30 FPS",610,96,260,24);
        Label(hwnd,L"CENAS",610,140,260,22);
        DisabledButton(hwnd,L"Cena principal",610,168,250,34);
        DisabledButton(hwnd,L"Cena vertical",610,210,250,34);
        Label(hwnd,L"FONTES PREVISTAS",610,260,260,22);
        Label(hwnd,L"Captura de tela e janela\nWebcam\nImagem e video\nTexto e logotipo\nMicrofone e audio do sistema",610,290,270,120);
        DisabledButton(hwnd,L"Iniciar gravacao",610,430,250,36);
        DisabledButton(hwnd,L"Iniciar transmissao",610,474,250,36);
        Label(hwnd,L"Fundacao da interface - motor de video ainda nao integrado.",20,535,850,24);
        return 0;
    }
    case WM_DESTROY:
        if(g_font) DeleteObject(g_font);
        PostQuitMessage(0); return 0;
    default: return DefWindowProcW(hwnd,msg,wp,lp);
    }
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show) {
    WNDCLASSEXW wc{sizeof(WNDCLASSEXW)};
    wc.lpfnWndProc=WindowProc; wc.hInstance=instance; wc.lpszClassName=kClassName;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW); wc.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);
    if(!RegisterClassExW(&wc)) return 1;
    HWND hwnd=CreateWindowExW(0,kClassName,L"DartStream",WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,CW_USEDEFAULT,920,650,nullptr,nullptr,instance,nullptr);
    if(!hwnd) return 2;
    ShowWindow(hwnd,show); UpdateWindow(hwnd);
    MSG msg{};
    while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
    return static_cast<int>(msg.wParam);
}
