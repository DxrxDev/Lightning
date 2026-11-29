#define WINDOWS_LEAN_AND_MEAN
#include <windows.h>

#include <vulkan/vulkan_win32.h>
#define SURFACE_PLATFORM_VK_EXTENSION VK_KHR_WIN32_SURFACE_EXTENSION_NAME

static struct WingFX_instance{
    bool running;
    const char *title;

    bool keys[UINT8_MAX];
    bool mouse[NUMBER_MOUSE_BUTTONS];
    Vector2 mpos;

    uint32_t width, height;

    HINSTANCE conn;
    HWND window;
} wfx;

int WINAPI wWinMain( HINSTANCE hInstance, HINSTANCE pPrevInstance, PWSTR pCmdLine, int nCmdShow ){
    wfx.conn = hInstance;
    ApplicationEntry( 0, 0 );

    return 0;
}

int64_t WINAPI WindowProcessor( HWND window, uint32_t msg, uint64_t wparam, int64_t lparam ){
    switch (msg){
    case WM_CLOSE:{
      wfx.running = false;
    }
    }
  
    return DefWindowProcW( window, msg, wparam, lparam );
};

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
	1280, 720,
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
    /*
    xcb_generic_event_t *event;
    WindowEvent *ret = malloc(sizeof(WindowEvent));
    ret->type = WET_Start;
    WindowEvent *on = ret;
    while ((event = xcb_poll_for_event(wfx.conn))){
        switch (event->response_type & ~0x80){
            case XCB_DESTROY_NOTIFY:{
                xcb_destroy_notify_event_t *e =
                    (xcb_destroy_notify_event_t *)event;

                if (e->window != wfx.window)
                    break;
                wfx.running = false; 
            } break;
            case XCB_CLIENT_MESSAGE:{
                xcb_client_message_event_t *e =
                    (xcb_client_message_event_t *)event;
                
                if (e->window != wfx.window)
                    break;

                if (e->data.data32[0] == wfx.deletewin)
                    wfx.running = false;
            }; break;
            case XCB_KEY_PRESS:{
                xcb_key_press_event_t e = *(xcb_key_press_event_t *)event;
                    
                xcb_keysym_t ks;
                if (e.detail == 0x32)
                    break;
                    
                ks = xcb_key_symbols_get_keysym(wfx.symbols, e.detail, 0);
                    
                ret->next = malloc(sizeof(WindowEvent));
                on = ret->next;

                *on = (WindowEvent){
                    WET_Key,
                    {.key = (struct WE_Key){
                        ks,
                        true, false, false
                    }},
                    0
                };

                if (ks > 0 && ks < UCHAR_MAX)
                    wfx.keys[ks] = true;
                
            } break;
            case XCB_KEY_RELEASE:{
                xcb_key_release_event_t e = *(xcb_key_release_event_t *)event;
                    
                xcb_keysym_t ks;
                if (e.detail == 0x32)
                    break;

                ks = xcb_key_symbols_get_keysym(wfx.symbols, e.detail, 0);
                    
                ret->next = malloc(sizeof(WindowEvent));
                on = ret->next;

                *on = (WindowEvent){
                    WET_Key,
                    {.key = (struct WE_Key){
                        ks,
                        false, false, false
                    }},
                    0
                };

                if (ks > 0 && ks < UCHAR_MAX)
                    wfx.keys[ks] = false;
            } break;
            case XCB_BUTTON_PRESS:{
                xcb_button_press_event_t e = *(xcb_button_press_event_t *)event;
                xcb_button_t button = e.detail;
                    
                ret->next = malloc(sizeof(WindowEvent));
                on = ret->next;


                uint32_t buttontype;
                switch (button){
                    case 1:{buttontype = MB_Left;} break;
                    case 2:{buttontype = MB_Middle;} break;
                    case 3:{buttontype = MB_Right;} break;
                }

                    
                *on = (WindowEvent){
                    WET_MouseClk,
                    {.mc = (struct WE_MouseClk){
                        buttontype, true
                    }},
                    0
                };
            } break;
            case XCB_BUTTON_RELEASE:{
                xcb_button_release_event_t e = *(xcb_button_release_event_t *)event;
                xcb_button_t button = e.detail;
                    
                ret->next = malloc(sizeof(WindowEvent));
                on = ret->next;

                uint32_t buttontype;
                switch (button){
                    case 1:{buttontype = MB_Left;} break;
                    case 2:{buttontype = MB_Middle;} break;
                    case 3:{buttontype = MB_Right;} break;
                }

                *on = (WindowEvent){
                    WET_MouseClk,
                    {.mc = (struct WE_MouseClk){
                        buttontype, false
                    }},
                    0
                };
            } break;
            case XCB_MOTION_NOTIFY:{
                xcb_motion_notify_event_t e = *(xcb_motion_notify_event_t*)event;
                if (e.event != wfx.window) break;

                ret->next = malloc(sizeof(WindowEvent));
                on = ret->next;

                wfx.mpos = (Vector2){
                    (float)e.event_x, (float)e.event_y,
                };

                *on = (WindowEvent){
                    WET_MouseMove,
                    {.mm = (struct WE_MouseMove){
                        (float)e.event_x,
                        (float)e.event_y,
                        (float)e.root_x,
                        (float)e.root_y
                    }},
                    0
                };
            } break;
            case XCB_CONFIGURE_NOTIFY:{
                xcb_configure_notify_event_t e = *(xcb_configure_notify_event_t*)event;
                if (e.event != wfx.window) break;

                ret->next = malloc(sizeof(WindowEvent));
                on = ret->next;

                *on = (WindowEvent){
                    WET_Geometry,
                    {.mm = (struct WE_MouseMove){
                        (float)e.x,
                        (float)e.y,
                        (float)e.width,
                        (float)e.height
                    }},
                    0
                };
                wfx.width = e.width;
                wfx.height = e.height;
            } break;
            case XCB_EXPOSE: {
                xcb_expose_event_t e = *(xcb_expose_event_t*)event;
                printf("WINDOW EXPOSE EVENT { %d, %d }\n", e.width, e.height);
                uint32_t vals[] = {wfx.width, wfx.height};
                xcb_configure_window( wfx.conn, wfx.window, XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, vals );
                wfx.width = e.width; wfx.height = e.height;
            } break;
            case 0: break;
            default: {
                printf("Unhandled Window Event: %d\n", (event->response_type & ~0x80));
            } break;
            }
        }
        on->next = malloc(sizeof(WindowEvent));
        on->next->type = WET_End;

        xcb_flush( wfx.conn );

        return ret;
    */
    return NULL;
}

/*
void ClearWindowEvents( WindowEvent *events ){
    if (events->type != WET_End){
        ClearWindowEvents( events->next );
    }
    free(events);
}
*/
