/*
 * port1632.h  --  minimal Win32 compatibility shim
 *
 * The original Windows Entertainment Pack sources were written for the
 * Microsoft "port1632" 16-bit to 32-bit conversion layer.  That private
 * header is not part of the public source release, so this file provides
 * the small set of macros Minesweeper actually uses.
 */

#ifndef PORT1632_H
#define PORT1632_H

#include <windows.h>
#include <windowsx.h>

#ifndef FAR
#define FAR
#endif

#ifndef NEAR
#define NEAR
#endif

#ifndef PASCAL
#define PASCAL
#endif

/* WinMain prototype: the source writes MMain(args...) with no types and
   comments out the opening brace, because this macro supplies it. */
#define MMain(hInstance, hPrevInstance, lpCmdLine, nCmdShow) int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {

/* Win16 MoveTo() became MoveToEx() in Win32. */
#define MMoveTo(hdc, x, y) MoveToEx((hdc), (x), (y), NULL)

#endif /* PORT1632_H */
