#if !defined(__ZUBWAYENGINE_H)
#define      __ZUBWAYENGINE_H

#include "base.h"
#include "wingfx.h"
#include "logic.h"

#if defined( __linux__ )
//    #define MainFunction int main()
//    #define InitWindow(...) InitWindowOS( __VA_ARGS__ )
#elif defined( __WIN32 )
//    #define MainFunction wWinMain( HINSTACE hinst, HINSTANCE phinst, PWSTR cmd, int cmdshow )
//    #define InitWindow(...) InitWindowOS( __VA_ARGS__, &hinst )
#endif

#endif
