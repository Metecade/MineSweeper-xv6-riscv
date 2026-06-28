# xv6-riscv Minesweeper Project Report

## 1. Project Overview

This project implements a command-line Minesweeper game as a user program for `xv6-riscv`.

The original assignment mentioned a partially ported `2048` game for `xv6-riscv` and also referred to the historical `nyuichi/xv6` project, which contains additional user-space programs such as `2048`, a tiny `vi`, and Minesweeper. After comparing these candidates, I chose to implement Minesweeper instead of simply reusing `2048`.

The final program is named:

```text
minesweeper
```

It runs inside the xv6 shell after booting xv6-riscv with QEMU.

The implementation is intentionally designed for the limited xv6 user-space environment. It does not depend on Linux terminal APIs such as `termios`, `ioctl`, `ncurses`, or non-blocking input. Instead, it uses only basic xv6 user-space interfaces such as:

- `printf`
- `gets`
- `uptime`
- normal user program compilation through `UPROGS`

This makes the project portable and stable inside xv6-riscv.

## 2. Final Deliverables

The project modifies the xv6-riscv tree at:

```text
/home/xiangyuyy/os/xv6-riscv
```

The important files are:

```text
user/minesweeper.c
Makefile
MINESWEEPER_REPORT.md
```

### 2.1 Added File

```text
user/minesweeper.c
```

This file contains the full Minesweeper implementation.

### 2.2 Modified File

```text
Makefile
```

The program was added to the `UPROGS` list:

```makefile
$U/_minesweeper\
```

This causes xv6-riscv to compile `user/minesweeper.c` into `user/_minesweeper` and include it in `fs.img`.

### 2.3 Documentation File

```text
MINESWEEPER_REPORT.md
```

This report documents the design, exploration process, implementation details, testing process, and lessons learned.

## 3. How to Build and Run

Go to the xv6-riscv directory:

```bash
cd /home/xiangyuyy/os/xv6-riscv
```

Build the file-system image:

```bash
make fs.img
```

Run xv6-riscv in QEMU:

```bash
make qemu
```

After xv6 boots, run the game from the xv6 shell:

```text
$ minesweeper
```

You can also start with medium difficulty:

```text
$ minesweeper m
```

To exit QEMU:

```text
Ctrl-a x
```

## 4. Game Commands

The game is command-line based. This avoids the need for raw keyboard mode or terminal-specific control APIs.

Supported commands:

```text
o x y   open row x, column y
f x y   flag or unflag row x, column y
n e     start a new easy game
n m     start a new medium game
h       show help
q       quit
```

Examples:

```text
> o 0 0
> f 2 3
> f 2 3
> n m
> o 0 0
> q
```

## 5. Game Interface

A new easy game looks like this:

```text
Minesweeper for xv6-riscv

Commands:
  o x y   open row x column y
  f x y   flag or unflag row x column y
  n e     new easy game 9x9 with 10 mines
  n m     new medium game 16x16 with 40 mines
  h       show this help
  q       quit

Minesweeper 9x9 mines=10 flags=0 moves=0
    012345678
   +---------+
 0 |.........|
 1 |.........|
 2 |.........|
 3 |.........|
 4 |.........|
 5 |.........|
 6 |.........|
 7 |.........|
 8 |.........|
   +---------+
>
```

Symbol meanings:

```text
.   unopened cell
F   flagged cell
*   mine, shown after losing
1-8 number of adjacent mines
    opened empty cell
```

## 6. Implemented Features

The final implementation includes the following features:

1. Easy difficulty: `9x9` board with `10` mines.
2. Medium difficulty: `16x16` board with `40` mines.
3. Command-based interaction.
4. Open-cell command.
5. Flag and unflag command.
6. First-open safety.
7. Mine placement after the first open.
8. Avoiding mines in the first opened cell and its eight neighbors.
9. Adjacent mine counting.
10. Automatic expansion of empty areas.
11. Losing detection.
12. Winning detection.
13. Revealing mines after losing.
14. Restarting the game without restarting xv6.
15. Move counter.
16. Flag counter.
17. Help command.
18. Clean quit back to xv6 shell.

## 7. Why Minesweeper Was Chosen

The assignment provided `2048` as an example. Therefore, directly implementing another `2048` would be safe but not very impressive. It could look too close to the provided sample.

