#include "lyrics_node.h"
#include "systems/lyrics_manager.h"
#include "ps1_cd.h"
#include "ps1_gpu.h"
#include <string.h>

static char s_temp_line1[64] = {0};
static char s_temp_line2[64] = {0};
static float s_temp_timer = 0.0f;

void LyricsNode_Init(void) {
    s_temp_timer = 0.0f;
    s_temp_line1[0] = '\0';
    s_temp_line2[0] = '\0';
}

void LyricsNode_Update(float dt) {
    if (s_temp_timer > 0.0f) {
        s_temp_timer -= dt;
    }
}

void LyricsNode_ShowTemporaryText(const char *line1, const char *line2, float duration) {
    if (line1) strncpy(s_temp_line1, line1, sizeof(s_temp_line1) - 1);
    else s_temp_line1[0] = '\0';

    if (line2) strncpy(s_temp_line2, line2, sizeof(s_temp_line2) - 1);
    else s_temp_line2[0] = '\0';

    s_temp_timer = duration;
}

void LyricsNode_Render(int y_pos) {
    const char *line1 = NULL;
    const char *line2 = NULL;

    if (s_temp_timer > 0.0f) {
        line1 = s_temp_line1;
        line2 = s_temp_line2;
    } else {
        float cur_time = CD_GetPlaybackSeconds();
        const LyricEntry *entry = LyricsManager_GetCurrentLyric(cur_time);
        if (entry) {
            line1 = entry->line1;
            line2 = entry->line2;
        }
    }

    if (line1 && line1[0] != '\0') {
        GPU_DrawTextCenteredShadowed(y_pos, line1, 255, 255, 0, 0, 0, 0, Z_UI);
    }
    if (line2 && line2[0] != '\0') {
        GPU_DrawTextCenteredShadowed(y_pos + 10, line2, 220, 220, 100, 0, 0, 0, Z_UI);
    }
}
