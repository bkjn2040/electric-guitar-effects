#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <signal.h>
#include <jack/jack.h>

jack_port_t *input_port;
jack_port_t *output_port;
jack_client_t *client;

/**
 * The Process Callback:
 * This is what JACK calls every time it has a new buffer of audio.
 */
int process(jack_nframes_t nframes, void *arg) {
    float *in = (float *)jack_port_get_buffer(input_port, nframes);
    float *out = (float *)jack_port_get_buffer(output_port, nframes);

    for (int i = 0; i < nframes; i++) {
        // Basic "Passthrough" - Your DSP logic goes here!
        out[i] = in[i];
    }
    return 0;
}

/**
 * Cleanup function to shut down JACK gracefully
 */
void shutdown_jack(int sig) {
    printf("\nShutting down...\n");
    jack_client_close(client);
    exit(0);
}

int main(int argc, char *argv[]) {
    const char *client_name = "nix_guitar_fx";
    jack_options_t options = JackNullOption;
    jack_status_t status;

    // 1. Open the client
    client = jack_client_open(client_name, options, &status);
    if (client == NULL) {
        fprintf(stderr, "jack_client_open() failed, status = 0x%2.0x\n", status);
        return 1;
    }

    // 2. Register the process callback
    jack_set_process_callback(client, process, 0);

    // 3. Create one input port and one output port
    input_port = jack_port_register(client, "input", JACK_DEFAULT_AUDIO_TYPE, JackPortIsInput, 0);
    output_port = jack_port_register(client, "output", JACK_DEFAULT_AUDIO_TYPE, JackPortIsOutput, 0);

    if ((input_port == NULL) || (output_port == NULL)) {
        fprintf(stderr, "Could not create ports\n");
        return 1;
    }

    // 4. Tell JACK we are ready to start processing
    if (jack_activate(client)) {
        fprintf(stderr, "Cannot activate client\n");
        return 1;
    }

    printf("JACK client active as '%s'.\n", client_name);
    printf("Connect your ports in QjackCtl and play!\n");
    printf("Press Ctrl+C to stop.\n");

    // 5. Handle Ctrl+C for a clean exit
    signal(SIGINT, shutdown_jack);

    // 6. Keep the main thread alive while the process thread runs in the background
    while (1) {
        sleep(1);
    }

    return 0;
}