I considered several possible projects:

```text
2048
Minesweeper
Snake
Maze game
Tic-tac-toe
Tiny text editor
```

After comparing implementation quality, risk, and suitability for xv6-riscv, Minesweeper was the best choice.

### 7.1 Why Not 2048

`2048` was already the assignment example. Reimplementing it would not show much independence. Also, many 2048 implementations prefer single-key real-time input, which often depends on raw terminal mode. In xv6-riscv, raw mode support is not available by default.

### 7.2 Why Not Snake

Snake looks attractive, but it usually requires:

- timer-driven refresh
- non-blocking keyboard input
- continuous screen updates
- real-time movement

Those requirements are awkward in xv6 user space without additional terminal or kernel support. Implementing Snake well may require extra system calls or console changes, which would increase risk.

### 7.3 Why Not a Tiny Editor

A tiny editor would be impressive, but it is much more complex. It requires:

- cursor movement
- insert mode
- delete behavior
- screen scrolling
- file loading
- file saving
- robust text buffer management

The historical `vi.c` from `nyuichi/xv6` also uses terminal behavior that does not directly match stock xv6-riscv. A text editor has high quality potential, but it also has high implementation risk.

### 7.4 Why Minesweeper Is Suitable

Minesweeper is a good balance:

- It is more independent than `2048`.
- It is more substantial than tic-tac-toe.
- It does not require real-time input like Snake.
- It does not require complex cursor control like an editor.
- It has enough algorithmic content to look meaningful.
- It can be implemented using simple `printf` and `gets`.

For an operating systems assignment, Minesweeper demonstrates adaptation to a constrained user-space environment without overcomplicating the kernel.

## 8. Exploration Process

This section records the exploratory process used to complete the project.

### 8.1 Checking the Existing Directory

The first step was to inspect the current working directory and the available xv6 tree. The directory `/home/xiangyuyy/os/xv6-public` existed, but it was the classic x86 version of xv6, not xv6-riscv.

Evidence included files such as:

```text
x86.h
bootasm.S
lapic.c
ioapic.c
qemu-system-i386
```

The Makefile also used an i386 toolchain style and `qemu-system-i386`. Since the assignment explicitly mentioned `xv6-riscv`, using this tree would not match the target architecture.

### 8.2 Avoiding Damage to Existing Work

The existing `xv6-public` directory already had local modifications. For example, `Makefile` and several kernel files were modified, and there was an untracked `echo_reversal.c` file.

Because of that, I avoided making further changes there. This was important because the existing local work may belong to another assignment or experiment.

Instead, I created a separate xv6-riscv directory:

```text
/home/xiangyuyy/os/xv6-riscv
```

### 8.3 Cloning xv6-riscv

Since no xv6-riscv directory existed, I cloned the official MIT xv6-riscv repository:

```bash
git clone --depth 1 https://github.com/mit-pdos/xv6-riscv.git /home/xiangyuyy/os/xv6-riscv
```

This created a clean RISC-V xv6 environment.

### 8.4 Checking Toolchain Availability

After cloning, I checked whether the required tools existed:

```text
riscv64-unknown-elf-gcc
qemu-system-riscv64
```

Initially, the system did not have them installed. Only `qemu-system-i386` was available.

This meant xv6-riscv could not be built or run yet.

### 8.5 Installing Dependencies

The required packages were installed through apt:

```bash
sudo apt update
sudo apt install -y gcc-riscv64-unknown-elf binutils-riscv64-unknown-elf qemu-system-misc
```

These packages provide:

```text
gcc-riscv64-unknown-elf       RISC-V cross compiler
binutils-riscv64-unknown-elf  RISC-V assembler, linker, objdump, etc.
qemu-system-misc              qemu-system-riscv64
```

After this, xv6-riscv could be compiled and booted.

### 8.6 Studying xv6-riscv User Programs

The next step was to inspect existing user programs under:

```text
user/
```

Examples included:

```text
user/echo.c
user/cat.c
user/grep.c
user/wc.c
user/sh.c
```

These files showed the standard xv6-riscv user program style:

```c
#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
```

They do not use normal Linux headers such as:

```c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
```

This was an important porting point. A program written for Linux or a richer Unix-like environment cannot be copied directly into xv6-riscv.

### 8.7 Studying the Makefile

