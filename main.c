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
#define SCOPE_SIZE 1024 // Number of samples visualized on screen

// --- Visualization "Bridge" ---
// This is the shared data between the JACK thread and the SDL thread.
// Using a simple static array here. For robust apps, use a ring buffer.
float scope_buffer[SCOPE_SIZE];
jack_port_t *input_port;
jack_port_t *output_port;
jack_client_t *client;

// --- JACK Process Callback ---
// Runs in a high-priority, real-time thread. DO NOT CALL SDL FUNCTIONS HERE.
int process(jack_nframes_t nframes, void *arg) {
    float *in = (float *)jack_port_get_buffer(input_port, nframes);
    float *out = (float *)jack_port_get_buffer(output_port, nframes);

    // 1. "Bridge" Handoff: Capture a snapshot for visualization.
    // We only capture what fits in the scope window. This decouples timing.
    if (nframes >= SCOPE_SIZE) {
        // Option A: If JACK buffer is large enough, copy just a segment.
        memcpy(scope_buffer, in, SCOPE_SIZE * sizeof(float));
    } else {
        // Option B: If JACK buffer is smaller than scope, shifting is needed.
        // For simplicity in this example, we just copy the first available samples.
        // The wave might look "jumpy" without a trigger mechanism (ref. Q#10).
        memcpy(scope_buffer, in, nframes * sizeof(float));
    }

    // 2. Passthrough (Optional DSP here: out[i] = in[i] * distortion;)
    memcpy(out, in, nframes * sizeof(float));

    return 0;
}

// --- SDL Visualization Function ---
// Runs on the main thread (around 60 times per second).
void draw_oscilloscope(SDL_Renderer *renderer, float *buffer, int size) {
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

// Cleanup JACK gracefully
void shutdown_jack(int sig) {
    if (client) {
        printf("\nShutting down JACK...\n");
        jack_client_close(client);
    }
    exit(0);
}

// --- Main Function (SDL Initialization & Control Loop) ---
int main(int argc, char *argv[]) {
    signal(SIGINT, shutdown_jack); // Handle Ctrl+C

    // --- 1. Initialize JACK ---
    const char *client_name = "sdl_viz";
    jack_options_t options = JackNullOption;
    jack_status_t status;

    client = jack_client_open(client_name, options, &status);
    if (!client) {
        fprintf(stderr, "jack_client_open() failed, status = 0x%2.0x\n", status);
        if (status & JackServerFailed) fprintf(stderr, "Unable to connect to JACK server\n");
        return 1;
    }

    // Register callbacks and ports
    jack_set_process_callback(client, process, 0);
    input_port = jack_port_register(client, "input", JACK_DEFAULT_AUDIO_TYPE, JackPortIsInput, 0);
    output_port = jack_port_register(client, "output", JACK_DEFAULT_AUDIO_TYPE, JackPortIsOutput, 0);

    // Initial clear of the visualization buffer
    memset(scope_buffer, 0, SCOPE_SIZE * sizeof(float));

    // Activate the client
    if (jack_activate(client)) {
        fprintf(stderr, "Cannot activate client\n");
        return 1;
    }
    printf("JACK client active: '%s'. Connect ports in QjackCtl/Helvum.\n", client_name);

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
        draw_oscilloscope(renderer, scope_buffer, SCOPE_SIZE);

        // We use SDL_RENDERER_PRESENTVSYNC, so we don't need a manual SDL_Delay here.
    }

    // --- 4. Cleanup & Exit ---
    printf("Cleaning up SDL...\n");
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    jack_client_close(client);

    return 0;
}
