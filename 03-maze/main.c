// #include <unistd.h> // For getpid and sleep

#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

// App definitions.

#define MAZE_W 13
#define MAZE_H 13
#define MAZE_CELL_W 40
#define MAZE_CELL_H 40

enum APP_STATE {
  AS_NULL,
  AS_GEN_MAZE
};

struct app_state_functions {
  void (*init)(void * memory);
  void (*step)(void * memory, uint64_t * tksLag);
  void (*render)(void * memory, SDL_Renderer * renderer);
  void (*destroy)(void * memory);
};

struct memGenMaze {
  size_t size;
  uint8_t * maze_cells;
  struct {
    int x;
    int y;
  } maze_pos;
};

struct app_state {
  SDL_Window * window;
  SDL_Renderer * renderer;
  enum APP_STATE as;
  uint64_t tksNSStep;
  struct app_state_functions * asState;
  union {
    struct memGenMaze mg;
  } shared_memory;
};

// SDL management functions.

void vSetupSDL(struct app_state * as) {
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    SDL_Log("Error initializing SDL: %s\n", SDL_GetError());
    exit(EXIT_FAILURE);
  }

  SDL_SetAppMetadata(
    "Maze Generation",
    "0.0.1",
    "pro.rodolfo.mazegen"
  );

  if (!SDL_CreateWindowAndRenderer(
    "Maze Generation",
    MAZE_W * MAZE_CELL_W,
    MAZE_H * MAZE_CELL_H,
    0,
    &as->window,
    &as->renderer
  )) {
    SDL_Log("Error creating window and renderer: %s\n", SDL_GetError());
    exit(EXIT_FAILURE);
  }

  if (SDL_SetRenderVSync(as->renderer, 1)) {
    SDL_Log("VSync active.");
  }

  if (!SDL_SetRenderLogicalPresentation(
    as->renderer,
    MAZE_W * MAZE_CELL_W,
    MAZE_H * MAZE_CELL_H,
    SDL_LOGICAL_PRESENTATION_LETTERBOX
  )) {
    SDL_Log(
      "Error setting the logical presentation for renderer: %s",
      SDL_GetError()
    );
  }
}

void vDeleteSDL(struct app_state * as) {
  SDL_DestroyRenderer(as->renderer);
  SDL_DestroyWindow(as->window);
  SDL_Quit();
}

// Other SDL utility rendering functions.

void vRenderCircle(
  SDL_Renderer * const renderer,
  const float posx,
  const float posy,
  const float radius,
  const int segments,
  const SDL_FColor * const color
) {
  int num_vertices = segments + 1;
  SDL_Vertex * vertices = (SDL_Vertex *) malloc(
    sizeof(SDL_Vertex) * num_vertices
  );

  int num_indices = segments * 3;
  int * indices = (int *) malloc(sizeof(int) * num_indices);

  vertices[0].position.x = posx;
  vertices[0].position.y = posy;
  vertices[0].color = *color;

  for (int i = 0; i < segments; i++) {
    float theta = (2.0f * (float) M_PI * i) / segments;
    vertices[i + 1].position.x = posx + cosf(theta) * radius;
    vertices[i + 1].position.y = posy + sinf(theta) * radius;
    vertices[i + 1].color = *color;

    indices[i * 3 + 0] = 0;
    indices[i * 3 + 1] = i + 1;
    indices[i * 3 + 2] = ((i + 1) % segments) + 1;
  }

  SDL_RenderGeometry(
    renderer,
    NULL,
    vertices,
    num_vertices,
    indices,
    num_indices
  );

  free(indices);
  free(vertices);
}

// Maze generation functions.

void vGenMazeInit(void * memory) {
  struct memGenMaze * mg = (struct memGenMaze *) memory;
  // Divided by 2 because a cell info can fit into 4 bits (half a byte).
  mg->size = (MAZE_W * MAZE_H + 1) / 2;
  mg->maze_cells = (uint8_t *) malloc(sizeof(u_int8_t) * mg->size);

  for (int i = 0; i < mg->size; i++) {
    mg->maze_cells[i] = 0x00;
    // 0x00 means no visited
    // 0x01 means link to cell above
    // 0x02 means link to cell to the right
    // 0x04 means link to cell under
    // 0x08 means link to cell to the left
    // OR to create multiple links
  }

  mg->maze_pos.x = rand() % MAZE_W;
  mg->maze_pos.y = rand() % MAZE_H;
}

int vGenMazeUtilMove(struct memGenMaze * gm) {
  int dir = rand() % 4;

  switch (dir) {
    case 0: // Up
      if (gm->maze_pos.y > 0) gm->maze_pos.y--;
      break;
    case 1: // Right
      if (gm->maze_pos.x < MAZE_W - 1) gm->maze_pos.x++;
      break;
    case 2: // Down
      if (gm->maze_pos.y < MAZE_H - 1) gm->maze_pos.y++;
      break;
    case 3: // Left
      if (gm->maze_pos.x > 0) gm->maze_pos.x--;
      break;
  }

  return dir;
}

