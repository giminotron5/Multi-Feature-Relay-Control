# Relay Controller - Mock ESP Web UI

This folder is a desktop-only preview of the web interface from
Multi_Feature_Relay_Control.ino.

No Arduino, ESP-01, Wi-Fi or web server is required.

## Run

Simplest method:
1. Open `index.html` in Chrome/Edge/Firefox.
2. Click the relay buttons.
3. Use ALL ON / ALL OFF.
4. Edit `style.css` and refresh the browser to redesign the UI.
5. Edit `script.js` if you want to change the UI behavior.

## Relay count

In `script.js`:

    const n = 9;

Change 9 to 1..9 to preview a different number of relays.

## How the Mock works

The real ESP code provides:

    GET /api/state
    GET /relay?ch=1&state=1
    GET /all?state=1

The mock replaces those HTTP requests with local JavaScript functions
inside `MockESP`.

This means the UI can be developed without hardware.

## Moving the final design back into the Arduino

When the design is finished, the files can be converted back into:

    HTML_HEAD
    HTML_SCRIPT_PREFIX
    HTML_SCRIPT_SUFFIX

The cleanest long-term approach is to keep the web UI as separate
HTML/CSS/JS source files and use a small build script to generate
the Arduino PROGMEM strings automatically.
