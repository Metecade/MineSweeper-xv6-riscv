#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define MAX_HEIGHT 16
#define MAX_WIDTH 16
#define EASY_HEIGHT 9
#define EASY_WIDTH 9
#define EASY_MINES 10
#define MEDIUM_HEIGHT 16
#define MEDIUM_WIDTH 16
#define MEDIUM_MINES 40

#define CELL_MINE 1
#define CELL_OPEN 2
#define CELL_FLAG 4

struct point {
  int x;
  int y;
};

static uchar board[MAX_HEIGHT][MAX_WIDTH];
static uchar nearby[MAX_HEIGHT][MAX_WIDTH];
static int height;
static int width;
static int mines;
static int opened;
static int moves;
static int first_open;
static int game_over;
static int game_win;
static uint seed = 1;

static int
inside(int x, int y)
{
  return x >= 0 && x < height && y >= 0 && y < width;
}

static int
randn(int n)
{
  seed = seed * 1103515245 + 12345;
  return (seed >> 16) % n;
}

static void
clear_board(void)
{
  int x;
  int y;

  for (x = 0; x < MAX_HEIGHT; x++) {
    for (y = 0; y < MAX_WIDTH; y++) {
      board[x][y] = 0;
      nearby[x][y] = 0;
    }
  }
}

static void
new_game(int level)
{
  if (level == 'm') {
    height = MEDIUM_HEIGHT;
    width = MEDIUM_WIDTH;
    mines = MEDIUM_MINES;
  } else {
    height = EASY_HEIGHT;
    width = EASY_WIDTH;
    mines = EASY_MINES;
  }

  clear_board();
  opened = 0;
  moves = 0;
  first_open = 1;
  game_over = 0;
  game_win = 0;
  seed = seed * 131 + uptime();
}

static int
safe_first_area(int x, int y, int first_x, int first_y)
{
  return x >= first_x - 1 && x <= first_x + 1 && y >= first_y - 1 &&
         y <= first_y + 1;
}

static void
count_mines(void)
{
  int x;
  int y;
  int dx;
  int dy;
  int count;

  for (x = 0; x < height; x++) {
    for (y = 0; y < width; y++) {
      count = 0;
      for (dx = -1; dx <= 1; dx++) {
        for (dy = -1; dy <= 1; dy++) {
          if (dx == 0 && dy == 0)
            continue;
          if (inside(x + dx, y + dy) && (board[x + dx][y + dy] & CELL_MINE))
            count++;
        }
      }
      nearby[x][y] = count;
    }
  }
}

static void
place_mines(int first_x, int first_y)
{
  int placed;
  int pos;
  int x;
  int y;

  placed = 0;
  seed = seed * 131 + first_x * 17 + first_y * 31 + uptime();

  while (placed < mines) {
    pos = randn(height * width);
    x = pos / width;
    y = pos % width;

    if (board[x][y] & CELL_MINE)
      continue;
    if (safe_first_area(x, y, first_x, first_y))
      continue;

    board[x][y] |= CELL_MINE;
    placed++;
  }

  count_mines();
}

static int
flag_count(void)
{
  int x;
  int y;
  int count;

  count = 0;
  for (x = 0; x < height; x++) {
    for (y = 0; y < width; y++) {
      if (board[x][y] & CELL_FLAG)
        count++;
    }
  }
  return count;
}

static void
print_cell(int x, int y)
{
  if (game_over && (board[x][y] & CELL_MINE)) {
    printf("*");
  } else if (board[x][y] & CELL_FLAG) {
    printf("F");
  } else if ((board[x][y] & CELL_OPEN) == 0) {
    printf(".");
  } else if (nearby[x][y] == 0) {
    printf(" ");
  } else {
    printf("%d", nearby[x][y]);
  }
}

static void
draw_board(void)
{
  int x;
  int y;

  printf("\nMinesweeper %dx%d mines=%d flags=%d moves=%d\n", height, width,
         mines, flag_count(), moves);
  printf("    ");
  for (y = 0; y < width; y++)
    printf("%d", y % 10);
  printf("\n");
  printf("   +");
  for (y = 0; y < width; y++)
    printf("-");
  printf("+\n");

  for (x = 0; x < height; x++) {
    if (x < 10)
      printf(" %d |", x);
    else
      printf("%d |", x);
    for (y = 0; y < width; y++)
      print_cell(x, y);
    printf("|\n");
  }

  printf("   +");
  for (y = 0; y < width; y++)
    printf("-");
  printf("+\n");

  if (game_win) {
    printf("You win! type 'n e' or 'n m' to start again, 'q' to quit.\n");
  } else if (game_over) {
    printf("Boom! type 'n e' or 'n m' to start again, 'q' to quit.\n");
  }
}

