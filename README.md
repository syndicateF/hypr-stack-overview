# Hypr Stack Overview
A native 3D stack overview plugin for Hyprland.

## Installation

### hyprpm
```bash
hyprpm add https://github.com/darko-bunny/hypr-stack-overview.git
hyprpm enable stackoverview
```

## Configuration
Add this to your `hyprland.lua` or `hyprland.conf`:
```lua
hl.config({
    plugin = {
        stackoverview = {
            scale = 0.5,
            
            -- [KUSTOMISASI STACK]
            inactive_scale = 0.7, -- (Min: 0.1, Max: 1.0) Atur sekecil apa workspace di belakang
            inactive_gap_compression = 0.2, -- (Min: 0.0, Max: 1.0) Atur serapet apa ujung tumpukannya
        },
    },
})
```
