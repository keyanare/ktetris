#include "raylib.h"
#include "render.h"
#include "tetris.h"
#include <stdint.h>
#include <string.h>
#include <time.h>

static int key_repeat(int key, double *next) {
  const double now = GetTime();

  if (IsKeyPressed(key)) {
    *next = now + DAS;
    return 1;
  }

  if (!IsKeyDown(key)) {
    *next = now + DAS;
    return 0;
  }

  if (now >= *next) {
    *next += ARR;

    if (now - *next > ARR) {
      *next = now + ARR;
    }
    return 1;
  }
  return 0;
}

GameInput read_input(void) {
  int move_left, move_right, rotate, soft_drop, hard_drop, restart, pause, hold;
  static double next_left = 0, next_right = 0;

  move_left = key_repeat(KEY_LEFT, &next_left);
  move_right = key_repeat(KEY_RIGHT, &next_right);

  if (IsKeyDown(KEY_LEFT) && IsKeyDown(KEY_RIGHT)) {
    move_left = 0;
    move_right = 0;
  }

  rotate = IsKeyPressed(KEY_UP);
  soft_drop = IsKeyDown(KEY_DOWN);
  hard_drop = IsKeyPressed(KEY_SPACE);
  restart = IsKeyPressed(KEY_ENTER);
  pause = IsKeyPressed(KEY_ESCAPE);
  hold = IsKeyPressed(KEY_C);

  return (GameInput){.move_left = move_left,
                     .move_right = move_right,
                     .rotate = rotate,
                     .soft_drop = soft_drop,
                     .hard_drop = hard_drop,
                     .restart = restart,
                     .pause = pause,
                     .hold = hold};
}

int main(void) {
#ifdef _WIN32
  SetConfigFlags(FLAG_WINDOW_HIGHDPI);
#endif
  InitWindow(WIDTH * CELL + 160, HEIGHT * CELL, "kTetris");
  SetTargetFPS(60);

  unsigned seed = (unsigned)time(NULL) ^ (unsigned)clock();

  TraceLog(LOG_INFO, "RANDOM SEED: %u", seed);
  SetRandomSeed(seed);

  const Font font = LoadFontEx("./resources/font.ttf", 16, NULL, 0);
  SetTextureFilter(font.texture, TEXTURE_FILTER_POINT);

  SetExitKey(KEY_NULL);

  Game game;
  game_init(&game, GetTime());

  while (!WindowShouldClose()) {
    GameInput input = read_input();
    game_update(&game, &input, GetTime());

    BeginDrawing();
    draw_game(&game, font);
    EndDrawing();
  }
  CloseWindow();
  return 0;
}
