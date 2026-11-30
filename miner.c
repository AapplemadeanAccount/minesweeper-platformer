/*
 * miner.c -- platformer miner integrated into normal Minesweeper.
 *
 * Covered squares are solid blocks.  Revealed squares are open space.
 * The miner moves and jumps with platformer physics, and S/Down digs the
 * covered square directly beneath it using the normal Minesweeper reveal
 * logic (flags, numbers, flood fill, mines, win/loss all still apply).
 */

#include <windows.h>
#include <stdio.h>
#include <string.h>

#include "miner.h"
#include "main.h"
#include "rtns.h"
#include "grafix.h"

extern HWND hwndMain;
extern INT  fStatus;
extern INT  xBoxMac;
extern INT  yBoxMac;
extern CHAR rgBlk[cBlkMax];

#define MW        12
#define MH        16
#define MGRAV     0.55f
#define MJUMP    -7.2f
#define MACCEL    0.55f
#define MMAXRUN   2.6f
#define MFRICTION 0.72f
#define MMAXFALL 12.0f

static float mX;
static float mY;
static float mVX;
static float mVY;
static BOOL  mOnGround;
static BOOL  mJumpHeld;
static int   mWallDir;
static BOOL  mDigRequested;
static BOOL  mKeys[256];
static BOOL  mDebug;
static int   mFacing = 1;
static HFONT mFont;

static float CellLeft(int col)
{
    return (float)(dxGridOff + (col - 1) * dxBlk);
}

static float CellTop(int row)
{
    return (float)(dyGridOff + (row - 1) * dyBlk);
}

static float CellRight(int col)
{
    return CellLeft(col) + (float)dxBlk;
}

static float CellBottom(int row)
{
    return CellTop(row) + (float)dyBlk;
}

static int ColAt(float x)
{
    return 1 + (int)((x - (float)dxGridOff) / (float)dxBlk);
}

static int RowAt(float y)
{
    return 1 + (int)((y - (float)dyGridOff) / (float)dyBlk);
}

static BOOL CellSolid(int col, int row)
{
    if (col < 1 || col > xBoxMac || row < 1 || row > yBoxMac)
        return FALSE;

    /* Covered squares are solid platforms; revealed squares are open. */
    return !fVISIT(col, row);
}

static BOOL CellOverlapsMiner(int col, int row)
{
    return (mX < CellRight(col)) && (mX + MW > CellLeft(col)) &&
           (mY < CellBottom(row)) && (mY + MH > CellTop(row));
}

static BOOL CanDigHere(int *pCol, int *pRow)
{
    int col;
    int row;

    col = ColAt(mX + (MW * 0.5f));
    row = RowAt(mY + MH);

    if (pCol != NULL)
        *pCol = col;
    if (pRow != NULL)
        *pRow = row;

    if (!fInRange(col, row))
        return FALSE;
    if (fVISIT(col, row) || fGUESSBOMB(col, row))
        return FALSE;
    return TRUE;
}

static void FillRectColor(HDC hdc, int x, int y, int w, int h, COLORREF color)
{
    HBRUSH brush;
    RECT r;

    brush = CreateSolidBrush(color);
    r.left = x;
    r.top = y;
    r.right = x + w;
    r.bottom = y + h;
    FillRect(hdc, &r, brush);
    DeleteObject(brush);
}

