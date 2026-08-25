#ifndef PS1_CD_H
#define PS1_CD_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    CD_TRACK_DATA     = 1,
    CD_TRACK_MENU     = 2,
    CD_TRACK_REGULAR  = 3,
    CD_TRACK_BOSS     = 4,
    CD_TRACK_LASTBOSS = 5,
    CD_TRACK_COUNT    = 5
} CDTrack;

void CD_Init(void);
void CD_Update(float dt);
void CD_PlayTrack(CDTrack track, bool loop);
void CD_StopTrack(void);
void CD_PauseTrack(void);
void CD_ResumeTrack(void);
float CD_GetPlaybackSeconds(void);
CDTrack CD_GetCurrentTrack(void);
bool CD_IsPlaying(void);
void CD_Mix(int16_t *stream, int num_frames);

#endif /* PS1_CD_H */
