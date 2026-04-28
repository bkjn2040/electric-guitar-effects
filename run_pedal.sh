#!/usr/bin/env bash

# --- Configuration ---
APP_NAME="guitar_fx"
CLIENT_NAME="sdl_viz" # This must match client_name in your C code
SOURCE="alsa_input.usb-Focusrite_Scarlett_2i2_4th_Gen_S2BAAYC3404F3D-00.analog-surround-40:capture_FR"
TARGET="alsa_output.usb-Focusrite_Scarlett_2i2_4th_Gen_S2BAAYC3404F3D-00.analog-stereo"
BUFFER_SIZE=128
SAMPLE_RATE=48000

# 1. Compile the latest version
echo "🔨 Compiling..."
make

if [ $? -ne 0 ]; then
    echo "❌ Compilation failed. Check your C code."
    exit 1
fi

# 2. Run the application with specific latency
# Using PIPEWIRE_LATENCY forces the buffer size regardless of system defaults.
# echo "🚀 Starting $APP_NAME with buffer $BUFFER_SIZE..."
echo "🚀 Starting $APP_NAME..."
# PIPEWIRE_LATENCY="$BUFFER_SIZE/$SAMPLE_RATE" ./$APP_NAME &
./build/$APP_NAME &

# 3. Wait a moment for the JACK ports to actually appear
sleep 1.5

# 4. Connect the ports
echo "🔌 Patching cables..."

# Input: Connect System (Guitar) to App
pw-link "$SOURCE" "$CLIENT_NAME:input" 

# Output: Connect App to System (Speakers/Headphones)
pw-link "$CLIENT_NAME:output" "$TARGET:playback_FL" 
pw-link "$CLIENT_NAME:output" "$TARGET:playback_FR" 

echo "✅ Ready! Play your guitar."

# 5. Bring the app to the foreground so you can see logs/errors
wait $!
