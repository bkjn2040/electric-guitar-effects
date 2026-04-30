#pragma once

#include <jack/jack.h>

#define SCOPE_SIZE 1024 // Number of samples visualized on screen

typedef enum {
  BACKEND_JACK,
  BACKEND_ALSA
} backend_type;

struct buffer_t {
  float* buffer;
  size_t size;
};

struct process_args_t {
  jack_port_t* input_port;
  jack_port_t* output_port;
  struct buffer_t* buffer;
}
;
struct client_t {
  void* handle;
  void* input_port;
  void* output_port;

  backend_type type;
  unsigned int sample_rate;
  unsigned int buffer_size;

  int (*start)(struct client_t* self);
  int (*stop)(struct client_t* self);
  int (*register_process)(struct client_t* self, struct process_args_t* args, struct buffer_t* buffer);
};

int init_jack_client(struct client_t* client, const char* name);