void vGenMazeUtilUpdateVisited(
  struct memGenMaze * gm,
  int posPrevX,
  int posPrevY,
  int dir
) {
  if (posPrevX == gm->maze_pos.x && posPrevY == gm->maze_pos.y) return;

  int indPrevCell  = MAZE_W * posPrevY + posPrevX;
  int indCurCell  = MAZE_W * gm->maze_pos.y + gm->maze_pos.x;
  
  uint8_t prevCell = gm->maze_cells[indPrevCell / 2];
  prevCell = indPrevCell % 2 == 0 ? prevCell & 0x0f : prevCell >> 4 & 0x0f;

  uint8_t curCell = gm->maze_cells[indCurCell / 2];
  curCell = indCurCell % 2 == 0 ? curCell & 0x0f : curCell >> 4 & 0x0f;

  if (curCell == 0x00) {
    switch (dir) {
      case 0: // moved up
        curCell  |= 0x04;
        prevCell |= 0x01;
        break;
      case 1: // moved right
        curCell  |= 0x08;
        prevCell |= 0x02;
        break;
      case 2: // moved down
        curCell  |= 0x01;
        prevCell |= 0x04;
        break;
      case 3: // moved left
        curCell  |= 0x02;
        prevCell |= 0x08;
        break;
    }

    if (indPrevCell % 2 != 0) prevCell <<= 4;
    if (indCurCell  % 2 != 0) curCell  <<= 4;

    gm->maze_cells[indPrevCell / 2] |= prevCell;
    gm->maze_cells[indCurCell  / 2] |= curCell;
  }
}

void vGenMazeStep(void * memory, uint64_t * tksLag) {
  struct memGenMaze * gm = (struct memGenMaze *) memory;
  while (*tksLag > 100000000ULL) {
    int posPrevX = gm->maze_pos.x;
    int posPrevY = gm->maze_pos.y;
    int dir = vGenMazeUtilMove(gm);
    vGenMazeUtilUpdateVisited(gm, posPrevX, posPrevY, dir);

    *tksLag -= 100000000ULL;
  }
}

void vGenMazeRender(void * memory, SDL_Renderer * renderer) {
  struct memGenMaze * gm = (struct memGenMaze *) memory;
  for (int i = 0; i < MAZE_W * MAZE_H; i++) {
    uint8_t cell_data;
    if (i % 2 == 0) {
      cell_data = gm->maze_cells[i / 2] & 0x0f;
    } else {
      cell_data = gm->maze_cells[i / 2] >> 4 & 0x0f;
    }

    int cell_pos_x = i % MAZE_W;
    int cell_pos_y = i / MAZE_W;

    if (cell_data != 0x00) {
      SDL_FRect rect;
      rect.x = cell_pos_x * MAZE_CELL_W + 1;
      rect.y = cell_pos_y * MAZE_CELL_H + 1;
      rect.w = MAZE_CELL_W - 2;
      rect.h = MAZE_CELL_H - 2;

      SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
      SDL_RenderFillRect(renderer, &rect);

      // Delete appropriate borders.
      if (cell_data & 0x01) {
        rect.y--;
        SDL_RenderFillRect(renderer, &rect);
        rect.y++;
      }

      if (cell_data & 0x02) {
        rect.x++;
        SDL_RenderFillRect(renderer, &rect);
        rect.x--;
      }

      if (cell_data & 0x04) {
        rect.y++;
        SDL_RenderFillRect(renderer, &rect);
        rect.y--;
      }

      if (cell_data & 0x08) {
        rect.x--;
        SDL_RenderFillRect(renderer, &rect);
        rect.x++;
      }
    }
  }

  SDL_FColor colorCircle;
  colorCircle.r = 0.0f;
  colorCircle.g = 0.0f;
  colorCircle.b = 0.7f;
  colorCircle.a = 1.0f;
  vRenderCircle(
    renderer,
    MAZE_CELL_W * gm->maze_pos.x + MAZE_CELL_W / 2,
    MAZE_CELL_H * gm->maze_pos.y + MAZE_CELL_H / 2,
    6.0f,
    14,
    &colorCircle
  );
}

void vGenMazeDestroy(void * memory) {
  struct memGenMaze * mg = (struct memGenMaze *) memory;
  free(mg->maze_cells);
}

// App management functions.

void vProcessEvents(struct app_state * as, bool * running) {
  SDL_Event event;
  while (SDL_PollEvent(&event)) {
    if (event.type == SDL_EVENT_QUIT) {
      *running = false;
    }
  }
}

void vRender(struct app_state * as) {
  SDL_SetRenderDrawColor(as->renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
  SDL_RenderClear(as->renderer);
  as->asState->render(&as->shared_memory, as->renderer);
  SDL_RenderPresent(as->renderer);
}

// Main driver.

int main(int argc, char * argv[]) {
  srand(time(NULL));

  struct app_state * as = (struct app_state *) malloc(
    sizeof(struct app_state)
  ); as->as = AS_NULL;

  struct app_state_functions maze_generation;
  maze_generation.init    = vGenMazeInit;
  maze_generation.step    = vGenMazeStep;
  maze_generation.render  = vGenMazeRender;
  maze_generation.destroy = vGenMazeDestroy;

  as->as = AS_GEN_MAZE;
  as->asState = &maze_generation;

  vSetupSDL(as);
  as->asState->init((void *) &as->shared_memory);

  uint64_t tksLast = SDL_GetTicksNS();
  uint64_t tksLag  = 0;
  uint64_t tksNow  = tksLast, tksElapsed = 0;

  bool running = true;
  while (running) {
    tksNow     = SDL_GetTicksNS();
    tksElapsed = tksNow - tksLast;
    tksLast    = tksNow;
    tksLag    += tksElapsed;

    vProcessEvents(as, &running);
    as->asState->step((void *) &as->shared_memory, &tksLag);
    vRender(as);
  }

  as->asState->destroy((void *) &as->shared_memory); as->as = AS_NULL;
  vDeleteSDL(as);
  free(as);

  // printf("pid: %d\n", getpid()); fflush(stdout); // For `leaks <pid>`
  // sleep(300);

  return EXIT_SUCCESS;
}