static void DrawEllipseColor(HDC hdc, int x, int y, int w, int h,
                             COLORREF fill, COLORREF line)
{
    HBRUSH brush;
    HPEN pen;
    HGDIOBJ oldBrush;
    HGDIOBJ oldPen;

    brush = CreateSolidBrush(fill);
    pen = CreatePen(PS_SOLID, 1, line);
    oldBrush = SelectObject(hdc, brush);
    oldPen = SelectObject(hdc, pen);
    Ellipse(hdc, x, y, x + w, y + h);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

static void ResolveHorizontal(void)
{
    int col;
    int row;
    int c0;
    int c1;
    int r0;
    int r1;

    mX += mVX;

    if (mX < (float)dxGridOff)
    {
        mX = (float)dxGridOff;
        mVX = 0.0f;
    }
    if (mX + MW > (float)(dxGridOff + xBoxMac * dxBlk))
    {
        mX = (float)(dxGridOff + xBoxMac * dxBlk - MW);
        mVX = 0.0f;
    }

    if (mVX == 0.0f)
        return;

    c0 = ColAt(mX);
    c1 = ColAt(mX + MW - 1);
    r0 = RowAt(mY);
    r1 = RowAt(mY + MH - 1);

    if (c0 < 1) c0 = 1;
    if (c1 > xBoxMac) c1 = xBoxMac;
    if (r0 < 1) r0 = 1;
    if (r1 > yBoxMac) r1 = yBoxMac;
    if (r1 < 1 || c1 < 1 || c0 > xBoxMac)
        return;

    for (row = r0; row <= r1; row++)
    {
        for (col = c0; col <= c1; col++)
        {
            if (CellSolid(col, row) && CellOverlapsMiner(col, row))
            {
                if (mVX > 0.0f)
                    mX = CellLeft(col) - MW;
                else
                    mX = CellRight(col);

                if (!mOnGround)
                    mWallDir = (mVX > 0.0f) ? 1 : -1;

                mVX = 0.0f;

                if (mX < (float)dxGridOff)
                    mX = (float)dxGridOff;
                if (mX + MW > (float)(dxGridOff + xBoxMac * dxBlk))
                    mX = (float)(dxGridOff + xBoxMac * dxBlk - MW);
                return;
            }
        }
    }
}

static void ResolveVertical(void)
{
    float prevY;
    float boardBottom;
    float prevFeet;
    float newFeet;
    float bestTop;
    float bestBottom;
    int col;
    int row;
    int c0;
    int c1;
    int r0;
    int r1;

    prevY = mY;
    mVY += MGRAV;
    if (mVY > MMAXFALL)
        mVY = MMAXFALL;
    mY += mVY;
    mOnGround = FALSE;

    boardBottom = (float)(dyGridOff + yBoxMac * dyBlk);
    if (mY + MH > boardBottom)
    {
        mY = boardBottom - MH;
        mVY = 0.0f;
        mOnGround = TRUE;
    }

    c0 = ColAt(mX);
    c1 = ColAt(mX + MW - 1);
    if (c0 < 1) c0 = 1;
    if (c1 > xBoxMac) c1 = xBoxMac;
    if (c1 < 1 || c0 > xBoxMac)
        return;

    if (mVY >= 0.0f)
    {
        prevFeet = prevY + MH;
        newFeet = mY + MH;

        r0 = RowAt(prevFeet);
        r1 = RowAt(newFeet);
        if (r0 < 1) r0 = 1;
        if (r1 > yBoxMac) r1 = yBoxMac;

        bestTop = 1000000.0f;

        for (row = r0; row <= r1; row++)
        {
            for (col = c0; col <= c1; col++)
            {
                float top;

                if (!CellSolid(col, row))
                    continue;
                if (!(mX + MW > CellLeft(col) && mX < CellRight(col)))
                    continue;

                top = CellTop(row);
                if (top >= (prevFeet - 0.5f) && top <= (newFeet + 0.5f))
                {
                    if (top < bestTop)
                        bestTop = top;
                }
            }
        }

        if (bestTop < 1000000.0f)
        {
            mY = bestTop - MH;
            mVY = 0.0f;
            mOnGround = TRUE;
            return;
        }
    }
    else
    {
        r0 = RowAt(mY);
        r1 = RowAt(prevY + MH - 1);
        if (r0 < 1) r0 = 1;
        if (r1 > yBoxMac) r1 = yBoxMac;

        bestBottom = -1000000.0f;

        for (row = r0; row <= r1; row++)
        {
            for (col = c0; col <= c1; col++)
            {
                float bottom;

                if (!CellSolid(col, row))
                    continue;
                if (!(mX + MW > CellLeft(col) && mX < CellRight(col)))
                    continue;

                bottom = CellBottom(row);
                if (bottom >= (mY - 0.5f) && bottom <= (prevY + 0.5f))
                {
                    if (bottom > bestBottom)
                        bestBottom = bottom;
                }
            }
        }

        if (bestBottom > -1000000.0f)
        {
            mY = bestBottom;
            mVY = 0.0f;
            return;
        }
    }
}

void MinerReset(void)
{
    mX = (float)(dxGridOff + 2);
    mY = (float)(dyGridOff - MH - 2);
    mVX = 0.0f;
    mVY = 0.0f;
    mOnGround = FALSE;
    mJumpHeld = FALSE;
    mDigRequested = FALSE;
    mFacing = 1;
    memset(mKeys, 0, sizeof(mKeys));

    if (hwndMain != NULL)
        SetTimer(hwndMain, ID_TIMER_MINER, 30, NULL);
}

void MinerStop(void)
{
    if (hwndMain != NULL)
        KillTimer(hwndMain, ID_TIMER_MINER);
}

void MinerUpdate(HWND hwnd)
{
    BOOL left;
    BOOL right;
    BOOL jump;
    int wallDir;
    int col;
    int row;

    (void)hwnd;

    if (!fStatusPlay || fStatusPause)
        return;

    wallDir = mWallDir;
    mWallDir = 0;

    left = (mKeys[VK_LEFT] || mKeys['A']) ? TRUE : FALSE;
    right = (mKeys[VK_RIGHT] || mKeys['D']) ? TRUE : FALSE;
    jump = (mKeys[VK_SPACE] || mKeys[VK_UP] || mKeys['W']) ? TRUE : FALSE;

    if (jump)
    {
        if (!mJumpHeld)
        {
            if (mOnGround)
            {
                mVY = MJUMP;
                mOnGround = FALSE;
            }
            else if (wallDir != 0)
            {
                mVY = MJUMP * 0.95f;
                mVX = (float)(-wallDir) * 3.2f;
                mFacing = -wallDir;
            }
            mJumpHeld = TRUE;
        }
    }
    else
    {
        mJumpHeld = FALSE;
    }

    if (left && !right)
    {
        mVX -= MACCEL;
        mFacing = -1;
    }
    else if (right && !left)
    {
        mVX += MACCEL;
        mFacing = 1;
    }
    else
    {
        mVX *= MFRICTION;
    }

    if (mVX > MMAXRUN)
        mVX = MMAXRUN;
    if (mVX < -MMAXRUN)
        mVX = -MMAXRUN;
    if (mVX > -0.05f && mVX < 0.05f)
        mVX = 0.0f;

    ResolveHorizontal();
    ResolveVertical();

    if (mDigRequested)
    {
        mDigRequested = FALSE;
        if (mOnGround && CanDigHere(&col, &row))
            DigSquare(col, row);
    }

    /* Hard safety boundaries: never let the miner leave the playfield. */
    if (mX < (float)dxGridOff)
    {
        mX = (float)dxGridOff;
        mVX = 0.0f;
    }
    if (mX + MW > (float)(dxGridOff + xBoxMac * dxBlk))
    {
        mX = (float)(dxGridOff + xBoxMac * dxBlk - MW);
        mVX = 0.0f;
    }
    if (mY + MH > (float)(dyGridOff + yBoxMac * dyBlk))
    {
        mY = (float)(dyGridOff + yBoxMac * dyBlk - MH);
        mVY = 0.0f;
        mOnGround = TRUE;
    }
    if (mY < (float)(-MH * 2))
        MinerReset();

    if (!fStatusPlay)
        MinerStop();
}

void MinerPaint(HDC hdc)
{
    int x;
    int y;
    int col;
    int row;
    char buf[128];
    RECT floorRect;
    HBRUSH floorBrush;

    if (!fStatusPlay && !fStatusPause)
        return;

    /* Visible floor at the bottom of the minefield. */
    floorRect.left = dxGridOff;
    floorRect.right = dxGridOff + xBoxMac * dxBlk;
    floorRect.top = dyGridOff + yBoxMac * dyBlk;
    floorRect.bottom = floorRect.top + 3;
    floorBrush = CreateSolidBrush(RGB(90, 60, 35));
    FillRect(hdc, &floorRect, floorBrush);
    DeleteObject(floorBrush);
    floorRect.top = floorRect.bottom;
    floorRect.bottom = floorRect.top + 1;
    floorBrush = CreateSolidBrush(RGB(50, 150, 65));
    FillRect(hdc, &floorRect, floorBrush);
    DeleteObject(floorBrush);

    x = (int)mX;
    y = (int)mY;

    if (mOnGround)
        DrawEllipseColor(hdc, x + 1, y + MH - 3, MW - 2, 4,
                         RGB(120, 120, 120), RGB(120, 120, 120));

    /* legs */
    FillRectColor(hdc, x + 2, y + 11, 3, 5, RGB(40, 40, 60));
    FillRectColor(hdc, x + 7, y + 11, 3, 5, RGB(40, 40, 60));

    /* body */
    FillRectColor(hdc, x + 2, y + 6, 8, 7, RGB(40, 90, 210));
    FillRectColor(hdc, x + 2, y + 6, 8, 2, RGB(80, 140, 255));

    /* head + helmet */
    DrawEllipseColor(hdc, x + 1, y + 1, 10, 9,
                     RGB(255, 210, 160), RGB(150, 100, 60));
    FillRectColor(hdc, x + 1, y, 10, 3, RGB(255, 205, 40));
    FillRectColor(hdc, x + 8, y + 1, 4, 1, RGB(255, 205, 40));

    /* eyes */
    if (mFacing > 0)
    {
        FillRectColor(hdc, x + 6, y + 5, 2, 2, RGB(20, 20, 30));
        FillRectColor(hdc, x + 3, y + 5, 1, 1, RGB(20, 20, 30));
    }
    else
    {
        FillRectColor(hdc, x + 3, y + 5, 2, 2, RGB(20, 20, 30));
        FillRectColor(hdc, x + 7, y + 5, 1, 1, RGB(20, 20, 30));
    }

    /* pickaxe */
    FillRectColor(hdc, x + 9, y + 5, 4, 1, RGB(120, 80, 40));
    FillRectColor(hdc, x + 12, y + 3, 3, 2, RGB(160, 160, 170));

    if (mOnGround && CanDigHere(&col, &row))
    {
        int cx = (int)(CellLeft(col) + dxBlk / 2);
        int cy = (int)CellTop(row) - 5;
        FillRectColor(hdc, cx - 1, cy, 2, 4, RGB(255, 230, 60));
        FillRectColor(hdc, cx - 3, cy + 2, 6, 2, RGB(255, 230, 60));
        FillRectColor(hdc, cx - 2, cy + 4, 4, 1, RGB(255, 230, 60));
    }

    if (mFont == NULL)
        mFont = CreateFontA(-9, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                            ANSI_CHARSET, OUT_DEFAULT_PRECIS,
                            CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                            DEFAULT_PITCH | FF_SWISS, "Segoe UI");

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(30, 30, 30));
    SelectObject(hdc, mFont);

    if (mDebug)
    {
        sprintf(buf, "x%.0f y%.0f v%.1f g%d", mX, mY, mVY, mOnGround);
        TextOutA(hdc, dxGridOff, dyGridOff + yBoxMac * dyBlk + 1,
                 buf, (int)strlen(buf));
    }
}

void MinerKeyDown(WPARAM vk)
{
    if (vk == VK_F9)
    {
        mDebug = !mDebug;
        return;
    }

    if (!fStatusPlay)
        return;

    if (vk == 'R')
    {
        MinerReset();
        return;
    }

    if (vk == VK_LEFT || vk == VK_RIGHT || vk == VK_UP || vk == VK_DOWN ||
        vk == VK_SPACE || vk == 'A' || vk == 'D' || vk == 'W' || vk == 'S')
    {
        mKeys[vk & 0xFF] = TRUE;

        if (vk == VK_DOWN || vk == 'S')
            mDigRequested = TRUE;
    }
}

void MinerKeyUp(WPARAM vk)
{
    mKeys[vk & 0xFF] = FALSE;
}

void MinerFocus(BOOL active)
{
    if (!active)
    {
        memset(mKeys, 0, sizeof(mKeys));
        mJumpHeld = FALSE;
        mDigRequested = FALSE;
    }
}

void MinerShutdown(void)
{
    MinerStop();

    if (mFont != NULL)
    {
        DeleteObject(mFont);
        mFont = NULL;
    }
}
