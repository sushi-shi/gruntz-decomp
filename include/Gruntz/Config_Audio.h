#ifndef GRUNTZ_CONFIG_AUDIO_H
#define GRUNTZ_CONFIG_AUDIO_H

#include <Gruntz/Resolution.h>
#include <Ints.h>

BOOL CALLBACK Config_AudioDlg(HWND, UINT, WPARAM, LPARAM);

void Audio_FillDialog(HWND hDlg);
void Audio_ReadDialog(HWND hDlg);
void Audio_RestoreSettings();
void Audio_UpdateSoundControls(HWND hDlg);
void Audio_UpdateVoiceControls(HWND hDlg);
void Audio_UpdateMusicControls(HWND hDlg);
void Audio_UpdateResControls(HWND hDlg);
void Audio_UpdateDifficultyControls(HWND hDlg);

void SetScrollBarPos(HWND hDlg, u32 id, i32 pos);
i32 GetScrollBarPos(HWND hDlg, u32 id);
void InitSlider(HWND hDlg, u32 id, i32 pos);
void UpdateSlider(HWND hDlg, HWND hSlider, i32 code, i32 pos);
void InitScrollBar(HWND hDlg, u32 id, i32 pos, i32 max);
void UpdateScrollBar(HWND hDlg, HWND hCtrl, i32 code, i32 pos);

#endif // GRUNTZ_CONFIG_AUDIO_H
