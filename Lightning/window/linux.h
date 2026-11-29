#include <xcb/xcb.h>
#include <xcb/xproto.h>
#include <xcb/xcb_icccm.h>
#include <xcb/xcb_keysyms.h>
#define XK_MISCELLANY
#include <X11/keysym.h>

#include <vulkan/vulkan_xcb.h>
#define SURFACE_PLATFORM_VK_EXTENSION VK_KHR_XCB_SURFACE_EXTENSION_NAME

static struct WingFX_instance{
    bool running;
    const char *title;

    bool keys[UINT8_MAX];
    bool mouse[NUMBER_MOUSE_BUTTONS];
    Vector2 mpos;

    uint32_t width, height;

    xcb_window_t  window;
    xcb_atom_t deletewin, protocols;
    xcb_connection_t *conn;
    xcb_screen_t *screen;
    xcb_key_symbols_t* symbols;

} wfx;

Return_t InitGraphics( );
void InitWindow( uint32_t width, uint32_t height, const char *title, enum WindowCreationFlags flag ){
    wfx.title = title;
    wfx.mpos = (Vector2){0, 0};
    wfx.width = width;
    wfx.height = height;

    wfx.conn = xcb_connect(NULL, NULL);
    if (xcb_connection_has_error(wfx.conn)){
        ExitOnError("Couldn't establish XCB connection");
    }
    wfx.screen = xcb_setup_roots_iterator( xcb_get_setup(wfx.conn) ).data;

    wfx.window = xcb_generate_id(wfx.conn);

    uint32_t windowMask = XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK;
    uint32_t windowMaskValues[] = {
        wfx.screen->black_pixel,
        (
            XCB_EVENT_MASK_EXPOSURE |
            XCB_EVENT_MASK_KEY_PRESS |
            XCB_EVENT_MASK_KEY_RELEASE |
            XCB_EVENT_MASK_POINTER_MOTION |
            XCB_EVENT_MASK_BUTTON_PRESS |
            XCB_EVENT_MASK_BUTTON_RELEASE |
            XCB_EVENT_MASK_STRUCTURE_NOTIFY
        )
    };

    xcb_create_window(
        wfx.conn,
        XCB_COPY_FROM_PARENT,
        wfx.window,
        wfx.screen->root,
        400, 200,
        width, height,
        0,
        XCB_WINDOW_CLASS_INPUT_OUTPUT,
        wfx.screen->root_visual,
        windowMask, windowMaskValues
    );

    if (!(flag & WCF_Resizable)){
        printf("WINDOW NOT RESIZABLE\n");
        xcb_size_hints_t hints;
        xcb_icccm_size_hints_set_min_size(&hints, width, height);
        xcb_icccm_size_hints_set_max_size(&hints, width, height);
        xcb_icccm_size_hints_set_size(&hints, 1, width, height);

        xcb_icccm_set_wm_size_hints(wfx.conn, wfx.window, XCB_ATOM_WM_NORMAL_HINTS, &hints);
    }else{
        printf("WINDOW RESIZABLE\n");
    }

    xcb_intern_atom_reply_t *deletereply = xcb_intern_atom_reply(
        wfx.conn,
        xcb_intern_atom(wfx.conn, 0, strlen("WM_DELETE_WINDOW"), "WM_DELETE_WINDOW"),
        NULL
    );
    xcb_intern_atom_reply_t *protocolsreply = xcb_intern_atom_reply(
        wfx.conn,
        xcb_intern_atom(wfx.conn, 0, strlen("WM_PROTOCOLS"), "WM_PROTOCOLS"),
        NULL
    );
    wfx.deletewin = deletereply->atom;
    wfx.protocols = protocolsreply->atom;

    xcb_change_property(
        wfx.conn, XCB_PROP_MODE_REPLACE, wfx.window,
        wfx.protocols, 4, 32, 1, &wfx.deletewin
    );
    free(deletereply);
    free(protocolsreply);

    xcb_map_window( wfx.conn, wfx.window );
    xcb_flush( wfx.conn );

    xcb_change_property(
        wfx.conn,
        XCB_PROP_MODE_REPLACE,
        wfx.window,
        XCB_ATOM_WM_NAME,
        XCB_ATOM_STRING,
        8,
        strlen(title),
        title
    );
    xcb_flush( wfx.conn );

    wfx.symbols = xcb_key_symbols_alloc(wfx.conn);

    wfx.running = true;

    uint32_t vals[] = {wfx.width, wfx.height};
    xcb_configure_window( wfx.conn, wfx.window, XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, vals );

    ExitOnError(InitGraphics( ));
}

void *GetWindowSystem( void ){
    return wfx.conn;
}

void TerminateGraphics( );
void TerminateApp( ){
    xcb_key_symbols_free(wfx.symbols);
    xcb_destroy_window( wfx.conn, wfx.window );
    xcb_flush( wfx.conn );

    exit(0);
}

nodisc bool AppRunning( ){
    return wfx.running;
}

nodisc WindowEvent *GetWindowEvents( void ){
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
}
void ClearWindowEvents( WindowEvent *events ){
    if (events->type != WET_End){
        ClearWindowEvents( events->next );
    }
    free(events);
}

bool window_key_down(char c){
    if (0 < c && c < UCHAR_MAX)
        return wfx.keys[(uint32_t)c];
    return false;
}

Vector2 window_centre( void ){
    return (Vector2){wfx.width, wfx.height};
}
Vector2 WindowDimensions( void ){
    return (Vector2){wfx.width, wfx.height};
}
Vector2 WindowGetNormPos(){
    float x = wfx.mpos.x / (float)wfx.width;
    float y = wfx.mpos.y / (float)wfx.height;
    x -= 0.5;
    y -= 0.5;

    return (Vector2){ x, y };
}