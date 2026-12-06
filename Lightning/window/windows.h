#define WINDOWS_LEAN_AND_MEAN
#include <windows.h>

#include <vulkan/vulkan_win32.h>
#define SURFACE_PLATFORM_VK_EXTENSION VK_KHR_WIN32_SURFACE_EXTENSION_NAME

static struct WingFX_instance {
    bool running;
    const char *title;

    bool keys[UINT8_MAX];
    bool mouse[NUMBER_MOUSE_BUTTONS];
    Vector2 mpos;

    uint32_t width, height;

    HINSTANCE conn;
    HWND window;
} wfx;

uint32_t KeyGetFromVK( WPARAM key ){
	if ( 'A' <= key && key <= 'Z'  ){
		return key;
	}

	// TODO: get rest of keys, basic latin is good enough for now tho.

	return 0;
}

int WINAPI wWinMain( HINSTANCE hInstance, HINSTANCE pPrevInstance, PWSTR pCmdLine, int nCmdShow ){
    wfx.conn = hInstance;
    ApplicationEntry( 0, 0 );

    return 0;
}

int64_t WINAPI WindowProcessor( HWND window, uint32_t msg, uint64_t wparam, int64_t lparam ){
    switch (msg){
    case WM_CLOSE:{
		wfx.running = false;
    } break;
	}
    return DefWindowProcW( window, msg, wparam, lparam );
}

Return_t InitGraphics( );
void InitWindow ( uint32_t width, uint32_t height, const char *title, enum WindowCreationFlags flag ){
    wfx.title = title;
    wfx.mpos = (Vector2){0, 0};
    wfx.width = width;
    wfx.height = height;

    const wchar_t *windowclass = L"Lightning Main Window";
    WNDCLASSW winclass = {};
    winclass.lpfnWndProc = WindowProcessor;
    winclass.hInstance = wfx.conn;
    winclass.lpszClassName = windowclass;
    RegisterClassW( &winclass );

    wfx.window = CreateWindowExW(
        0,
	windowclass,
	L"need to convert title to wide chars",
	WS_OVERLAPPEDWINDOW,
	CW_USEDEFAULT, CW_USEDEFAULT,
	width, height,
	NULL, NULL,
	wfx.conn, NULL
    );
    if (wfx.window == NULL) ExitOnError( "Couldn't create window :(" );

    ShowWindow( wfx.window, SW_SHOW );
    UpdateWindow( wfx.window );

    wfx.running = true;
    
    ExitOnError(InitGraphics( ));
}

void *GetWindowSystem( void ){
    return wfx.conn;
}

void TerminateGraphics( );
void TerminateApp( ){

    exit(0);
}

nodisc bool AppRunning( ){
    return wfx.running;
}

nodisc WindowEvent *GetWindowEvents( void ){
	WindowEvent *ret = NEW_STRUCT( WindowEvent );
	ret->type = WET_Start;
	WindowEvent *on = ret;
	
	MSG event;

	while (PeekMessageW( &event, 0, 0, 0, PM_REMOVE )){
		TranslateMessage( &event );
		DispatchMessage( &event );

		if (event.message == WM_NULL){
			break;
		}
		on->next = NEW_STRUCT( WindowEvent );
		on = on->next;
		
		switch (event.message){
		case WM_SYSKEYDOWN: // followthrough
		case WM_KEYDOWN:{
			/* theres a on of cool stuff for lparam :0 <https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-keydown> */
			WPARAM key = event.wParam;
			uint32_t k = KeyGetFromVK( key );

			*on = (WindowEvent){
                WET_Key,
                {.key = (struct WE_Key){
                    k,
                    true, false, false
                }},
                nullptr
            };

			wfx.keys[k] = true;
		} break;

		case WM_SYSKEYUP: // followthrough
		case WM_KEYUP:{
			WPARAM key = event.wParam;
			uint32_t k = KeyGetFromVK( key );
			
			*on = (WindowEvent){
                WET_Key,
                {.key = (struct WE_Key){
                    k,
                    false, false, false
                }},
                nullptr
            };

			wfx.keys[k] = false;
		} break;

		case WM_LBUTTONDOWN: {
			*on = (WindowEvent){
				WET_MouseClk,
				{.mc = (struct WE_MouseClk){MB_Left, 1}},
				nullptr
			};
			wfx.mouse[0] = true;
		} break;
		case WM_LBUTTONUP: {
			*on = (WindowEvent){
				WET_MouseClk,
				{.mc = (struct WE_MouseClk){MB_Left, 0}},
				nullptr
			};
			wfx.mouse[0] = false;
		} break;

		case WM_MBUTTONDOWN: {
			*on = (WindowEvent){
				WET_MouseClk,
				{.mc = (struct WE_MouseClk){MB_Middle, 1}},
				nullptr
			};
			wfx.mouse[1] = true;
		} break;
		case WM_MBUTTONUP: {
			*on = (WindowEvent){
				WET_MouseClk,
				{.mc = (struct WE_MouseClk){MB_Middle, 0}},
				nullptr
			};
			wfx.mouse[1] = false;
		} break;

		case WM_RBUTTONDOWN: {
			*on = (WindowEvent){
				WET_MouseClk,
				{.mc = (struct WE_MouseClk){MB_Right, 1}},
				nullptr
			};
			wfx.mouse[2] = true;
		} break;
		case WM_RBUTTONUP: {
			*on = (WindowEvent){
				WET_MouseClk,
				{.mc = (struct WE_MouseClk){MB_Right, 0}},
				nullptr
			};
			wfx.mouse[2] = false;
		} break;

		case WM_MOUSEMOVE: {
			float x = (float)LOWORD(event.lParam), y = (float)HIWORD(event.lParam);
			*on = (WindowEvent){
				WET_MouseMove,
				{.mm = (struct WE_MouseMove){ x, y }},
				nullptr
			};
			wfx.mpos = (Vector2){x, y};
		} break;

		default: {
			*on = (WindowEvent){
				WET_Unknown, {}, nullptr
			};
		} break;
		}
	}

	
	on->next = NEW_STRUCT( WindowEvent );
	on->next->type = WET_End;
    return ret;
}

/*
void ClearWindowEvents( WindowEvent *events ){
    if (events->type != WET_End){
        ClearWindowEvents( events->next );
    }
    free(events);
}
*/
