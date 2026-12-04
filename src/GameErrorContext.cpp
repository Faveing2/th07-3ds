#include "GameErrorContext.hpp"

#include <SDL2/SDL_messagebox.h>
#include <3ds.h>

#include <cstdarg>
#include <cstdio>
#include <cstring>

GameErrorContext g_GameErrorContext;

const char *GameErrorContext::Log(const char *fmt, ...)
{
    SDL_Log(fmt);
    // char tmp[8192];
    // size_t tmpSize;
    // va_list args;

    // va_start(args, fmt);
    // vsprintf(tmp, fmt, args);
    // tmpSize = strlen(tmp);
    // if (this->m_BufferEnd + tmpSize < this->m_Buffer + 0x1fff)
    // {
    //     strcpy(this->m_BufferEnd, tmp);

    //     this->m_BufferEnd += tmpSize;
    //     *this->m_BufferEnd = '\0';
    // }
    // va_end(args);
    return fmt;
}

const char *GameErrorContext::Fatal(const char *fmt, ...)
{
    SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION, fmt);
    errorConf err;
    
    errorInit(&err, ERROR_TEXT, CFG_LANGUAGE_EN);
    
    // Doesn't actually support printf stuff %s, however it'll still work for now
    errorText(&err, fmt);
    
    errorDisp(&err);
    // char tmp[512];
    // size_t tmpSize;
    // va_list args;

    // va_start(args, fmt);
    // vsprintf(tmp, fmt, args);
    // tmpSize = strlen(tmp);
    // if (this->m_BufferEnd + tmpSize < this->m_Buffer + 0x1fff)
    // {
    //     strcpy(this->m_BufferEnd, tmp);
    //     this->m_BufferEnd += tmpSize;
    //     *this->m_BufferEnd = '\0';
    // }
    // va_end(args);
    // this->m_ShowMessageBox = true;
    return fmt;
}
