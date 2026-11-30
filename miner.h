/*
 * miner.h -- platformer miner integrated into normal Minesweeper.
 */

#ifndef MINER_H
#define MINER_H

#include <windows.h>

#define ID_TIMER_MINER 3

void MinerReset(void);
void MinerStop(void);
void MinerUpdate(HWND hwnd);
void MinerPaint(HDC hdc);
void MinerKeyDown(WPARAM vk);
void MinerKeyUp(WPARAM vk);
void MinerFocus(BOOL active);
void MinerShutdown(void);

#endif /* MINER_H */