The `Makefile` contains the list of user programs in `UPROGS`:

```makefile
UPROGS=\
  $U/_cat\
  $U/_echo\
  ...
```

To add a new user program, the required step is to add:

```makefile
$U/_minesweeper\
```

The generic rule in the Makefile then compiles `user/minesweeper.c` into `user/_minesweeper`, and `mkfs` packages it into `fs.img`.

### 8.8 Studying the Reference Programs

The historical `nyuichi/xv6` repository contained several useful reference programs:

```text
usr/2048.c
usr/minesweeper.c
usr/vi.c
```

The reference code was useful for ideas, but it was not directly copied.

Important observations:

- The reference `2048.c` uses `termios`.
- The reference `vi.c` also depends on terminal behavior.
- The reference Minesweeper uses a more normal C library style.

Stock xv6-riscv does not provide a full standard C library. Therefore, the final implementation was written in xv6-riscv style from scratch.

### 8.9 Choosing a Command-Based Interface

A key design decision was to avoid real-time key input.

Instead of using arrow keys or raw keyboard mode, the game accepts complete line commands:

```text
o 0 0
f 2 3
n m
q
```

This design has several advantages:

- It works with xv6 `gets`.
- It avoids `termios`.
- It avoids `ioctl`.
- It avoids non-blocking input.
- It is easy to test manually.
- It makes the program robust in xv6-riscv.

This is an example of adapting the user interface to the operating system environment rather than forcing Linux-style assumptions onto xv6.

## 9. Implementation Details

### 9.1 Static Board Storage

The board is stored in static global arrays:

```c
static uchar board[MAX_HEIGHT][MAX_WIDTH];
static uchar nearby[MAX_HEIGHT][MAX_WIDTH];
```

`MAX_HEIGHT` and `MAX_WIDTH` are both `16`, which supports the medium difficulty.

Static storage was chosen because:

- xv6 user programs are small.
- static arrays are simple and reliable.
- dynamic allocation is unnecessary.
- avoiding `malloc` reduces failure cases.

### 9.2 Cell State Encoding

Each cell uses bit flags:

```c
#define CELL_MINE 1
#define CELL_OPEN 2
#define CELL_FLAG 4
```

This allows a cell to combine states. For example:

```text
CELL_MINE              the cell contains a mine
CELL_OPEN              the cell has been opened
CELL_FLAG              the player marked the cell
CELL_MINE | CELL_FLAG  a mine cell that has been flagged
```

This design is compact and simple.

### 9.3 Adjacent Mine Counts

The adjacent mine counts are stored separately:

```c
static uchar nearby[MAX_HEIGHT][MAX_WIDTH];
```

After placing mines, the program scans each cell and counts mines in its eight neighbors.

This avoids recomputing counts every time the board is drawn.

### 9.4 Random Number Generation

xv6-riscv does not provide `rand()` from a standard C library. Therefore, the program implements a simple linear congruential generator:

```c
seed = seed * 1103515245 + 12345;
return (seed >> 16) % n;
```

The seed is mixed with `uptime()` and the first opened coordinate:

```c
seed = seed * 131 + first_x * 17 + first_y * 31 + uptime();
```

This is not cryptographically random, but it is sufficient for a small game inside xv6.

### 9.5 First-Open Safety

A common Minesweeper quality feature is first-click safety. The program does not place mines when the game starts. It waits until the first `open` command.

When the first opened cell is `(x, y)`, the program avoids placing mines in:

```text
(x, y) itself
all valid neighboring cells around (x, y)
```

This prevents immediate failure and makes the game feel more polished.

### 9.6 Mine Placement

The mine placement algorithm repeatedly generates a random board position and places a mine if the cell is valid:

```text
while placed < mines:
  choose random position
  skip if already a mine
  skip if in first-open safe area
  place mine
```

For the supported board sizes, this simple algorithm is efficient enough.

### 9.7 Opening a Cell

Opening a cell performs several checks:

1. The coordinate must be inside the board.
2. The game must not already be over.
3. The cell must not be flagged.
4. If it is the first open, mines are placed first.
5. If the cell contains a mine, the game is lost.
6. Otherwise, the cell is opened.

If the opened cell has zero adjacent mines, the program expands neighboring cells automatically.

### 9.8 BFS Empty-Area Expansion

