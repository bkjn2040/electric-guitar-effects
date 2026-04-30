#include "dsp.h"

#include <stdio.h>
#include <string.h>

#include <jack/jack.h>

const char* jack_status_to_str(jack_status_t status) {
  static char buffer[256];
  buffer[0] = '\0';

  struct { jack_status_t bit; const char* msg; } map[] = {
    { JackFailure,       "JackFailure"       },
    { JackInvalidOption, "JackInvalidOption" },
    { JackNameNotUnique, "JackNameNotUnique" },
    { JackServerStarted, "JackServerStarted" },
    { JackServerFailed,  "JackServerFailed"  },
    { JackServerError,   "JackServerError"   },
    { JackNoSuchClient,  "JackNoSuchClient"  },
    { JackLoadFailure,   "JackLoadFailure"   },
    { JackInitFailure,   "JackInitFailure"   },
    { JackShmFailure,    "JackShmFailure"    },
    { JackVersionError,  "JackVersionError"  },
    { JackBackendError,  "JackBackendError"  },
    { JackClientZombie,  "JackClientZombie"  }
  };

  for (int i = 0; map[i].msg != NULL; ++i) {
    if (status & map[i].bit) {
      if (buffer[0] != '\0') {
        strcat(buffer, ", ");
      }
      strcat(buffer, map[i].msg);
    }
  }

  return buffer[0] == '\0' ? "Success" : buffer;
}

int start_jack_client(struct client_t* self) {
  jack_client_t* jack_client = (jack_client_t*)self->handle;

  int error = jack_activate(jack_client);
  if (error) {
    fprintf(stderr, "Failed to activate JACK client (ERR %d)\n", error);
    return error;
  }

  return 0;
}

int process(jack_nframes_t nframes, void *arg) {
  struct process_args_t* proc_args = (struct process_args_t*)arg;

  float* in = (float*)jack_port_get_buffer(proc_args->input_port, nframes);
  float* out = (float*)jack_port_get_buffer(proc_args->output_port, nframes);

  // 1. "Bridge" Handoff: Capture a snapshot for visualization.
  // We only capture what fits in the scope window. This decouples timing.
  if (nframes >= proc_args->buffer->size) {
    // Option A: If JACK buffer is large enough, copy just a segment.
    memcpy(proc_args->buffer->buffer, in, proc_args->buffer->size * sizeof(float));
  } else {
    // Option B: If JACK buffer is smaller than scope, shifting is needed.
    // For simplicity in this example, we just copy the first available samples.
    // The wave might look "jumpy" without a trigger mechanism (ref. Q#10).
    memcpy(proc_args->buffer->buffer, in, nframes * sizeof(float));
  }

  // 2. Passthrough (Optional DSP here: out[i] = in[i] * distortion;)
  memcpy(out, in, nframes * sizeof(float));

  return 0;
}

int register_process(struct client_t* self, struct process_args_t* args, struct buffer_t* buffer) {
  args->input_port = (jack_port_t*)self->input_port;
  args->output_port = (jack_port_t*)self->output_port;
  args->buffer = buffer;

  jack_set_process_callback(self->handle, process, args);

  return 0;
}

int init_jack_client(struct client_t* client, const char* name) {
  jack_options_t options = JackNullOption;
  jack_status_t status;

  jack_client_t* jack_client = jack_client_open(name, options, &status);
  if (!jack_client) {
    fprintf(stderr, "Failed to open JACK client: %s\n", jack_status_to_str(status));
    return -1;
  }

  client->handle = jack_client;
  client->type = BACKEND_JACK;
  client->sample_rate = jack_get_sample_rate(jack_client);
  client->buffer_size = jack_get_buffer_size(jack_client);

  client->input_port = jack_port_register(client->handle, "input", JACK_DEFAULT_AUDIO_TYPE, JackPortIsInput, 0);
  client->output_port = jack_port_register(client->handle, "output", JACK_DEFAULT_AUDIO_TYPE, JackPortIsOutput, 0);

  client->start = start_jack_client;
  client->register_process = register_process;
  client->stop = NULL;

  return 0;
}

