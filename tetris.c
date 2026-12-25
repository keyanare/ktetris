#include "tetris.h"
#include "raylib.h"
#include <string.h>
#include <stdio.h>

static const char *SHAPES[7] = {
    // I
    "...."
    "XXXX"
    "...."
    "....",
    // T
    ".X.."
    "XXX."
    "...."
    "....", 
    // O
    ".XX."
    ".XX."
    "...."
    "....", 
    // Z
    "XX.."
    ".XX."
    "...."
    "....", 
    // S
    ".XX."
    "XX.."
    "...."
    "....", 
    // L
    "..X."
    "XXX."
    "...."
    "....",
    // J
    "X..."
    "XXX."
    "...."
    "...."  
};

typedef struct {
  int x;
  int y;
} Kick;

static const Kick KICKS_JLSTZ[4][5] = {
  {{0, 0}, {-1, 0}, {-1, -1}, {0, 2}, {-1, 2}},
  {{0, 0}, {1, 0}, {1, 1}, {0, -2}, {1, -2}},
  {{0, 0}, {1, 0}, {1, -1}, {0, 2}, {1, 2}},
  {{0, 0}, {-1, 0}, {-1, 1}, {0, -2}, {-1, -2}}
};

static const Kick KICKS_I[4][5] = {
  {{0, 0}, {-2, 0}, {1, 0}, {-2, 1}, {1, -2}},
  {{0, 0}, {-1, 0}, {2, 0}, {-1, -2}, {2, 1}},
  {{0, 0}, {2, 0}, {-1, 0}, {2, -1}, {-1, 2}},
  {{0, 0}, {1, 0}, {-2, 0}, {1, 2}, {-2, -1}}
};

static int rot_index(int rot, int x, int y, int size) {
  int n = size - 1;
  switch (rot % 4) {
  case 0:
    return y * 4 + x;
  case 1:
    return (n - x) * 4 + y;
  case 2:
    return (n - y) * 4 + n - x;
  default:
    return x * 4 + n - y;
  }
}

int has_tetris_piece(int piece, int rot, int x, int y) {
  if (piece == 2)
    rot = 0;

  int size = piece == 0 ? 4 : 3;

  if (x < 0 || y < 0 || x >= size || y >= size)
    return 0;

  return SHAPES[piece][rot_index(rot, x, y, size)] == 'X';
}

int fits(const Game *game, int piece, int rot, int px, int py) {
  for (int y = 0; y < 4; y++) {
    for (int x = 0; x < 4; x++) {
      if (!has_tetris_piece(piece, rot, x, y))
        continue;
      int fx = px + x, fy = py + y;
      if (fx < 0 || fx >= WIDTH || fy >= HEIGHT)
        return 0;
      if (fy >= 0 && game->field[fy][fx])
        return 0;
    }
  }
  return 1;
}

void lock_piece(Game *game) {
  for (int y = 0; y < 4; y++)
    for (int x = 0; x < 4; x++)
      if (has_tetris_piece(game->piece, game->rot, x, y) && game->py + y >= 0)
        game->field[game->py + y][game->px + x] = game->piece + 1;
}

int clear_lines(Game *game) {
  int cleared = 0;
  for (int y = HEIGHT - 1; y >= 0; y--) {
    int full = 1;
    for (int x = 0; x < WIDTH; x++)
      if (!game->field[y][x]) {
        full = 0;
        break;
      }
    if (!full)
      continue;

    for (int yy = y; yy > 0; yy--)
      memcpy(game->field[yy], game->field[yy - 1], sizeof(game->field[yy]));
    memset(game->field[0], 0, sizeof(game->field[0]));
    cleared++;
    y++;
  }
  return cleared;
}

int game_landing_y(const Game *game) {
  int y = game->py;

  while (fits(game, game->piece, game->rot, game->px, y + 1)) {
    y++;
  }

  return y;
}

