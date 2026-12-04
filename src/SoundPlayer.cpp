#include "SoundPlayer.hpp"

#include <cstdio>

#include "FileSystem.hpp"
#include "GameErrorContext.hpp"
#include "Supervisor.hpp"
#include "dxutil.hpp"
#include "utils.hpp"

// #define MINIAUDIO_IMPLEMENTATION
// #include "miniaudio.h"

SoundBufferIdxVolume SOUND_BUFFER_IDX_VOL[38] = {
    {0, -2000, 0},   {0, -2500, 0},   {1, -1200, 5},   {1, -1500, 5},   {2, -1000, 100},
    {3, -400, 100},  {4, -400, 100},  {5, -1500, 50},  {6, -1700, 50},  {7, -1900, 50},
    {8, -1000, 100}, {9, -1000, 100}, {10, -1700, 10}, {11, -1200, 10}, {12, -900, 100},
    {5, -1500, 50},  {13, -900, 50},  {14, -900, 50},  {15, -900, 100}, {16, -200, 100},
    {17, -1400, 0},  {18, -1300, 0},  {5, -100, 20},   {6, -1800, 20},  {7, -1800, 20},
    {19, -800, 50},  {20, -1000, 50}, {21, -1300, 50}, {22, -300, 140}, {23, -900, 100},
    {24, -900, 20},  {25, -500, 90},  {26, -300, 100}, {27, -300, 100}, {24, -300, 20},
    {19, 0, 50},     {28, -300, 100}, {29, -300, 100}};

const char *g_SFXList[30] = {
    "data/wav/se_plst00.wav",   "data/wav/se_enep00.wav",   "data/wav/se_pldead00.wav",
    "data/wav/se_power0.wav",   "data/wav/se_power1.wav",   "data/wav/se_tan00.wav",
    "data/wav/se_tan01.wav",    "data/wav/se_tan02.wav",    "data/wav/se_ok00.wav",
    "data/wav/se_cancel00.wav", "data/wav/se_select00.wav", "data/wav/se_gun00.wav",
    "data/wav/se_cat00.wav",    "data/wav/se_lazer00.wav",  "data/wav/se_lazer01.wav",
    "data/wav/se_enep01.wav",   "data/wav/se_nep00.wav",    "data/wav/se_damage00.wav",
    "data/wav/se_item00.wav",   "data/wav/se_kira00.wav",   "data/wav/se_kira01.wav",
    "data/wav/se_kira02.wav",   "data/wav/se_extend.wav",   "data/wav/se_timeout.wav",
    "data/wav/se_graze.wav",    "data/wav/se_powerup.wav",  "data/wav/se_border.wav",
    "data/wav/se_bonus.wav",    "data/wav/se_bonus2.wav",   "data/wav/se_pause.wav",
};

SoundPlayer g_SoundPlayer;

// static ma_result ThBgmDataSource_read(ma_data_source *pDataSource, void *pFramesOut,
//                                       ma_uint64 frameCount, ma_uint64 *pFramesRead)
// {
//     ThBgmDataSource *pBgm = (ThBgmDataSource *)pDataSource;
//     if (!pBgm || !pFramesRead)
//     {
//         return MA_INVALID_ARGS;
//     }

//     ma_uint32 frameSize = ma_get_bytes_per_frame(pBgm->format, pBgm->channels);
//     ma_uint64 totalFramesRead = 0;
//     u8 *pByteOut = (u8 *)pFramesOut;

//     while (totalFramesRead < frameCount)
//     {
//         ma_uint64 framesRemainingToRead = frameCount - totalFramesRead;
//         ma_uint64 bytesRemainingToRead = framesRemainingToRead * frameSize;

//         if (pBgm->segmentBytesRemaining == 0)
//         {
//             if (pBgm->isMemory)
//             {
//                 pBgm->currentOffset = pBgm->pFmt->introLength;
//             }
//             else
//             {
//                 if (pBgm->file)
//                 {
//                     fseek(pBgm->file,
//                           g_SoundPlayer.bgmSeekOffset + pBgm->pFmt->startOffset +
//                               pBgm->pFmt->introLength,
//                           SEEK_SET);
//                     pBgm->currentOffset = pBgm->pFmt->introLength;
//                 }
//             }
//             pBgm->segmentBytesRemaining = pBgm->pFmt->totalLength - pBgm->pFmt->introLength;
//         }

//         ma_uint64 bytesToReadThisStep = bytesRemainingToRead;
//         if (bytesToReadThisStep > pBgm->segmentBytesRemaining)
//         {
//             bytesToReadThisStep = pBgm->segmentBytesRemaining;
//         }

//         ma_uint64 framesToReadThisStep = bytesToReadThisStep / frameSize;
//         if (framesToReadThisStep == 0)
//         {
//             break;
//         }

//         bytesToReadThisStep = framesToReadThisStep * frameSize;
//         size_t bytesActuallyRead = 0;

