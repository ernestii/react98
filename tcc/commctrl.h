/* TinyCC 0.9.27 comes without commctrl.h.  This is the part of it that react98.h uses.
   MIT, see LICENSE. */
#ifndef _COMMCTRL_H
#define _COMMCTRL_H
#include <windows.h>

WINBASEAPI void WINAPI InitCommonControls(void);

#define PROGRESS_CLASS "msctls_progress32"
#define PBM_SETRANGE (WM_USER + 1)
#define PBM_SETPOS   (WM_USER + 2)

#define TRACKBAR_CLASS "msctls_trackbar32"
#define TBS_NOTICKS  0x0010
#define TBM_GETPOS   (WM_USER)
#define TBM_SETPOS   (WM_USER + 5)
#define TBM_SETRANGE (WM_USER + 6)
#endif
