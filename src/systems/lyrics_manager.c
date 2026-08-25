#include "lyrics_manager.h"
#include <stddef.h>
#include <math.h>

static const LyricEntry s_menu_lyrics[] = {
    { 0.0f,  3.4f, "OOH-OOH-OOH-AH BAM-I WA", "(OOH-OOH-OOH-AH THE NIGHT COMES)" },
    { 3.4f,  6.9f, "GEURIMJAGA CHUM-EUL CHWO", "WE'RE NOT AFRAID" },
    { 6.9f, 10.3f, "RUNNING WITH BURNING HEART", "ON THIS DARK TENNIS COURT" },
    { 10.3f, 13.7f, "SMASH FASTER THAN LIGHT", "THIS IS OUR WORLD" },
    { 13.7f, 17.1f, "WE WILL NEVER STOP", "WE OWN THE NIGHT" },
    { 17.1f, 20.6f, "TENNIS VERSUS ZOMBIES", "SERVE AND SURVIVE!" },
    { 20.6f, 24.0f, "(TENNIS VERSUS ZOMBIES!)", "CHAMPIONS OF THE NIGHT" }
};

#define NUM_LYRICS (sizeof(s_menu_lyrics) / sizeof(s_menu_lyrics[0]))

void LyricsManager_Init(void) {
}

const LyricEntry* LyricsManager_GetCurrentLyric(float playback_time) {
    // 30.0s total loop cycle
    float current = fmodf(playback_time, 30.0f);
    for (size_t i = 0; i < NUM_LYRICS; i++) {
        if (current >= s_menu_lyrics[i].start_time && current < s_menu_lyrics[i].end_time) {
            return &s_menu_lyrics[i];
        }
    }
    return NULL;
}