static void
show_help(void)
{
  printf("\nCommands:\n");
  printf("  o x y   open row x column y\n");
  printf("  f x y   flag or unflag row x column y\n");
  printf("  n e     new easy game 9x9 with 10 mines\n");
  printf("  n m     new medium game 16x16 with 40 mines\n");
  printf("  h       show this help\n");
  printf("  q       quit\n");
}

static void
check_win(void)
{
  if (opened == height * width - mines) {
    game_win = 1;
    game_over = 1;
  }
}

static void
open_cell(int start_x, int start_y)
{
  struct point queue[MAX_HEIGHT * MAX_WIDTH];
  uchar queued[MAX_HEIGHT][MAX_WIDTH];
  int head;
  int tail;
  int x;
  int y;
  int dx;
  int dy;

  if (!inside(start_x, start_y)) {
    printf("invalid cell: %d %d\n", start_x, start_y);
    return;
  }
  if (game_over) {
    printf("game is over; start a new game first.\n");
    return;
  }
  if (board[start_x][start_y] & CELL_FLAG) {
    printf("cell is flagged; unflag it first.\n");
    return;
  }
  if (board[start_x][start_y] & CELL_OPEN)
    return;

  if (first_open) {
    place_mines(start_x, start_y);
    first_open = 0;
  }

  moves++;
  if (board[start_x][start_y] & CELL_MINE) {
    game_over = 1;
    return;
  }

  head = 0;
  tail = 0;
  for (x = 0; x < MAX_HEIGHT; x++) {
    for (y = 0; y < MAX_WIDTH; y++)
      queued[x][y] = 0;
  }
  queue[tail].x = start_x;
  queue[tail].y = start_y;
  queued[start_x][start_y] = 1;
  tail++;

  while (head < tail) {
    x = queue[head].x;
    y = queue[head].y;
    head++;

    if (!inside(x, y))
      continue;
    if (board[x][y] & CELL_OPEN)
      continue;
    if (board[x][y] & CELL_FLAG)
      continue;
    if (board[x][y] & CELL_MINE)
      continue;

    board[x][y] |= CELL_OPEN;
    opened++;

    if (nearby[x][y] != 0)
      continue;

    for (dx = -1; dx <= 1; dx++) {
      for (dy = -1; dy <= 1; dy++) {
        if (dx == 0 && dy == 0)
          continue;
        if (inside(x + dx, y + dy) && !queued[x + dx][y + dy] &&
            tail < MAX_HEIGHT * MAX_WIDTH) {
          queue[tail].x = x + dx;
          queue[tail].y = y + dy;
          queued[x + dx][y + dy] = 1;
          tail++;
        }
      }
    }
  }

  check_win();
}

static void
toggle_flag(int x, int y)
{
  if (!inside(x, y)) {
    printf("invalid cell: %d %d\n", x, y);
    return;
  }
  if (game_over) {
    printf("game is over; start a new game first.\n");
    return;
  }
  if (board[x][y] & CELL_OPEN) {
    printf("opened cells cannot be flagged.\n");
    return;
  }

  moves++;
  board[x][y] ^= CELL_FLAG;
}

static char *
skip_spaces(char *p)
{
  while (*p == ' ' || *p == '\t')
    p++;
  return p;
}

static int
parse_number(char **input, int *value)
{
  char *p;
  int n;

  p = skip_spaces(*input);
  if (*p < '0' || *p > '9')
    return 0;

  n = 0;
  while (*p >= '0' && *p <= '9') {
    n = n * 10 + *p - '0';
    p++;
  }

  *input = p;
  *value = n;
  return 1;
}

static void
run_command(char *line)
{
  char *p;
  int x;
  int y;
  char cmd;

  p = skip_spaces(line);
  cmd = *p;
  if (cmd == 0 || cmd == '\n' || cmd == '\r')
    return;
  p++;

  if (cmd == 'q') {
    exit(0);
  } else if (cmd == 'h') {
    show_help();
  } else if (cmd == 'n') {
    p = skip_spaces(p);
    if (*p == 'm') {
      new_game('m');
    } else {
      new_game('e');
    }
  } else if (cmd == 'o' || cmd == 'f') {
    if (!parse_number(&p, &x) || !parse_number(&p, &y)) {
      printf("usage: %c x y\n", cmd);
      return;
    }
    if (cmd == 'o')
      open_cell(x, y);
    else
      toggle_flag(x, y);
  } else {
    printf("unknown command: %c\n", cmd);
    show_help();
  }
}

int
main(int argc, char *argv[])
{
  char line[64];

  if (argc > 1 && argv[1][0] == 'm')
    new_game('m');
  else
    new_game('e');

  printf("Minesweeper for xv6-riscv\n");
  show_help();

  while (1) {
    draw_board();
    printf("> ");
    gets(line, sizeof(line));
    run_command(line);
  }
}