static void try_rotate(Game *game) {
  if (game->piece == 2)
    return;

  int next_rot = (game->rot + 1) % 4;

  const Kick *kicks = game->piece == 0 ? KICKS_I[game->rot] : KICKS_JLSTZ[game->rot];

  for (int i = 0; i < 5; i++) {
    int nx = game->px + kicks[i].x;
    int ny = game->py + kicks[i].y;

    if (fits(game, game->piece, next_rot, nx, ny)) {
      game->px = nx;
      game->py = ny;
      game->rot = next_rot;
      return;
    }
  }
}

static void bag_shuffle(Game *game) {
  for (int i = 0; i < 7; i++) {
    game->bag[i] = i;
  }

  for (int i = 6; i > 0; i--) {
    int j = GetRandomValue(0, i);
    int temp = game->bag[i];
    game->bag[i] = game->bag[j];
    game->bag[j] = temp;
  }

  game->bag_index = 0;
}

static int bag_next(Game *game) {
  if (game->bag_index == 7) {
    bag_shuffle(game);
  }

  int piece = game->bag[game->bag_index++];

  return piece;
}

void game_init(Game *game, double now) {
  *game = (Game){
      .bag_index = 7,
      .held_piece = -1,
      .px = WIDTH / 2 - 2,
      .py = -1,
      .last_fall = now,
      .score = 0,
      .is_game_over = 0,
      .grounded_since = -1.0,
      .is_paused = 0,
  };

  game->piece = bag_next(game);
  game->next_piece = bag_next(game);
}

void game_update(Game *game, const GameInput *input, double now) {
  if (game->is_game_over) {
    if (input->restart) {
      game_init(game, now);
    }
  } else if (input->pause) {
    if (!game->is_paused) {
      game->paused_since = now;
    } else {
      double pause_duration = now - game->paused_since;

      game->last_fall += pause_duration;

      if (game->grounded_since >= 0.0) {
        game->grounded_since += pause_duration;
      }
    }
    game->is_paused = !game->is_paused;
  } else if (game->is_paused) {
    return;
  } else {
    if (input->move_left &&
        fits(game, game->piece, game->rot, game->px - 1, game->py)) {
      game->px--;
    }
    if (input->move_right &&
        fits(game, game->piece, game->rot, game->px + 1, game->py)) {
      game->px++;
    }
    if (input->rotate) {
      try_rotate(game);
    }
    if (input->hold && !game->hold_used) {
      if (game->held_piece == -1) {
        game->held_piece = game->piece;
        game->piece = game->next_piece;
        game->next_piece = bag_next(game);
      } else {
        int temp = game->piece;
        game->piece = game->held_piece;
        game->held_piece = temp;
      }
      game->rot = 0;
      game->px = WIDTH / 2 - 2;
      game->py = -1;
      game->grounded_since = -1.0;
      game->last_fall = now;
      game->hold_used = true;
    }

    const double fall_delay = 0.5;
    double delay = input->soft_drop ? 0.05 : fall_delay;

    // gravity
    if (input->hard_drop) {
      game->py = game_landing_y(game);
    } else if (now - game->last_fall >= delay) {
      game->last_fall = now;
      if (fits(game, game->piece, game->rot, game->px, game->py + 1)) {
        game->py++;
      }
    }

    int grounded = !fits(game, game->piece, game->rot, game->px, game->py + 1);

    if (!grounded) {
      game->grounded_since = -1.0;
    } else if (game->grounded_since < 0.0) {
      game->grounded_since = now;
    }

    if (input->hard_drop || (grounded && now - game->grounded_since >= 0.35)) {
      static const int line_scores[5] = {0, 100, 300, 500, 800};

      lock_piece(game);
      game->score += line_scores[clear_lines(game)];

      game->piece = game->next_piece;
      game->next_piece = bag_next(game);
      game->rot = 0;
      game->px = WIDTH / 2 - 2;
      game->py = -1;
      game->hold_used = false;

      if (!fits(game, game->piece, game->rot, game->px,
                game->py)) { // game over
        game->is_game_over = 1;
      }
      game->grounded_since = -1.0;
      game->last_fall = now;
    }
  }
}
