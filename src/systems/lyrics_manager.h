#ifndef LYRICS_MANAGER_H
#define LYRICS_MANAGER_H

typedef struct {
    float start_time;
    float end_time;
    const char *line1;
    const char *line2;
} LyricEntry;

void LyricsManager_Init(void);
const LyricEntry* LyricsManager_GetCurrentLyric(float playback_time);

#endif /* LYRICS_MANAGER_H */
