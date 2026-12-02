# How v-sync works in GAV

GAV draws the game into `screen`, a canvas in memory. The v-sync change gives GAV a way to send that finished picture through an SDL renderer. When GAV presents a frame through that renderer, the main loop skips its own sleep for that iteration.

```mermaid
flowchart LR
    Draw["Draw game into screen"] --> Choice{"Renderer available?"}
    Choice -->|Yes| Upload["Upload canvas to texture"]
    Upload --> Copy["Copy texture to renderer output"]
    Copy --> Present["Call SDL_RenderPresent"]
    Present --> Flag["Set syncedFramePresented to true"]
    Choice -->|No| Surface["Scale to window surface"]
    Surface --> Update["Call SDL_UpdateWindowSurface"]
```

The canvas is already complete when GAV calls `SDL_RenderPresent`. The display driver may wait or queue the picture at that point. The flag records that GAV used the v-sync renderer. It carries no timing data.

## Store and clean up the renderer

These lines are in `globals.cpp`.

| Line | What it does |
| --- | --- |
| `static SDL_Renderer *renderer = NULL;` | Stores GAV's renderer. A null pointer selects the window-surface path. |
| `static SDL_Texture *frameTexture = NULL;` | Stores the texture that receives the finished canvas. |
| `static bool syncedFramePresented = false;` | Starts the presentation flag at false. |
| `static void destroyRenderer() {` | Defines a cleanup function for this file. |
| `if (renderer)` | Checks whether there is a renderer to destroy. |
| `SDL_DestroyRenderer(renderer);` | Releases the renderer and the textures that belong to it. |
| `renderer = NULL;` | Clears the renderer pointer. |
| `frameTexture = NULL;` | Clears the pointer to the released texture. |

## Set up v-sync when the window opens

These lines run in `updateVideoMode()` when GAV creates its window.

| Line | What it does |
| --- | --- |
| `// Keep the surface path ...` | Documents the fallback for drivers without an accelerated v-sync renderer. |
| `if (SDL_GetHintBoolean(SDL_HINT_RENDER_VSYNC, SDL_TRUE)) {` | Tries v-sync by default. Start GAV with `SDL_RENDER_VSYNC=0` to skip this block. |
| `renderer = SDL_CreateRenderer(window, -1,` | Creates a renderer for the window. The value `-1` lets SDL choose the driver. |
| `SDL_RENDERER_ACCELERATED \| SDL_RENDERER_PRESENTVSYNC);` | Requests hardware acceleration and v-sync. |
| `if (renderer) {` | Continues if SDL created a renderer. |
| `SDL_RendererInfo info;` | Makes space for the details SDL reports about the renderer. |
| `if (SDL_GetRendererInfo(renderer, &info) != 0 \|\|` | Checks whether SDL failed to provide these details. |
| `!(info.flags & SDL_RENDERER_PRESENTVSYNC))` | Also checks whether the renderer lacks the reported v-sync flag. |
| `destroyRenderer();` | Releases the renderer if either check fails. |
| `else` | Selects the case where both checks passed. |
| `atexit(destroyRenderer);` | Registers cleanup for program exit. |

## Make a texture that matches the canvas

This block runs when GAV creates the canvas or changes its size.

| Line | What it does |
| --- | --- |
| `if (renderer) {` | Creates a texture only when GAV has a renderer. |
| `if (frameTexture)` | Checks for an existing texture. |
| `SDL_DestroyTexture(frameTexture);` | Releases the old texture. |
| `frameTexture = SDL_CreateTexture(renderer, screen->format->format,` | Requests a new texture with the canvas pixel format. |
| `SDL_TEXTUREACCESS_STREAMING, screen->w, screen->h);` | Sets the canvas width and height and marks the texture for frequent updates. |
| `if (!frameTexture)` | Checks whether texture creation failed. |
| `destroyRenderer();` | Releases the renderer so the next draw uses the window surface. |

## Show the finished picture

These lines run at the top of `presentScreen()`.

| Line | What it does |
| --- | --- |
| `if (renderer) {` | Selects the renderer path when available. |
| `if (SDL_UpdateTexture(frameTexture, NULL, screen->pixels, screen->pitch) != 0 \|\|` | Uploads the whole canvas. The pitch is the number of bytes from the start of one row to the start of the next. |
| `SDL_RenderCopy(renderer, frameTexture, NULL, NULL) != 0) {` | Copies the full texture to the renderer output. The condition catches errors from either operation. |
| `fprintf(stderr, ...); exit(1);` | Prints the SDL error and exits if the upload or copy fails. |
| `SDL_RenderPresent(renderer);` | Hands the picture to SDL for presentation. This is where v-sync can cause a wait. |
| `syncedFramePresented = true;` | Records that the renderer path presented a frame. |
| `return;` | Leaves the function before the window-surface code. |

## Use the flag once

```mermaid
flowchart TD
    End["End of main loop iteration"] --> Take["Read flag and clear it"]
    Take --> Synced{"Was the flag true?"}
    Synced -->|Yes| Next["Start next iteration"]
    Synced -->|No| Budget{"Time left in frame budget?"}
    Budget -->|Yes| Sleep["Sleep for remaining time"]
    Sleep --> Next
    Budget -->|No| Next
```

| File and line | What it does |
| --- | --- |
| `globals.cpp` · `bool takeSyncedFramePresented() {` | Defines the function that reads and clears the flag. |
| `bool presented = syncedFramePresented;` | Saves the current flag. |
| `syncedFramePresented = false;` | Clears it so the next iteration starts with a fresh flag. |
| `return presented;` | Gives the saved value to the caller. |
| `globals.h` · `bool takeSyncedFramePresented();` | Makes the function available to the main loop. |
| `AutomaMainLoop.cpp` · `// V-sync paces iterations that present. ...` | Describes when the software timer applies. |
| `bool syncedFrame = takeSyncedFramePresented();` | Reads and clears the flag at the end of the iteration. |
| `if (!syncedFrame && workMilliseconds < frameMilliseconds)` | Allows `SDL_Delay` when the flag was false and the iteration has time left in its budget. |

For example, if loop 1 presents through v-sync, it reads true, clears the flag, and skips the sleep. If loop 2 skips drawing, the flag stays false. With a 17 ms budget and 4 ms of work, loop 2 can sleep for the remaining 13 ms.
