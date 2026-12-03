#ifndef TAG_LOG_H_
#define TAG_LOG_H_

#include <stdio.h> // printf


enum AppLogCategory {
    LOG_CAT_DEFAULT = SDL_LOG_CATEGORY_CUSTOM,
    LOG_CAT_NETWORK,
    LOG_CAT_PHYSICS
};

// ESP-IDF style macros: injects the file's local `TAG` right into the log message
#define LOGV(tag, fmt, ...) SDL_LogVerbose(LOG_CAT_DEFAULT, "%s: " fmt, tag, ##__VA_ARGS__)
#define LOGD(tag, fmt, ...) SDL_LogDebug(LOG_CAT_DEFAULT,   "%s: " fmt, tag, ##__VA_ARGS__)
#define LOGI(tag, fmt, ...) SDL_LogInfo(LOG_CAT_DEFAULT,    "%s: " fmt, tag, ##__VA_ARGS__)
#define LOGW(tag, fmt, ...) SDL_LogWarn(LOG_CAT_DEFAULT,    "%s: " fmt, tag, ##__VA_ARGS__)
#define LOGE(tag, fmt, ...) SDL_LogError(LOG_CAT_DEFAULT,   "%s: " fmt, tag, ##__VA_ARGS__)



static const char *GetCategoryTag(int category) {
    switch (category) {
        case SDL_LOG_CATEGORY_APPLICATION: return "APP";
        case SDL_LOG_CATEGORY_ERROR:       return "SDL_ERR";
        case SDL_LOG_CATEGORY_SYSTEM:      return "SYS";
        case SDL_LOG_CATEGORY_AUDIO:       return "AUDIO";
        case SDL_LOG_CATEGORY_VIDEO:       return "VIDEO";
        case SDL_LOG_CATEGORY_RENDER:      return "RENDER";
        case SDL_LOG_CATEGORY_INPUT:       return "INPUT";
        case LOG_CAT_NETWORK:              return "NET";
        case LOG_CAT_PHYSICS:              return "PHYS";
        default:                           return "CUSTOM";
    }
}

static void SDLCALL CustomLogOutput(void *userdata, int category, SDL_LogPriority priority, const char *message) {
    const char *color = "\033[0m";
    char level = 'I';

    switch (priority) {
        case SDL_LOG_PRIORITY_TRACE:
        case SDL_LOG_PRIORITY_VERBOSE: color = "\033[36m"; level = 'V'; break; // Cyan
        case SDL_LOG_PRIORITY_DEBUG:   color = "\033[34m"; level = 'D'; break; // Blue
        case SDL_LOG_PRIORITY_INFO:    color = "\033[32m"; level = 'I'; break; // Green
        case SDL_LOG_PRIORITY_WARN:    color = "\033[33m"; level = 'W'; break; // Yellow
        case SDL_LOG_PRIORITY_ERROR:
        case SDL_LOG_PRIORITY_CRITICAL:color = "\033[31m"; level = 'E'; break; // Red
        default: break;
    }

    // If SDL itself logs an internal message (like audio/render), include its category
    if (category < SDL_LOG_CATEGORY_CUSTOM) {
        printf("%s%c (%llu) SDL[%d]: %s\033[0m\n", color, level, (unsigned long long)SDL_GetTicks(), category, message);
    } else {
        printf("%s%c (%llu) %s\033[0m\n", color, level, (unsigned long long)SDL_GetTicks(), message);
    }
    fflush(stdout);
}



#endif /* TAG_LOG_H_ */
