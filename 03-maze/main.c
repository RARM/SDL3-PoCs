#include <stdbool.h>
#include <stdlib.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

// App definitions.

#define MAZE_W 26
#define MAZE_H 26
#define MAZE_CELL_W 20
#define MAZE_CELL_H 20

enum APP_STATE {
  AS_NULL,
  AS_GEN_MAZE
};

struct app_state_functions {
  uint64_t (*init)(void * memory);
  void (*step)(void * memory);
  void (*render)(void * memory);
  void (*destroy)(void * memory);
};

struct memGenMaze {
  size_t size;
  uint8_t * maze_cells;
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

// Maze generation functions.

uint64_t vGenMazeInit(void * memory) {
  struct memGenMaze * mg = (struct memGenMaze *) memory;
  // Divided by 2 because a cell info can fit into 4 bits (half a byte).
  mg->size = (MAZE_W / 2) * MAZE_H;
  mg->maze_cells = (uint8_t *) malloc(sizeof(u_int8_t) * mg->size);

  for (int i = 0; i < mg->size; i++) {
    mg->maze_cells[i] = 0;
  }

  return 1000000000ULL; // Update every second.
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
  SDL_RenderPresent(as->renderer);
}

void vProcessSteps(struct app_state * as, uint64_t * tksLag) {
  while (*tksLag > as->tksNSStep) {

    *tksLag -= as->tksNSStep;
  }
}

// Main driver.

int main(int argc, char * argv[]) {
  struct app_state * as = (struct app_state *) malloc(
    sizeof(struct app_state)
  ); as->as = AS_NULL;

  struct app_state_functions maze_generation;
  maze_generation.init    = vGenMazeInit;
  maze_generation.step    = NULL;
  maze_generation.render  = NULL;
  maze_generation.destroy = vGenMazeDestroy;

  as->as = AS_GEN_MAZE;
  as->asState = &maze_generation;
  
  vSetupSDL(as);
  as->asState->init((void *) &as->shared_memory.mg);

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
    // vProcessSteps(as, &tksLag);
    vRender(as);
  }
  
  as->asState->destroy((void *) &as->shared_memory.mg); as->as = AS_NULL;
  vDeleteSDL(as);
  free(as);
  return EXIT_SUCCESS;
}