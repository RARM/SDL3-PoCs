#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

struct obj_elems_s {
  float posx;
  float posy;
  float width;
  float height;
  struct obj_elems_s * next;
};

#define M_CLEAR 0x00
#define M_UP    0X01
#define M_RIGHT 0X02
#define M_DOWN  0X04
#define M_LEFT  0X08

#define NS_PER_UPDATE 1000000ULL

struct appstate {
  SDL_Window * window;
  SDL_Renderer * renderer;
  uint8_t move;
  struct obj_elems_s * objs;
};

struct appstate * setup() {
  SDL_Log("Program started.\n");
  
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    SDL_Log("Error starting SDL video system: %s\n", SDL_GetError());
    exit(EXIT_FAILURE);
  }

  struct appstate * app = (struct appstate *) malloc(sizeof(struct appstate));
  app->move = M_CLEAR;

  if (!SDL_CreateWindowAndRenderer(
    "Simple Controls",
    600,
    300,
    0,
    &app->window,
    &app->renderer
  )) {
    SDL_Log("Error creating window and renderer: %s\n", SDL_GetError());
    exit(EXIT_FAILURE);
  }

  app->objs = (struct obj_elems_s *) malloc(sizeof(struct obj_elems_s));
  app->objs->next = NULL;
  app->objs->posx = 0.0f;
  app->objs->posy = 0.0f;
  app->objs->width  = 10.0f;
  app->objs->height = 10.0f;

  return app;
}

void process_input(struct appstate * app, SDL_Event * ev, char * c) {
  switch (ev->key.key) {
  case SDLK_UP:
  case SDLK_W:
    if (ev->type == SDL_EVENT_KEY_DOWN)
      app->move |= M_UP;
    else if (ev->type == SDL_EVENT_KEY_UP)
      app->move &= ~M_UP;
    *c = 'W';
    break;

  case SDLK_RIGHT:
  case SDLK_D:
    if (ev->type == SDL_EVENT_KEY_DOWN)
      app->move |= M_RIGHT;
    else if (ev->type == SDL_EVENT_KEY_UP)
      app->move &= ~M_RIGHT;
    *c = 'D';
    break;
  
  case SDLK_DOWN:
  case SDLK_S:
    if (ev->type == SDL_EVENT_KEY_DOWN)
      app->move |= M_DOWN;
    else if (ev->type == SDL_EVENT_KEY_UP)
      app->move &= ~M_DOWN;
    *c = 'S';
    break;

  case SDLK_LEFT:
  case SDLK_A:
    if (ev->type == SDL_EVENT_KEY_DOWN)
      app->move |= M_LEFT;
    else if (ev->type == SDL_EVENT_KEY_UP)
      app->move &= ~M_LEFT;
    *c = 'A';
    break;
  
  default:
    break;
  }
}

void update_appstate(struct appstate * app, float dt) {
  const float vel = 250.0f;
  float velx = 0.0f, vely = 0.0f;
  
  if ((app->move & M_UP) == M_UP) {
    vely -= vel;
  } else if ((app->move & M_DOWN) == M_DOWN) {
    vely += vel;
  }

  if ((app->move & M_LEFT) == M_LEFT) {
    velx -= vel;
  } else if ((app->move & M_RIGHT) == M_RIGHT) {
    velx += vel;
  }

  app->objs->posx += velx * dt;
  app->objs->posy += vely * dt;

  // Some basic collision.
  if (app->objs->posx < 0.0f) app->objs->posx = 0.0f;
  
  if (app->objs->posx + app->objs->width > 600.0f)
    app->objs->posx = 600.0f - app->objs->width;
  
  if (app->objs->posy < 0.0f) app->objs->posy = 0.0f;

  if (app->objs->posy + app->objs->height > 300.0f)
    app->objs->posy = 300.0f - app->objs->height;
}

void render(struct appstate * app) {
  SDL_SetRenderDrawColor(app->renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
  SDL_RenderClear(app->renderer);

  SDL_SetRenderDrawColor(app->renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
  SDL_FRect rect;
  rect.x = app->objs->posx;
  rect.y = app->objs->posy;
  rect.w = app->objs->width;
  rect.h = app->objs->height;
  SDL_RenderFillRect(app->renderer, &rect);

  SDL_RenderPresent(app->renderer);
}

int main(int argc, char * argv[]) {
  atexit(SDL_Quit);
  struct appstate * app = setup();
  uint64_t last = SDL_GetTicksNS();
  uint64_t now, dur, lag = 0;
  char charmov = ' ';

  uint64_t frames_counter = 0;
  uint64_t printf_counter = 0;

  bool running = true;
  while (running) {
    // Get FPS.
    now = SDL_GetTicksNS();
    dur = now - last;
    lag += dur;
    printf_counter += dur;
    last = now;
    
    frames_counter++;
    if (printf_counter >= 1000000000ULL) {
      printf(
        "FPS: %-20" PRIu64" K: %c "
        " N: %-20" PRIu64 " M: %-20" PRIu64 "\r",
        frames_counter, charmov, dur, dur / 1000000
      );
      fflush(stdout);

      frames_counter = 0;
      printf_counter %= 1000000000ULL;
    }
    

    // Process input.
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
      if (ev.type == SDL_EVENT_QUIT) {
        running = false;
      } else if (
        ev.type == SDL_EVENT_KEY_DOWN || ev.type == SDL_EVENT_KEY_UP
      ) {
        process_input(app, &ev, &charmov);
      }
    }

    // Update state.
    while (lag >= NS_PER_UPDATE) {
      float s_per_update = (float) NS_PER_UPDATE / 1e9f;
      update_appstate(app, s_per_update);
      lag -= NS_PER_UPDATE;
    }

    render(app);
  }

  printf("\n");

  SDL_DestroyRenderer(app->renderer);
  SDL_DestroyWindow(app->window);
  free(app->objs);
  free(app);
  return EXIT_SUCCESS;
}