#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <string>

namespace {
constexpr wchar_t kClassName[] = L"DartStreamMainWindow";
constexpr int ID_CAPTURE = 101;
constexpr int ID_CLEAR = 102;
HFONT g_font = nullptr;
HWND g_preview = nullptr;
HWND g_status = nullptr;
HBITMAP g_capture = nullptr;

void SetFont(HWND control) {
    if (control && g_font) SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(g_font), TRUE);
}
HWND Label(HWND parent, const wchar_t* text, int x, int y, int w, int h) {
    HWND c = CreateWindowExW(0,L"STATIC",text,WS_CHILD|WS_VISIBLE,
        x,y,w,h,parent,nullptr,GetModuleHandleW(nullptr),nullptr);
    SetFont(c); return c;
}
HWND Button(HWND parent,const wchar_t* text,int id,int x,int y,int w,int h,bool enabled=true) {
    HWND c=CreateWindowExW(0,L"BUTTON",text,WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON|(enabled?0:WS_DISABLED),
        x,y,w,h,parent,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);
    SetFont(c); return c;
}
void SetStatus(const wchar_t* text) {
    if(g_status) SetWindowTextW(g_status,text);
}
void ClearCapture() {
    if(g_capture) { DeleteObject(g_capture); g_capture=nullptr; }
    if(g_preview) InvalidateRect(g_preview,nullptr,TRUE);
}
bool CaptureDesktop(HWND owner) {
    RECT rc{}; GetClientRect(g_preview,&rc);
    const int targetW=rc.right-rc.left, targetH=rc.bottom-rc.top;
    if(targetW<=0||targetH<=0) return false;

    ShowWindow(owner,SW_MINIMIZE);
    Sleep(180);

    HDC screen=GetDC(nullptr);
    HDC memory=CreateCompatibleDC(screen);
    HBITMAP bitmap=CreateCompatibleBitmap(screen,targetW,targetH);
    HGDIOBJ old=SelectObject(memory,bitmap);
    const int screenW=GetSystemMetrics(SM_CXSCREEN);
    const int screenH=GetSystemMetrics(SM_CYSCREEN);
    SetStretchBltMode(memory,HALFTONE);
    const BOOL ok=StretchBlt(memory,0,0,targetW,targetH,screen,0,0,screenW,screenH,SRCCOPY|CAPTUREBLT);
    SelectObject(memory,old);
    DeleteDC(memory);
    ReleaseDC(nullptr,screen);
    ShowWindow(owner,SW_RESTORE);
    SetForegroundWindow(owner);

    if(!ok) { DeleteObject(bitmap); return false; }
    ClearCapture();
    g_capture=bitmap;
    InvalidateRect(g_preview,nullptr,TRUE);
    return true;
}
LRESULT CALLBACK PreviewProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_PAINT) {
        PAINTSTRUCT ps{}; HDC dc=BeginPaint(hwnd,&ps);
        RECT rc{}; GetClientRect(hwnd,&rc);
        HBRUSH bg=CreateSolidBrush(RGB(13,17,23));
        FillRect(dc,&rc,bg); DeleteObject(bg);
        if(g_capture) {
            HDC mem=CreateCompatibleDC(dc);
            HGDIOBJ old=SelectObject(mem,g_capture);
            BITMAP bm{}; GetObjectW(g_capture,sizeof(bm),&bm);
            SetStretchBltMode(dc,HALFTONE);
            StretchBlt(dc,0,0,rc.right,rc.bottom,mem,0,0,bm.bmWidth,bm.bmHeight,SRCCOPY);
            SelectObject(mem,old); DeleteDC(mem);
        } else {
            SetBkMode(dc,TRANSPARENT); SetTextColor(dc,RGB(154,168,182));
            const wchar_t* message=L"Pre-visualizacao inativa\n\nClique em Capturar tela para testar a captura.";
            DrawTextW(dc,message,-1,&rc,DT_CENTER|DT_VCENTER|DT_WORDBREAK);
        }
        EndPaint(hwnd,&ps); return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
LRESULT CALLBACK WindowProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
    case WM_CREATE: {
        g_font=CreateFontW(-17,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        Label(hwnd,L"DARTSTREAM  |  PAINEL COMPACTO",20,18,500,28);
        Label(hwnd,L"PRE-VISUALIZACAO",20,62,560,22);
        g_preview=CreateWindowExW(WS_EX_CLIENTEDGE,L"DartStreamPreview",L"",WS_CHILD|WS_VISIBLE,
            20,90,560,360,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);
        Button(hwnd,L"Capturar tela (teste)",ID_CAPTURE,20,462,270,36);
        Button(hwnd,L"Limpar prévia",ID_CLEAR,300,462,160,36);
        Label(hwnd,L"CONTROLES",610,62,260,22);
        Label(hwnd,L"Perfil inicial: 720p / 30 FPS",610,96,260,24);
        Label(hwnd,L"CENAS",610,140,260,22);
        Button(hwnd,L"Cena principal",201,610,168,250,34,false);
        Button(hwnd,L"Cena vertical",202,610,210,250,34,false);
        Label(hwnd,L"FONTES PLANEJADAS",610,260,260,22);
        Label(hwnd,L"Captura de tela e janela\nWebcam\nImagem e vídeo\nTexto e logotipo\nMicrofone e áudio do sistema",610,290,270,120);
        Button(hwnd,L"Iniciar gravação",203,610,430,250,36,false);
        Button(hwnd,L"Iniciar transmissão",204,610,474,250,36,false);
        g_status=Label(hwnd,L"Captura de tela experimental: uma imagem estática por clique. Sem gravação ou transmissão.",20,535,870,32);
        return 0;
    }
    case WM_COMMAND:
        if(LOWORD(wp)==ID_CAPTURE) {
            if(CaptureDesktop(hwnd)) SetStatus(L"Captura de tela concluída. Esta é uma prévia estática, não uma transmissão.");
            else SetStatus(L"Falha ao capturar a tela. Verifique permissões e tente novamente.");
            return 0;
        }
        if(LOWORD(wp)==ID_CLEAR) {
            ClearCapture();
            SetStatus(L"Pré-visualização limpa. Nenhuma captura está ativa.");
            return 0;
        }
        return 0;
    case WM_DESTROY:
        ClearCapture();
        if(g_font) DeleteObject(g_font);
        PostQuitMessage(0); return 0;
    default: return DefWindowProcW(hwnd,msg,wp,lp);
    }
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show) {
    WNDCLASSEXW previewClass{sizeof(WNDCLASSEXW)};
    previewClass.lpfnWndProc=PreviewProc; previewClass.hInstance=instance;
    previewClass.lpszClassName=L"DartStreamPreview"; previewClass.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    previewClass.hbrBackground=reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    if(!RegisterClassExW(&previewClass)) return 1;

    WNDCLASSEXW wc{sizeof(WNDCLASSEXW)};
    wc.lpfnWndProc=WindowProc; wc.hInstance=instance; wc.lpszClassName=kClassName;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW); wc.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);
    if(!RegisterClassExW(&wc)) return 2;
    HWND hwnd=CreateWindowExW(0,kClassName,L"DartStream",WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,CW_USEDEFAULT,920,650,nullptr,nullptr,instance,nullptr);
    if(!hwnd) return 3;
    ShowWindow(hwnd,show); UpdateWindow(hwnd);
    MSG msg{};
    while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
    return static_cast<int>(msg.wParam);
}
