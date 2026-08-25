#ifndef LYRICS_NODE_H
#define LYRICS_NODE_H

#include <stdint.h>
#include <stdbool.h>

void LyricsNode_Init(void);
void LyricsNode_Update(float dt);
void LyricsNode_Render(int y_pos);
void LyricsNode_ShowTemporaryText(const char *line1, const char *line2, float duration);

#endif /* LYRICS_NODE_H */
