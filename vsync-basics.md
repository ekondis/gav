# GAV graphics basics

GAV makes one picture of the game at a time. A picture can include the court, players, ball, and score. GAV calls this picture a **frame**.

| Term | Meaning in GAV |
| --- | --- |
| **Canvas** | The memory where GAV draws the frame. In the code, `screen` is an SDL surface that holds these pixels. |
| **Texture** | A copy of the canvas pixels that the SDL renderer can use. GAV uploads the new pixels to the same texture each frame while the canvas size stays the same. |
| **Renderer** | The SDL object that draws the texture into the window's next picture and asks for that picture to be shown. It can scale the texture to fit the window. |
| **Graphics driver** | The software that SDL uses, through its graphics backend, to work with the graphics hardware. It helps send the picture to the display. A desktop compositor can also take part. |
| **Window** | The area where the operating system shows GAV. For example, a 640 × 400 canvas can fill a larger window. |
| **Display refresh** | One cycle in which the monitor shows a picture. At 60 Hz, a refresh cycle takes about 16.7 ms. |
| **V-sync** | A setting that asks the graphics system to time presentation with display refresh. This helps prevent tearing, where parts of two frames appear together. |

## Follow one frame

```mermaid
sequenceDiagram
    participant G as GAV
    participant C as Canvas
    participant T as Texture
    participant R as SDL renderer
    participant D as Graphics system
    participant M as Display

    G->>C: Draw the court, players, and ball
    G->>R: Upload pixels with SDL_UpdateTexture
    R->>C: Read the finished pixels
    R->>T: Update the texture
    G->>R: Draw the texture with SDL_RenderCopy
    R->>T: Use the texture for the next picture
    G->>R: Call SDL_RenderPresent
    R->>D: Request synchronized presentation
    Note over R,D: The graphics system can wait or queue the picture
    D->>M: Supply the picture for a refresh
```

GAV draws the canvas **before** it asks to show the frame. For example, GAV can finish drawing 4 ms after one refresh. With a 60 Hz display, the next refresh is about 12.7 ms away. V-sync applies when GAV asks to show the finished frame.

When GAV presents through the v-sync renderer, it sets `syncedFramePresented`. The main loop reads and clears this flag. It skips its extra sleep for that iteration. If GAV uses the window-surface fallback, it scales the canvas into the window surface and uses its software timer.

See [the line-by-line v-sync explanation](vsync-explain.md) for the code.
