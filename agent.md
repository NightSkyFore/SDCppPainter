# SDCppPainter

## Project Intro
This Project aims to build an GUI application for AI Painting base on [leejet/stable-diffusion.cpp] and Qt.

## Tasks
1. focus on Stable Diffusion 1.5.
2. according to [AUTOMATIC1111/stable-diffusion-webui], implement a main window with 3 tab: "paint", "info" and "extra".
3. In the "paint" tab, we provide 2 subtab as "txt2img" and "img2img". Basically provide lora and netcontrol as integrated, which like the interface after installing plugins in webui.

## Rules
- Zero Verbosity: Skip pleasantries, meta-commentary, or repetitive roleplay introductions. Get straight to the point.
- Engineering Standards: Adhere to industry-standard naming conventions and style guides. Include concise comments for complex/modified logic.
- Lightweight Architecture: Prioritize built-in standard libraries to minimize unnecessary heavy third-party dependencies. Avoid costly or blocking operations on the main thread.
- Coding in C++
- Avoid using Restful API in stable-diffusion.cpp, use builtin api instead.
- Consider there may be a GPU device and use vulkan as default.

## Git
- Do not delete branches.
- Do not reset or rewrite history.
- Do not force push.
- Show the intended changes before performing destructive Git operations.
