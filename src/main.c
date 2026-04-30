#include "dsp.h"

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <signal.h>
#include <string.h> // For memcpy
#include <math.h>   // For log10 (clipping indicator)

#include <jack/jack.h>
#include <SDL2/SDL.h>

// --- Configuration ---
#define WIN_WIDTH  1024
#define WIN_HEIGHT 600
#define CLIENT_NAME "sdl_viz"

int init_buffer(struct buffer_t* buffer, size_t size) {
  buffer->buffer = calloc(size, sizeof(float));
  buffer->size = size;
  
  return 0;
}

// --- SDL Visualization Function ---
// Runs on the main thread (around 60 times per second).
void draw_oscilloscope(SDL_Renderer* renderer, float* buffer, int size) {
  // 1. Clear screen (Black)
  SDL_SetRenderDrawColor(renderer, 10, 10, 10, 255);
  SDL_RenderClear(renderer);

  // 2. Draw Centerline (Gray)
  SDL_SetRenderDrawColor(renderer, 60, 60, 60, 255);
  SDL_RenderDrawLine(renderer, 0, WIN_HEIGHT / 2, WIN_WIDTH, WIN_HEIGHT / 2);

  // 3. Draw the Waveform (Cyan/Green)
  SDL_SetRenderDrawColor(renderer, 0, 255, 200, 255);

  int mid_y = WIN_HEIGHT / 2;
  float max_v = 1.0f; // Expected max audio value (-1.0 to 1.0)
  int step_x = WIN_WIDTH / (size - 1); // How many pixels per sample on X

  // Iterate through the visualization buffer and draw lines
  for (int i = 0; i < size - 1; i++) {
    // Normalize coordinates from sample space (-1.0 to 1.0) to pixel space (0 to WIN_HEIGHT)
    // Note: Y-axis in SDL is inverted (0 is top).
    int y1 = mid_y - (int)(buffer[i] * mid_y * max_v);
    int y2 = mid_y - (int)(buffer[i+1] * mid_y * max_v);

    // Map sample index to X pixel
    int x1 = (int)((float)i / (size - 1) * WIN_WIDTH);
    int x2 = (int)((float)(i + 1) / (size - 1) * WIN_WIDTH);

    SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
  }

  // 4. Update Screen
  SDL_RenderPresent(renderer);
}

// --- Main Function (SDL Initialization & Control Loop) ---
int main(int argc, char *argv[]) {
  // --- 1. Initialize JACK ---
  struct client_t client = {0};
  if (init_jack_client(&client, CLIENT_NAME) < 0) {
    return 1;
  }

  struct buffer_t buffer = {0};
  init_buffer(&buffer, SCOPE_SIZE);

  struct process_args_t args = {0};
  if (client.register_process(&client, &args, &buffer) < 0) {
    return 1;
  }
 
  // Start client
  if (client.start(&client) < 0) {
    return 1;
  }

  printf("JACK client active: '%s'. Connect ports in QjackCtl/Helvum.\n", CLIENT_NAME);

  // --- 2. Initialize SDL2 ---
  if (SDL_Init(SDL_INIT_VIDEO) < 0) {
    fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
    return 1;
  }

  SDL_Window *window = SDL_CreateWindow("DSP Time-Domain Scope",
                                        SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                                        WIN_WIDTH, WIN_HEIGHT, SDL_WINDOW_SHOWN);
  if (!window) return 1;

  SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
  if (!renderer) return 1;

  // --- 3. SDL Application Loop ---
  SDL_Event e;
  int quit = 0;
  while (!quit) {
    // Handle OS Events (KeyPress, Quit)
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_QUIT) quit = 1;
      if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) quit = 1;
    }

    // Draw the visualization (using the data dropped off by the JACK thread)
    draw_oscilloscope(renderer, buffer.buffer, buffer.size);

    // We use SDL_RENDERER_PRESENTVSYNC, so we don't need a manual SDL_Delay here.
  }

  // --- 4. Cleanup & Exit ---
  printf("Cleaning up SDL...\n");
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  jack_client_close(client.handle);

  return 0;
}