//         if (pBgm->isMemory)
//         {
//             if (pBgm->pData)
//             {
//                 if (pBgm->currentOffset + bytesToReadThisStep > pBgm->dataSize)
//                 {
//                     bytesToReadThisStep = pBgm->dataSize - pBgm->currentOffset;
//                     framesToReadThisStep = bytesToReadThisStep / frameSize;
//                     bytesToReadThisStep = framesToReadThisStep * frameSize;
//                 }
//                 if (bytesToReadThisStep > 0)
//                 {
//                     memcpy(pByteOut + (totalFramesRead * frameSize),
//                            pBgm->pData + pBgm->currentOffset, (size_t)bytesToReadThisStep);
//                     pBgm->currentOffset += (u32)bytesToReadThisStep;
//                     bytesActuallyRead = (size_t)bytesToReadThisStep;
//                 }
//             }
//         }
//         else
//         {
//             if (pBgm->file)
//             {
//                 bytesActuallyRead = fread(pByteOut + (totalFramesRead * frameSize), 1,
//                                           (size_t)bytesToReadThisStep, pBgm->file);
//                 pBgm->currentOffset += (u32)bytesActuallyRead;
//             }
//         }

//         if (bytesActuallyRead == 0)
//         {
//             break;
//         }

//         ma_uint64 framesActuallyRead = bytesActuallyRead / frameSize;
//         totalFramesRead += framesActuallyRead;
//         pBgm->segmentBytesRemaining -= (u32)(framesActuallyRead * frameSize);

//         if (framesActuallyRead < framesToReadThisStep)
//         {
//             break;
//         }
//     }

//     *pFramesRead = totalFramesRead;

//     if (totalFramesRead == 0 && frameCount > 0)
//     {
//         return MA_AT_END;
//     }

//     return MA_SUCCESS;
// }

// static ma_result ThBgmDataSource_seek(ma_data_source *pDataSource, ma_uint64 frameIndex)
// {
//     ThBgmDataSource *pBgm = (ThBgmDataSource *)pDataSource;
//     if (!pBgm)
//     {
//         return MA_INVALID_ARGS;
//     }

//     ma_uint32 frameSize = ma_get_bytes_per_frame(pBgm->format, pBgm->channels);
//     ma_uint64 targetByteOffset = frameIndex * frameSize;

//     if (targetByteOffset < (ma_uint64)pBgm->pFmt->totalLength)
//     {
//         pBgm->currentOffset = (u32)targetByteOffset;
//         if (!pBgm->isMemory && pBgm->file)
//         {
//             fseek(pBgm->file,
//                   g_SoundPlayer.bgmSeekOffset + pBgm->pFmt->startOffset + pBgm->currentOffset,
//                   SEEK_SET);
//         }
//         pBgm->segmentBytesRemaining = pBgm->pFmt->totalLength - pBgm->currentOffset;
//     }
//     else
//     {
//         ma_uint64 loopStart = pBgm->pFmt->introLength;
//         ma_uint64 loopEnd = pBgm->pFmt->totalLength;
//         ma_uint64 loopLen = loopEnd - loopStart;

//         if (loopLen == 0)
//         {
//             return MA_INVALID_ARGS;
//         }

//         ma_uint64 relativeOffset = targetByteOffset - loopEnd;
//         ma_uint64 finalByteOffset = loopStart + (relativeOffset % loopLen);

//         pBgm->currentOffset = (u32)finalByteOffset;
//         if (!pBgm->isMemory && pBgm->file)
//         {
//             fseek(pBgm->file,
//                   g_SoundPlayer.bgmSeekOffset + pBgm->pFmt->startOffset + pBgm->currentOffset,
//                   SEEK_SET);
//         }
//         pBgm->segmentBytesRemaining = (u32)(loopEnd - pBgm->currentOffset);
//     }

//     return MA_SUCCESS;
// }

// static ma_result ThBgmDataSource_get_format(ma_data_source *pDataSource, ma_format *pFormat,
//                                             ma_uint32 *pChannels, ma_uint32 *pSampleRate,
//                                             ma_channel *pChannelMap, size_t channelMapCap)
// {
//     ThBgmDataSource *pBgm = (ThBgmDataSource *)pDataSource;
//     if (!pBgm)
//     {
//         return MA_INVALID_ARGS;
//     }

//     if (pFormat)
//     {
//         *pFormat = pBgm->format;
//     }
//     if (pChannels)
//     {
//         *pChannels = pBgm->channels;
//     }
//     if (pSampleRate)
//     {
//         *pSampleRate = pBgm->sampleRate;
//     }

//     if (pChannelMap)
//     {
//         ma_channel_map_init_standard(ma_standard_channel_map_default, pChannelMap, channelMapCap,
//                                      pBgm->channels);
//     }

//     return MA_SUCCESS;
// }

// static ma_result ThBgmDataSource_get_cursor(ma_data_source *pDataSource, ma_uint64 *pCursor)
// {
//     ThBgmDataSource *pBgm = (ThBgmDataSource *)pDataSource;
//     if (!pBgm || !pCursor)
//     {
//         return MA_INVALID_ARGS;
//     }

