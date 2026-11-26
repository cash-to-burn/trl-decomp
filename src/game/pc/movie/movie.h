#ifndef GAME_PC_MOVIE_MOVIE_H
#define GAME_PC_MOVIE_MOVIE_H

#include <cstdint>

namespace cdc {
class FileSystem;
}

// 0x00416050 (PDB: 0x004154f0 / ?MOVIE_StartPlay@@YAHPBD@Z)
int MOVIE_StartPlay(const char* name);

// 0x004161b0 (PDB: 0x00415650 / ?MOVIE_NextFrame@@YAHXZ)
int MOVIE_NextFrame();

// 0x004162c0 (PDB: 0x00415760 / ?MOVIE_DisplayFrame@@YAXMM@Z)
void MOVIE_DisplayFrame(float brightness, float z);

// 0x004163f0 (PDB: 0x00415890 / ?MOVIE_StopPlay@@YAXXZ)
void MOVIE_StopPlay();

// 0x00416470 (PDB: 0x00415910 / ?MOVIE_Play@@YAHPBD@Z)
int MOVIE_Play(const char* name);

// PDB: 0x004702f0 (ICF no-op ret)
void MOVIE_Close();

// PDB: 0x004702f0 (ICF no-op ret)
void MOVIE_SetFileSystem(cdc::FileSystem* fs);

// PDB: 0x005e6180 (ICF returns true / 1)
bool MOVIE_Loaded();

// PDB: 0x005e6180 (ICF returns true / 1)
bool MOVIE_Open(const char* name);

#endif // GAME_PC_MOVIE_MOVIE_H
