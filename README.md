<video src=".assets/2026-08-02-160816.mp4" controls="controls" width="100%"></video>

Originally created by [yayuu](https://github.com/yayuuu/hyprland-scroll-overview). This repository contains extensive modifications.

## Installation

### hyprpm
```bash
hyprpm add https://github.com/syndicateF/hypr-stack-overview.git
hyprpm enable stackoverview
```

## Configuration
Add this to your `hyprland.lua`:
```lua
hl.config({
    plugin = {
        stackoverview = {
            scale = 0.7,
            inactive_scale = 0.7,
            inactive_gap_compression = 0.5,
        },
    },
})

hl.plugin.stackoverview.gesture({ fingers = 3, direction = "vertical" })
hl.plugin.stackoverview.gesture({ fingers = 4, direction = "vertical" })
```