The empty-area expansion uses a queue instead of recursion:

```c
struct point queue[MAX_HEIGHT * MAX_WIDTH];
uchar queued[MAX_HEIGHT][MAX_WIDTH];
```

Using BFS instead of recursion is intentional.

Recursion would be shorter, but xv6 user programs have limited stack space. A large empty area could cause deep recursive calls. A queue-based BFS avoids that risk and is more appropriate for an operating systems assignment.

The `queued` array prevents the same cell from being inserted into the queue many times. This makes expansion predictable and prevents the queue from filling with duplicates.

### 9.9 Flagging

The `f x y` command toggles the flag bit:

```c
board[x][y] ^= CELL_FLAG;
```

The program rejects flagging an already opened cell because that would not match normal Minesweeper rules.

### 9.10 Win and Loss Conditions

The game is won when all non-mine cells are opened:

```text
opened == height * width - mines
```

The game is lost when the player opens a mine.

After losing, the board display shows all mines as `*`.

### 9.11 Command Parser

The command parser supports simple line commands. It manually skips spaces and parses integers because xv6 does not provide a full-featured standard library parser.

The parser accepts commands such as:

```text
o 3 4
f 10 12
n e
n m
h
q
```

This parser is intentionally small but more robust than simply reading fixed character positions.

## 10. Important Compatibility Issue Found During Testing

During the first QEMU test, the board row labels printed incorrectly:

```text
%2d |.........|
%2d |.........|
```

The reason was that xv6-riscv's `printf` is minimal and does not support width formatting such as:

```c
printf("%2d", x);
```

The fix was to print alignment manually:

```c
if (x < 10)
  printf(" %d |", x);
else
  printf("%d |", x);
```

This was an important lesson: xv6's user-space library resembles C, but it is not a full libc. Code that works on Linux may still fail or behave differently in xv6.

## 11. Build and Test Results

### 11.1 Build Test

The following command was run:

```bash
make fs.img
```

The build succeeded. The important output included:

```text
riscv64-unknown-elf-gcc ... -c -o user/minesweeper.o user/minesweeper.c
riscv64-unknown-elf-ld ... -o user/_minesweeper ...
mkfs/mkfs fs.img ... user/_minesweeper ...
```

This confirms that:

1. `user/minesweeper.c` compiles successfully.
2. `user/_minesweeper` links successfully.
3. `user/_minesweeper` is included in `fs.img`.

### 11.2 QEMU Boot Test

The following command was run:

```bash
make qemu
```

xv6-riscv booted successfully and reached the shell:

```text
xv6 kernel is booting
hart 1 starting
hart 2 starting
init: starting sh
$
```

### 11.3 Game Startup Test

Inside xv6:

```text
$ minesweeper
```

The game displayed its help text and initial board correctly.

### 11.4 Basic Command Test

The following interaction was tested:

```text
$ minesweeper
> o 0 0
> f 1 1
> f 1 1
> n m
> o 0 0
> q
```

Observed results:

- The program starts normally from the xv6 shell.
- The easy board is displayed correctly.
- Opening `0 0` works.
- Empty-area expansion works.
- Flagging an opened cell is rejected with a message.
- `n m` switches to a medium `16x16` board.
- Opening a cell in medium mode works.
- `q` exits back to the xv6 shell.

### 11.5 Final Build Test

After fixing the `%2d` formatting issue and improving the BFS queue logic, `make fs.img` was run again. The final build passed successfully.

## 12. Problems Encountered and Solutions

### 12.1 Problem: No xv6-riscv Directory

Only `/home/xiangyuyy/os/xv6-public` existed, and it was the x86 version.

Solution:

```bash
git clone --depth 1 https://github.com/mit-pdos/xv6-riscv.git /home/xiangyuyy/os/xv6-riscv
```

### 12.2 Problem: Existing xv6-public Had Local Changes

The x86 tree already had modified files. Editing it further could damage unrelated work.

Solution:

Use a separate xv6-riscv tree and leave `xv6-public` untouched.

### 12.3 Problem: Missing RISC-V Toolchain

`riscv64-unknown-elf-gcc` and `qemu-system-riscv64` were missing.

Solution:

Install the required packages:

```bash
sudo apt install -y gcc-riscv64-unknown-elf binutils-riscv64-unknown-elf qemu-system-misc
```

