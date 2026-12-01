#include <stdbool.h>
#include <stdlib.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

int main(int argc, char * argv[]) {
  SDL_SetAppMetadata(
    "SDL Experiment 1",
    "0.0.1",
    "pro.rodolfo.sdlexp1"
  );
  
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    SDL_Log("Error initializing SDL: %s\n", SDL_GetError());
    exit(EXIT_FAILURE);
  }

  SDL_Window * window;
  SDL_Renderer * renderer;

  if (!SDL_CreateWindowAndRenderer(
    "SDL Experiment 1",
    128,
    64,
    0,
    &window,
    &renderer
  )) {
      SDL_Log("Error creating window and renderer: %s\n", SDL_GetError());
      exit(EXIT_FAILURE);
  }

  SDL_SetRenderLogicalPresentation(
    renderer, 128, 64, SDL_LOGICAL_PRESENTATION_LETTERBOX
  );

  bool running = true;
  while (running) {
    // Process input.
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
      if (ev.type == SDL_EVENT_QUIT) {
        running = false;
      }
    }

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);

    SDL_FRect rect;
    rect.x = 0.0f;
    rect.y = 0.0f;
    rect.w = 40.0f;
    rect.h = 40.0f;

    SDL_RenderFillRect(renderer, &rect);

    SDL_RenderPresent(renderer);
  }

  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  
  return EXIT_SUCCESS;
}