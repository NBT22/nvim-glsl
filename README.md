# nvim-glsl
A Neovim plugin that provides a feature-filled development experience for GLSL. This plugin is only designed for writing GLSL shaders for use with Vulkan, not for OpenGL or GLES.

## Features
The goal of this plugin is to provide any (and ideally every) feature for editing GLSL. It is currently very much a work in progress, but I hope to continue updating this over time.
### Header Support
Planned, but not yet implemented. The project that I write GLSL for uses headers for both types and for deduplication of shared code. I've found that my previous experiences with support for headers have been lackluster, so the main goal is to provide the same experience when working in a header versus working in a stage. Additionally, the plugin will insert a (configurable) preamble into every file, which injects the `GL_GOOGLE_include_directive` exension. All features will work in both stages as well as in headers.
### Linting
Planned, but not yet implemented. The goal is to have linting available not only in regular shader stages, but also in headers.
### Completion
Planned, but not yet implemented. This will integrate with `blink.nvim` for keyword completion. The plan is to complete any variable that is in scope (including ones from headers) as well as language keywords that are contextually available.
### Highlighting
Planned, but not yet implemented.
### Folding
Planned, but not yet implemented.
### Disabled Code
Planned, but not yet implemented. Code disabled using preprocessor directives will have dimmed text instead of the regular highlighting and will automatically start folded.

## Setup
Only Linux is officially supported, though I suspect it would work on MacOS as well. In order to compile the C++ core, CMake and a C++ compiler (either GCC or Clang) are required.
