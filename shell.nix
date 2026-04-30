{ pkgs ? import <nixpkgs> {} }:

pkgs.mkShell {
  buildInputs = with pkgs; [
    # Compiler and Build Tools
    gcc
    gnumake
    pkg-config

    # Audio Libraries
    libjack2

    # Graphics Libraries
    SDL2
    
    # Optional: Useful for debugging/testing
    jack2
    qjackctl
    alsa-utils

    # Debugger
    gdb
  ];

  shellHook = ''
    echo "--- JACK DSP Development Environment ---"
    echo "Libraries loaded: jack2"
    echo "Use 'gcc -o pedal main.c $(pkg-config --cflags --libs jack)' to compile."
  '';
}