//     ma_uint32 frameSize = ma_get_bytes_per_frame(pBgm->format, pBgm->channels);
//     if (pBgm->isMemory)
//     {
//         *pCursor = pBgm->currentOffset / frameSize;
//     }
//     else
//     {
//         if (pBgm->file)
//         {
//             long pos = ftell(pBgm->file);
//             long baseOffset = g_SoundPlayer.bgmSeekOffset + pBgm->pFmt->startOffset;
//             if (pos >= baseOffset)
//             {
//                 *pCursor = (pos - baseOffset) / frameSize;
//             }
//             else
//             {
//                 *pCursor = 0;
//             }
//         }
//         else
//         {
//             *pCursor = 0;
//         }
//     }
//     return MA_SUCCESS;
// }

// static ma_result ThBgmDataSource_get_length(ma_data_source *pDataSource, ma_uint64 *pLength)
// {
//     ThBgmDataSource *pBgm = (ThBgmDataSource *)pDataSource;
//     if (!pBgm || !pLength)
//     {
//         return MA_INVALID_ARGS;
//     }

//     ma_uint32 frameSize = ma_get_bytes_per_frame(pBgm->format, pBgm->channels);
//     *pLength = pBgm->pFmt->totalLength / frameSize;
//     return MA_SUCCESS;
// }

// static ma_data_source_vtable g_ThBgmDataSourceVtable = {ThBgmDataSource_read,
//                                                         ThBgmDataSource_seek,
//                                                         ThBgmDataSource_get_format,
//                                                         ThBgmDataSource_get_cursor,
//                                                         ThBgmDataSource_get_length,
//                                                         NULL,
//                                                         0};

// static void InitBgmData(ThBgmDataSource *pBgm, ThBgmFormat *pFmt)
// {
//     pBgm->pFmt = pFmt;
//     pBgm->currentOffset = 0;
//     pBgm->segmentBytesRemaining = pFmt->totalLength;
//     pBgm->channels = 2;
//     pBgm->sampleRate = 44100;
//     pBgm->format = ma_format_s16;
// }

// static bool ThBgmDataSource_init_file(ThBgmDataSource *pBgm, const char *path, ThBgmFormat *pFmt)
// {
//     memset(pBgm, 0, sizeof(*pBgm));
//     InitBgmData(pBgm, pFmt);
//     pBgm->isMemory = false;

//     pBgm->file = fopen(path, "rb");
//     if (!pBgm->file)
//     {
//         return false;
//     }

//     fseek(pBgm->file, g_SoundPlayer.bgmSeekOffset + pFmt->startOffset, SEEK_SET);

//     ma_data_source_config config = ma_data_source_config_init();
//     config.vtable = &g_ThBgmDataSourceVtable;
//     if (ma_data_source_init(&config, &pBgm->base) != MA_SUCCESS)
//     {
//         fclose(pBgm->file);
//         return false;
//     }
//     return true;
// }

// static bool ThBgmDataSource_init_memory(ThBgmDataSource *pBgm, const u8 *pData, u32 dataSize,
//                                         ThBgmFormat *pFmt)
// {
//     memset(pBgm, 0, sizeof(*pBgm));
//     InitBgmData(pBgm, pFmt);
//     pBgm->isMemory = true;
//     pBgm->pData = pData;
//     pBgm->dataSize = dataSize;

//     ma_data_source_config config = ma_data_source_config_init();
//     config.vtable = &g_ThBgmDataSourceVtable;
//     if (ma_data_source_init(&config, &pBgm->base) != MA_SUCCESS)
//     {
//         return false;
//     }
//     return true;
// }

SoundPlayer::SoundPlayer()
{
    memset(this, 0, sizeof(SoundPlayer));
}

ZunResult SoundPlayer::InitializeSound()
{
    return ZUN_SUCCESS;
}

ZunResult SoundPlayer::Release()
{
    return ZUN_SUCCESS;
}

i32 SoundPlayer::GetFmtIndexByName(const char *name)
{
    return 0;
}

ZunResult SoundPlayer::LoadSound(i32 idx, const char *path)
{
    return ZUN_SUCCESS;
}

ZunResult SoundPlayer::LoadFmt(const char *path)
{
    return ZUN_SUCCESS;
}

ZunResult SoundPlayer::StartBGM(const char *path)
{
    return ZUN_SUCCESS;
}

ZunResult SoundPlayer::ReopenBGM(const char *name)
{
    return ZUN_SUCCESS;
}

ZunResult SoundPlayer::PreloadBGM(i32 idx, const char *path)
{
    return ZUN_SUCCESS;
}

ZunResult SoundPlayer::LoadBGM(i32 idx)
{
    return ZUN_SUCCESS;
}

void SoundPlayer::StopBGM()
{
}

ZunResult SoundPlayer::InitSoundBuffers()
{
    return ZUN_SUCCESS;
}

void SoundPlayer::PlaySoundByIdx(i32 idx, u32 param_2)
{
}

i32 SoundPlayer::ProcessQueues()
{
    return 0;
}

void SoundPlayer::PushCommand(AudioOpcode opcode, i32 arg1, const char *arg2)
{
}
