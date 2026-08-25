#include "score_manager.h"
#include <string.h>

static HighScoreEntry s_high_scores[MAX_HIGH_SCORES] = {
    { "GUTO",     50000 },
    { "SPINELLI", 42000 },
    { "FEDERER",  35000 },
    { "NADAL",    28000 },
    { "DJOKO",    22000 },
    { "SAMPRAS",  18000 },
    { "DELPOTRO", 15000 },
    { "ALCARAZ",  12000 },
    { "SINNER",   10000 },
    { "MURRAY",    8000 }
};

static char s_last_name[9] = "GUTO";

void ScoreManager_Init(void) {
    ScoreManager_LoadFromMemoryCard();
}

void ScoreManager_AddScore(const char *name, int score) {
    if (!name || name[0] == '\0') name = "ANON";
    strncpy(s_last_name, name, 8);
    s_last_name[8] = '\0';

    // Insert and sort
    int insert_idx = -1;
    for (int i = 0; i < MAX_HIGH_SCORES; i++) {
        if (score > s_high_scores[i].score) {
            insert_idx = i;
            break;
        }
    }

    if (insert_idx >= 0) {
        for (int i = MAX_HIGH_SCORES - 1; i > insert_idx; i--) {
            s_high_scores[i] = s_high_scores[i - 1];
        }
        strncpy(s_high_scores[insert_idx].name, name, 8);
        s_high_scores[insert_idx].name[8] = '\0';
        s_high_scores[insert_idx].score = score;
        ScoreManager_SaveToMemoryCard();
    }
}

int ScoreManager_GetCount(void) {
    return MAX_HIGH_SCORES;
}

const HighScoreEntry* ScoreManager_GetEntry(int index) {
    if (index < 0 || index >= MAX_HIGH_SCORES) return NULL;
    return &s_high_scores[index];
}

bool ScoreManager_IsHighScore(int score) {
    return (score > s_high_scores[MAX_HIGH_SCORES - 1].score);
}

const char* ScoreManager_GetLastName(void) {
    return s_last_name;
}

void ScoreManager_SaveToMemoryCard(void) {
    // In PS1 BIOS: writes to Memory Card port 1 (bu00:TVZ_SAVE)
}

void ScoreManager_LoadFromMemoryCard(void) {
    // In PS1 BIOS: reads from Memory Card port 1
}
