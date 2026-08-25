#ifndef SCORE_MANAGER_H
#define SCORE_MANAGER_H

#include "game_constants.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    char name[9]; // 8 chars + null terminator
    int score;
} HighScoreEntry;

void ScoreManager_Init(void);
void ScoreManager_AddScore(const char *name, int score);
int ScoreManager_GetCount(void);
const HighScoreEntry* ScoreManager_GetEntry(int index);
bool ScoreManager_IsHighScore(int score);
const char* ScoreManager_GetLastName(void);
void ScoreManager_SaveToMemoryCard(void);
void ScoreManager_LoadFromMemoryCard(void);

#endif /* SCORE_MANAGER_H */
