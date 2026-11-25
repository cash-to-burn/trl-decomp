#ifndef GAME_PC_MOVIE_MOVIE_H
#define GAME_PC_MOVIE_MOVIE_H

#include <cstdint>

namespace cdc {
class FileSystem;
}

uint32_t BinkFormatFromD3DFORMAT(uint32_t d3dFormat);      // PDB: 0x004153d0
bool MOVIE_GetMoviePath(const char* name, char* outPath, int outSize); // PDB: 0x00415440
bool MOVIE_StartPlay(const char* name);                    // PDB: 0x004154f0
bool MOVIE_NextFrame();                                    // PDB: 0x00415650
void MOVIE_DisplayFrame();                                 // PDB: 0x00415760
void MOVIE_StopPlay();                                     // PDB: 0x00415890
int MOVIE_Play(const char* name);                          // PDB: 0x00415910
void MOVIE_Close();                                        // PDB: 0x004702f0
void MOVIE_SetFileSystem(cdc::FileSystem* fs);             // PDB: 0x004702f0
bool MOVIE_Loaded();                                       // PDB: 0x005e6180
bool MOVIE_Open(const char* name);                         // PDB: 0x005e6180

#endif // GAME_PC_MOVIE_MOVIE_H