### 12.4 Problem: Linux Headers Are Not Available in xv6

Reference code often uses headers such as:

```c
#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
```

These are not appropriate for stock xv6-riscv user programs.

Solution:

Use xv6 headers:

```c
#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
```

### 12.5 Problem: Terminal Raw Mode Is Not Available

The reference `2048` style can rely on raw terminal input. Stock xv6-riscv does not provide that interface.

Solution:

Use line-based commands with `gets`.

### 12.6 Problem: Minimal xv6 printf

The first version used `%2d`, but xv6 printed it literally.

Solution:

Replace width formatting with manual alignment.

### 12.7 Problem: BFS Queue Could Receive Duplicate Cells

A simple BFS expansion can enqueue the same cell repeatedly, wasting queue capacity.

Solution:

Add a `queued` array to prevent duplicate queue insertion.

## 13. Lessons Learned

### 13.1 Porting Is Not Copying

The most important lesson is that porting a user program to xv6-riscv is not the same as copying a Linux C program.

Even if the program is written in C, it may rely on:

- libc functions
- terminal APIs
- system calls
- formatting behavior
- runtime assumptions

that xv6-riscv does not provide.

A successful port must respect the target operating system's actual interface.

### 13.2 xv6 User Space Is Small but Sufficient

xv6 user space is limited, but it still provides enough functionality for meaningful programs. With only `printf`, `gets`, simple arrays, and basic system calls, it is possible to implement a complete game.

The key is to choose a design that matches the environment.

### 13.3 Avoiding Kernel Changes Can Be a Strength

It might be tempting to add new system calls for keyboard handling or terminal control. However, this project intentionally avoided kernel changes.

This makes the final solution simpler and safer:

- less chance of breaking the kernel
- easier to test
- easier to explain
- easier to grade

For this assignment, a high-quality user program is better than unnecessary kernel complexity.

### 13.4 Simple Interfaces Are More Robust

The command-based interface may look less fancy than arrow-key interaction, but it is robust. It works reliably in xv6 and is easy to test.

This is a practical operating systems lesson: a design that matches the available abstractions is often better than a more impressive design that depends on missing features.

### 13.5 Testing Inside xv6 Is Necessary

Compiling successfully is not enough. The `%2d` issue only appeared after running the program inside xv6.

This shows why QEMU testing is necessary. xv6's library behavior differs from normal Linux, so runtime testing is essential.

### 13.6 BFS Is Better Than Recursion Here

Recursive flood fill is common in Minesweeper, but it is not ideal for xv6. A queue-based BFS is safer because it avoids deep recursion and stack overflow risk.

This is another example of adapting algorithms to the target runtime environment.

## 14. Possible Future Improvements

The current implementation is complete enough for the assignment, but it could be extended further.

Possible improvements:

1. Add a small high-score system using xv6 files.
2. Add a custom board size command.
3. Add a command to reveal the board for debugging.
4. Add a remaining mine estimate display: `mines - flags`.
5. Add better input validation messages.
6. Add a simpler beginner mode such as `6x6` with `6` mines.
7. Add color using ANSI escape sequences if the console supports it.
8. Add a test mode with deterministic seed.

However, these are optional. The current version already demonstrates the main assignment goals.

## 15. Defense Summary

If asked to summarize the project, the answer can be:

```text
I implemented a command-line Minesweeper game as an xv6-riscv user program. The program avoids Linux-specific terminal APIs and only uses xv6-riscv user-space interfaces such as printf, gets, and uptime. It supports easy and medium difficulties, first-open safe mine placement, flagging, BFS empty-area expansion, win/loss detection, and restart commands. It is added to UPROGS, compiled into user/_minesweeper, packaged into fs.img, and verified by running it in QEMU inside the xv6 shell.
```

If asked why Minesweeper was chosen:

```text
2048 was already the assignment example, while Snake and a tiny editor require more terminal support. Minesweeper provides a good balance: it is independent, non-trivial, and suitable for xv6-riscv because it can be implemented with simple line-based input and output.
```

If asked about the most important technical detail:

```text
The most important technical detail is adapting the design to xv6-riscv's limited user-space environment. Instead of using termios, ioctl, or ncurses, the game uses line commands, static arrays, a simple random generator, and BFS expansion. This keeps the program portable and reliable in xv6-riscv.
```
