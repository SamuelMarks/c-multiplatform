c-multiplatform
===============

[![License](https://img.shields.io/badge/license-Apache--2.0%20OR%20MIT-blue.svg)](https://opensource.org/licenses/Apache-2.0)
[![Doc Coverage](https://img.shields.io/badge/docs-100%25-brightgreen.svg)](#)
[![Test Coverage](https://img.shields.io/badge/coverage-100%25-brightgreen.svg)](#)
[![CI](https://github.com/SamuelMarks/c-multiplatform/actions/workflows/ci.yml/badge.svg)](https://github.com/SamuelMarks/c-multiplatform/actions/workflows/ci.yml)

A high-performance, strictly-compliant **ANSI C (C89 / ISO C90)** multiplatform UI engine and headless Component Development Kit (CDK). Featuring a full **W3C CSS layout engine**, fine-grained **Signals reactivity**, first-class **Material 3 & Expressive**, **Cupertino (Apple HIG)**, and **Microsoft Fluent 2** design systems with **exact analytical spring & scroll physics**, **universal FFI** interoperability with zero bridge overhead, an **inspectable real HTML5 DOM** for WebAssembly, and **dynamic runtime-defined widgets with Ahead-of-Time (AoT) C89 code ejection**.

### Live Runtime Design-System Hot-Swap (`Material 3` &rarr; `Cupertino` &rarr; `Fluent 2`)

Every screenshot and animation below is captured directly from a **real native OS window OpenGL framebuffer (`glReadPixels`)** or **headless Chromium Inspectable HTML5 DOM (`#app-root`)** via [`tools/screenshot_tool`](tools/screenshot_tool/) into [`cc0-assets/c-multiplatform`](https://github.com/SamuelMarks/cc0-assets/tree/master/c-multiplatform) (stored in both lossless 32-bit animated `.webp` and pure-C89 `.gif`). Notice how reactive `ui_form_group` & Control Value Accessor (CVA) state persists seamlessly while hot-swapping design languages at 120 Hz:

| Light Theme (Native Window Framebuffer) | Dark Theme (Native Window Framebuffer) |
| :---: | :---: |
| [![Live Design-System Switch — Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/platforms/live_design_system_switch_light.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/platforms/live_design_system_switch_light.webp) | [![Live Design-System Switch — Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/platforms/live_design_system_switch_dark.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/platforms/live_design_system_switch_dark.webp) |

| Design System Target | Light Catalog Overview (`glReadPixels`) | Dark Catalog Overview (`glReadPixels`) |
| :--- | :---: | :---: |
| **Material 3 & Expressive**<br>`c-multiplatform::material3`<br>[`include/material3/`](include/material3/) | [![Material 3 Catalog Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/light/catalog_overview.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/light/catalog_overview.png) | [![Material 3 Catalog Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/dark/catalog_overview.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/dark/catalog_overview.png) |
| **Cupertino (Apple iOS / macOS HIG)**<br>`c-multiplatform::cupertino`<br>[`include/cupertino/`](include/cupertino/) | [![Cupertino Catalog Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/light/catalog_overview.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/light/catalog_overview.png) | [![Cupertino Catalog Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/dark/catalog_overview.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/dark/catalog_overview.png) |
| **Microsoft Fluent 2**<br>`c-multiplatform::fluent2`<br>[`include/fluent2/`](include/fluent2/) | [![Fluent 2 Catalog Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/light/catalog_overview.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/light/catalog_overview.png) | [![Fluent 2 Catalog Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/dark/catalog_overview.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/dark/catalog_overview.png) |

---

## Table of Contents

- [0. Project Overview & Competitor Landscape](#0-project-overview--competitor-landscape)
  - [`c-multiplatform` vs. `c-multiplatform-native`: Which Should You Choose?](#c-multiplatform-vs-c-multiplatform-native-which-should-you-choose)
  - [Shared C Ecosystem Architecture](#shared-c-ecosystem-architecture)
  - [The Lingua Franca of FFI](#the-lingua-franca-of-ffi)
  - [Competitor Comparison Matrix](#competitor-comparison-matrix)
- [1. Cross-Platform Native Window & Web Inspectable DOM Gallery](#1-cross-platform-native-window--web-inspectable-dom-gallery)
- [2. Multi-Design-System Widget Comparison Matrix (Light & Dark)](#2-multi-design-system-widget-comparison-matrix-light--dark)
  - [Interactive Controls & Micro-Interactions (Animated)](#interactive-controls--micro-interactions-animated)
  - [Signature Morphing, Sheets, 3D Wheel Pickers & Pull-to-Refresh (Animated)](#signature-morphing-sheets-3d-wheel-pickers--pull-to-refresh-animated)
  - [Button, Selection & Text Input Hierarchies](#button-selection--text-input-hierarchies)
  - [Surfaces, Navigation, Overlays & Data Grids](#surfaces-navigation-overlays--data-grids)
- [3. Vendor-Authentic Physics & Mathematical Parity](#3-vendor-authentic-physics--mathematical-parity)
  - [2nd-Order Damped Harmonic Spring Oscillator (`max |dx| < 1e-6`)](#2nd-order-damped-harmonic-spring-oscillator-max-dx--1e-6)
  - [`UIScrollView` Exponential Momentum, Hyperbolic Rubber-Band & Detent Projection](#uiscrollview-exponential-momentum-hyperbolic-rubber-band--detent-projection)
  - [Predictive-Back Gesture & 64-Vertex Expressive Shape Morphing](#predictive-back-gesture--64-vertex-expressive-shape-morphing)
- [4. Target Platforms & Multi-Language FFI Support](#4-target-platforms--multi-language-ffi-support)
- [5. Example Code: Reactive UI, Runtime Schemas & AoT C89 Ejection](#5-example-code-reactive-ui-runtime-schemas--aot-c89-ejection)
- [6. Design Languages, Headless CDK, Accessibility (a11y) & Internationalization (i18n)](#6-design-languages-headless-cdk-accessibility-a11y--internationalization-i18n)
- [7. Compiler, Toolchain & CMake Matrix](#7-compiler-toolchain--cmake-matrix)
- [8. Execution Modalities & Concurrency Architecture](#8-execution-modalities--concurrency-architecture)
- [9. Sample Applications (`examples/`) & Engineering Guides (`guides/`)](#9-sample-applications-examples--engineering-guides-guides)
- [10. Building from Source & Reproducing Screenshots via Bento VMs](#10-building-from-source--reproducing-screenshots-via-bento-vms)
- [License](#license)

---

## 0. Project Overview & Competitor Landscape

`c-multiplatform` is a ground-up reimagining of cross-platform user interface engineering. Rather than inventing a bespoke language or bundling a virtual machine, it is implemented entirely in **strict, portable ANSI C (C89 / ISO C90)** where every non-math function returns and assertively percolates a typed error enum (`ui_error_t`).

The engine provides:
- A full **W3C CSS layout engine** (Flexbox, CSS Grid, CSS Selectors, CSSOM View, Box Sizing, Transitions, and Logical Properties).
- A fine-grained, push-based **Signals reactive state engine** (`ui_signal`, `ui_computed`, `ui_effect`) and a reactive Forms framework using the **Control Value Accessor (CVA)** pattern—completely bypassing Virtual DOM diffing.
- A comprehensive, unstyled **Component Development Kit (CDK)** delivering 120+ accessible behavioral primitives (Dialogs, Sliders, Split Buttons, Focus Traps, Virtual DataGrids, 3D Wheel Pickers).
- Four modular design-system targets layered cleanly over the CDK: **Material Design 3 & Material 3 Expressive**, **Cupertino (Apple iOS / macOS HIG)**, **Microsoft Fluent 2**, and **Material Design 2**.
- An **Inspectable Real DOM** for the Web target, ensuring native screen-reader accessibility, browser `Cmd+F` search, and password-manager integration that single-`<canvas>` frameworks destroy.
- **Runtime-Defined Widgets with AoT Ejection**, enabling applications to load dynamic JSON UI schemas at runtime and compile them into raw C89 source files with zero interpretation overhead.

### `c-multiplatform` vs. `c-multiplatform-native`: Which Should You Choose?

This repository (`c-multiplatform`) is the **immediate-mode / custom-rendered** UI framework with a full W3C CSS layout engine and Headless CDK, whereas **[c-multiplatform-native](https://github.com/SamuelMarks/c-multiplatform-native)** (`cmn`) is its sister **retained-mode native OS widget** framework.

Both are written in strict ANSI C (C89/C90), expose zero-overhead C ABIs for universal FFI, provide reactive `Signals`, forms, routing, and accessibility, and **share the exact same underlying C ecosystem** (`c-frontend-core`, `c-orm`, `c-abstract-http`, `c-fs`, `cdd-c`, `c-str-span`, `c89stringutils`)—which is also shared by **[c-rest-framework](https://github.com/SamuelMarks/c-rest-framework)** on the backend. Your business logic, data models, networking, and database persistence code are 100% interchangeable across both UI frameworks and your backend services.

| Dimension | `c-multiplatform` (This Repo) | [`c-multiplatform-native` (`cmn`)](https://github.com/SamuelMarks/c-multiplatform-native) |
| :--- | :--- | :--- |
| **Rendering Paradigm** | **Immediate-Mode / Custom Rendering Engine** | **Retained-Mode Native OS Widgets** |
| **Under the Hood** | Custom GPU/software render paths (OpenGL ES 2.0, Direct3D, Metal, Wayland/X11, Web Inspectable DOM) + Headless CDK | Wraps actual OS controls (`HWND` on Win32, `NSView`/`UIView` on Apple, `GtkWidget` on Linux, Android `View`, Web DOM) |
| **Visual Identity** | **Pixel-Perfect Cross-Platform Consistency** (built-in Material 3 & Expressive, Cupertino, Fluent 2, Material 2, and custom token themes) | **100% Authentic OS Look & Feel** (automatically adapts to OS version, system themes, and platform conventions) |
| **Layout System** | Full **W3C CSS Layout Engine** (Flexbox, CSS Grid, CSS Selectors, Transitions) | Native platform layout managers & responsive Flexbox/Grid containers |
| **Binary Footprint** | **Small** (< 2 MB typical static link, bundles layout, TrueType atlas & rendering engine) | **Ultra-Minimal** (delegates widget drawing, text shaping, and controls to the host OS) |
| **Memory & CPU Profile** | Immediate-mode / frame-driven pipeline with hierarchical arenas & object pools | Event-driven retained state; zero per-frame redraw overhead when idle |
| **Accessibility (a11y)** | Synthesized native OS ARIA tree & inspectable HTML5 DOM | **Inherent via Host OS** (screen readers, IME, and OS assistive tools see standard native controls directly) |
| **Dynamic UI / Ejection** | Live JSON Schema Interpreter + Ahead-of-Time (AoT) C89 Code Ejection | Programmatic C API with reactive Signals binding |
| **Embedded / Framebuffer** | Runs anywhere, including bare-metal / RTOS headless framebuffers (DRM/KMS) & DOS | Requires a host OS windowing toolkit |

**Choose `c-multiplatform` (this repository) when:**
- You need **pixel-identical branding and vendor-authentic motion physics** across every OS (Material 3 Expressive, Cupertino, Fluent 2, or bespoke brand themes).
- You want a **full W3C CSS layout engine** (Flexbox, Grid, CSS transitions, custom properties) or custom-drawn 60/120 Hz animations, shaders, and interactive canvases.
- You are targeting **headless/embedded framebuffers (RTOS, DRM/KMS)** where no desktop widget toolkit exists.
- You need **server-driven / runtime-defined UIs** via JSON schemas with Ahead-of-Time (AoT) C89 code ejection.

**Choose [`c-multiplatform-native`](https://github.com/SamuelMarks/c-multiplatform-native) (`cmn`) when:**
- You want your application to feel **indistinguishable from a first-party OS utility** on Windows, macOS, Linux, iOS, and Android.
- You want the **smallest possible binary size** and lowest idle memory/battery consumption by offloading rendering and text shaping to the operating system.

### Shared C Ecosystem Architecture

```mermaid
flowchart TD
    classDef default fill:none,stroke:#888,stroke-width:1px;

    CMP["c-multiplatform (Immediate Mode / W3C CSS)"]
    CMN["c-multiplatform-native (Native OS Widgets)"]
    CFC["c-frontend-core (Headless Reactive Core)"]
    CRF["c-rest-framework (Backend / REST API)"]

    HTTP["c-abstract-http"]
    FS["c-fs"]
    ORM["c-orm"]
    CDD["cdd-c"]
    CI["c-ci"]

    UTILS["c89stringutils"]
    SPAN["c-str-span"]

    CMP --> CFC
    CMN --> CFC

    CFC --> HTTP
    CFC --> FS
    CFC --> ORM
    CFC --> CDD
    CFC --> UTILS
    CFC --> SPAN

    CRF --> HTTP
    CRF --> FS
    CRF --> ORM
    CRF --> CDD

    HTTP --> UTILS
    FS --> UTILS
    ORM --> SPAN
```

| Name | Description | CI shield |
| :--- | :--- | :--- |
| [c-multiplatform](https://github.com/SamuelMarks/c-multiplatform) | Immediate-mode cross-platform GUI framework in ANSI C (C89) with a full W3C CSS layout engine, Headless CDK, Material 3, Cupertino, and Fluent 2 across Windows, Linux, macOS, iOS, Android, Web (WASM), and DOS. | [![CI](https://github.com/SamuelMarks/c-multiplatform/actions/workflows/ci.yml/badge.svg)](https://github.com/SamuelMarks/c-multiplatform/actions/workflows/ci.yml) |
| [c-multiplatform-native](https://github.com/SamuelMarks/c-multiplatform-native) | Retained-mode cross-platform GUI framework in ANSI C (C89/C90) wrapping native OS widgets (Win32, Cocoa, GTK, UIKit, Android, Web DOM). | [![CI](https://github.com/SamuelMarks/c-multiplatform-native/actions/workflows/ci.yml/badge.svg)](https://github.com/SamuelMarks/c-multiplatform-native/actions/workflows/ci.yml) |
| [c-frontend-core](https://github.com/SamuelMarks/c-frontend-core) | Headless reactive frontend core (Signals, Router, Forms/CVA, Room Sync/Paging, Preferences, I18n) shared across C GUI targets. | [![CI](https://github.com/SamuelMarks/c-frontend-core/actions/workflows/ci.yml/badge.svg)](https://github.com/SamuelMarks/c-frontend-core/actions/workflows/ci.yml) |
| [c-rest-framework](https://github.com/SamuelMarks/c-rest-framework) | Full-featured C REST backend framework reusing `c-orm`, `c-abstract-http`, `c-fs`, and `cdd-c` across Windows, Linux, macOS, BSD, DOS, and Cygwin. | [![CI](https://github.com/SamuelMarks/c-rest-framework/actions/workflows/ci.yml/badge.svg)](https://github.com/SamuelMarks/c-rest-framework/actions/workflows/ci.yml) |
| [c-abstract-http](https://github.com/SamuelMarks/c-abstract-http) | HTTP/HTTPS client interface reusing native OS stacks (WinHTTP/WinINet, Apple CommonCrypto, Android, libsoup) with fallback to libcurl. | [![CI](https://github.com/SamuelMarks/c-abstract-http/actions/workflows/ci.yml/badge.svg)](https://github.com/SamuelMarks/c-abstract-http/actions/workflows/ci.yml) |
| [c-fs](https://github.com/SamuelMarks/c-fs) | `std::filesystem`-inspired portable filesystem interface for C89 (MSVC 2005, Cygwin, MSVC 2026, Linux, macOS). | [![CI](https://github.com/SamuelMarks/c-fs/actions/workflows/ci.yml/badge.svg)](https://github.com/SamuelMarks/c-fs/actions/workflows/ci.yml) |
| [c-orm](https://github.com/SamuelMarks/c-orm) | Portable PostgreSQL, SQLite, and MySQL ORM for C89 with Alembic/Diesel-style schema migration support. | [![CI](https://github.com/SamuelMarks/c-orm/actions/workflows/ci.yml/badge.svg)](https://github.com/SamuelMarks/c-orm/actions/workflows/ci.yml) |
| [cdd-c](https://github.com/SamuelMarks/cdd-c) | Compiler-Driven Development utilities, schema/model code generation, and OpenAPI/C tooling shared across frontend and backend. | [![CI](https://github.com/SamuelMarks/cdd-c/actions/workflows/ci.yml/badge.svg)](https://github.com/SamuelMarks/cdd-c/actions/workflows/ci.yml) |
| [c-ci](https://github.com/SamuelMarks/c-ci) | Cross-platform CMake CI, Clang AST error-percolation enforcement, and Wine/MSVC testing infrastructure. | [![CI](https://github.com/SamuelMarks/c-ci/actions/workflows/ci.yml/badge.svg)](https://github.com/SamuelMarks/c-ci/actions/workflows/ci.yml) |
| [c-str-span](https://github.com/SamuelMarks/c-str-span) | Zero-copy UTF-8 string spans (non-null-terminated) shared across ORM, HTTP, and UI layers. | [![CI](https://github.com/SamuelMarks/c-str-span/actions/workflows/ci.yml/badge.svg)](https://github.com/SamuelMarks/c-str-span/actions/workflows/ci.yml) |
| [c89stringutils](https://github.com/offscale/c89stringutils) | Safe string formatting and manipulation functions backported to strict C89/C90. | [![CI](https://github.com/offscale/c89stringutils/actions/workflows/ci.yml/badge.svg)](https://github.com/offscale/c89stringutils/actions/workflows/ci.yml) |

### The Lingua Franca of FFI

C is the universal ABI of modern computing. Every significant language—Rust, Go, C#, Python, Zig, Swift, JavaScript, Kotlin, Java—features native C Foreign Function Interface (FFI) capabilities. By implementing the entire engine behind a pristine, opaque C ABI (`extern "C"`, scalar `ui_error_t` status codes, opaque pointer handles), `c-multiplatform` eliminates serialization and bridging overhead.

### Competitor Comparison Matrix

| Feature / Metric | `c-multiplatform` | Flutter | React Native | Kotlin Multiplatform (KMP) | Electron | Qt / QML |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Language Requirements** | **Any language via native C FFI** (C, Rust, Go, C#, Python, Zig, Swift) | Dart only | JavaScript / TypeScript | Kotlin only | JavaScript / TypeScript | C++ or Python |
| **Bridge Overhead** | **Zero (Native C ABI call)** | Dart VM isolate crossing | Asynchronous JSON/JSI bridge | JNI / Kotlin/Native runtime | IPC serialization | C++/C wrapper boundary |
| **Binary Footprint** | **Microscopic (< 2 MB typical static link)** | Heavy (30–80 MB+ runtime) | Heavy (engine + JS VM) | Moderate-to-Heavy | Massive (150–300 MB+) | Heavy (dynamic Qt DLLs) |
| **Web Target Architecture** | **Inspectable Real DOM** (`#app-root` semantic HTML5) | `<canvas>` / CanvasKit (breaks a11y, copy/paste) | React DOM (heavy overhead) | Canvas / Compose HTML | N/A (desktop only) | WebAssembly Canvas |
| **Screen Readers & a11y** | **Native OS ARIA tree & inspectable DOM** | Emulated accessibility bridge | Platform accessible elements | Platform-dependent | Web standard a11y | Qt Accessibility API |
| **Layout Standards** | **100% W3C CSS** (Flexbox, Grid, CSSOM) | Bespoke widget constraints | CSS Flexbox subset (Yoga) | Compose layout DSL | Full CSS (Chromium) | QML Layouts / QLayout |
| **Motion Physics** | **Closed-Form Analytical ODEs** (M3, HIG `CASpring`, Fluent 2) | Dart approximations | JS/Native driver springs | Compose spring approximations | CSS transitions | QML animations |
| **Memory Model** | **Hierarchical Arenas & Object Pools ($O(1)$, zero GC)** | Garbage Collected (Dart) | Garbage Collected (JS) | Garbage Collected (JVM/Kotlin) | Garbage Collected (V8) | Reference counting / Heap |
| **Dynamic UI to AoT** | **JSON Schema Interpreter &rarr; AoT C89 Ejection** | Not supported | Server-driven UI (slow JSON) | Not supported | Server-driven UI | QML interpretation |
| **Oldest Toolchain** | **MSVC 2005 (Visual Studio 8.0) & ISO C89** | Modern Clang only | Modern Clang/LLVM | Modern JVM / LLVM | Modern Node / Clang | Modern C++17/20 |

---

## 1. Cross-Platform Native Window & Web Inspectable DOM Gallery

All four desktop & web targets below render the exact same C89 Cross-Design-System Studio scene—backed by W3C CSS Grid/Flexbox (`ui_layout.h`), reactive `ui_form_group` + CVA bindings, and live `ui_renderer_gles2` TrueType glyph atlases—captured natively on **macOS** (`NSWindow` + OpenGL), **Windows 11** (`bento/windows-11` QEMU VM `HWND` + WGL OpenGL), **Linux** (`bento/debian-13` QEMU VM X11/Wayland + Mesa GLX/EGL), and **WebAssembly** (Inspectable HTML5 `#app-root` + ARIA attributes + W3C CSS Custom Properties in headless Chromium):

| Host Platform & Window Backend | Light Mode Capture | Dark Mode Capture |
| :--- | :---: | :---: |
| **macOS (ARM64 & x86_64)**<br>Cocoa `NSWindow` + `NSOpenGLContext`<br>[`include/ui_window_backend_macos.h`](include/ui_window_backend_macos.h) | [![macOS Native Window Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/platforms/macos_light.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/platforms/macos_light.png) | [![macOS Native Window Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/platforms/macos_dark.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/platforms/macos_dark.png) |
| **Windows 11 (Win32 / WGL)**<br>Native `HWND` + WGL OpenGL (Zero `<windows.h>`)<br>[`include/ui_window_backend_win32.h`](include/ui_window_backend_win32.h) | [![Windows 11 Native Window Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/platforms/windows_light.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/platforms/windows_light.png) | [![Windows 11 Native Window Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/platforms/windows_dark.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/platforms/windows_dark.png) |
| **Linux (Debian 13 X11 & Wayland)**<br>X11 `Window` / Wayland `wl_surface` + GLX/EGL<br>[`include/ui_window_backend_linux.h`](include/ui_window_backend_linux.h) | [![Linux Debian 13 Native Window Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/platforms/linux_light.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/platforms/linux_light.png) | [![Linux Debian 13 Native Window Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/platforms/linux_dark.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/platforms/linux_dark.png) |
| **Web (Emscripten WASM)**<br>Inspectable Semantic HTML5 `#app-root` + ARIA Tree<br>[`include/ui_window_backend_web.h`](include/ui_window_backend_web.h) | [![Web Inspectable DOM Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/platforms/web_light.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/platforms/web_light.png) | [![Web Inspectable DOM Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/platforms/web_dark.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/platforms/web_dark.png) |

---

## 2. Multi-Design-System Widget Comparison Matrix (Light & Dark)

Every widget below shares the **exact same headless behavioral primitive** (`ui_*_base.h` for focus management, keyboard navigation, ARIA roles, and two-way reactive `ui_control_value_accessor` binding) while adopting authentic vendor geometry, elevation, typography, and motion physics across **Material 3 & Expressive**, **Cupertino (Apple HIG)**, and **Microsoft Fluent 2**.

### Interactive Controls & Micro-Interactions (Animated)

| Widget & CDK Primitive | Material 3 (Light) | Material 3 (Dark) | Cupertino (Light) | Cupertino (Dark) | Fluent 2 (Light) | Fluent 2 (Dark) |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **Buttons & Press Physics**<br>CDK: [`ui_button_base.h`](include/ui_button_base.h), [`ui_ripple_base.h`](include/ui_ripple_base.h)<br>M3: [`md3_button.h`](include/material3/md3_button.h) (radial ink ripple)<br>HIG: [`cupertino_button.h`](include/cupertino/cupertino_button.h) (spring scale/alpha)<br>F2: [`fluent2_controls.h`](include/fluent2/fluent2_controls.h) (**Reveal Highlight**) | [![M3 Button Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/light/button_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/light/button_interaction.webp) | [![M3 Button Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/dark/button_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/dark/button_interaction.webp) | [![Cupertino Button Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/light/button_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/light/button_interaction.webp) | [![Cupertino Button Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/dark/button_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/dark/button_interaction.webp) | [![Fluent 2 Button Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/light/button_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/light/button_interaction.webp) | [![Fluent 2 Button Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/dark/button_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/dark/button_interaction.webp) |
| **Toggle Switch**<br>CDK: [`ui_slide_toggle_base.h`](include/ui_slide_toggle_base.h)<br>M3: [`md3_switch.h`](include/material3/md3_switch.h) (`16dp`&rarr;`24dp` thumb morph)<br>HIG: [`cupertino_switch.h`](include/cupertino/cupertino_switch.h) (thumb drag stretch)<br>F2: [`fluent2_controls.h`](include/fluent2/fluent2_controls.h) (point-to-point glide) | [![M3 Switch Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/light/switch_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/light/switch_interaction.webp) | [![M3 Switch Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/dark/switch_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/dark/switch_interaction.webp) | [![Cupertino Switch Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/light/switch_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/light/switch_interaction.webp) | [![Cupertino Switch Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/dark/switch_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/dark/switch_interaction.webp) | [![Fluent 2 Switch Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/light/switch_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/light/switch_interaction.webp) | [![Fluent 2 Switch Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/dark/switch_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/dark/switch_interaction.webp) |
| **Segmented Control / TabList**<br>CDK: [`ui_segmented_control_base.h`](include/ui_segmented_control_base.h)<br>M3: [`md3_segmented_button.h`](include/material3/md3_segmented_button.h)<br>HIG: [`cupertino_segmented_control.h`](include/cupertino/cupertino_segmented_control.h)<br>F2: [`fluent2_surfaces.h`](include/fluent2/fluent2_surfaces.h) (`fluent2_tab_list`) | [![M3 Segmented Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/light/segmented_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/light/segmented_interaction.webp) | [![M3 Segmented Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/dark/segmented_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/dark/segmented_interaction.webp) | [![Cupertino Segmented Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/light/segmented_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/light/segmented_interaction.webp) | [![Cupertino Segmented Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/dark/segmented_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/dark/segmented_interaction.webp) | [![Fluent 2 Segmented Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/light/segmented_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/light/segmented_interaction.webp) | [![Fluent 2 Segmented Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/dark/segmented_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/dark/segmented_interaction.webp) |
| **Continuous Slider**<br>CDK: [`ui_slider_base.h`](include/ui_slider_base.h)<br>M3: [`md3_slider.h`](include/material3/md3_slider.h) (track gap + value bubble)<br>HIG: [`cupertino_slider.h`](include/cupertino/cupertino_slider.h)<br>F2: [`fluent2_controls.h`](include/fluent2/fluent2_controls.h) (ringed inner thumb) | [![M3 Slider Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/light/slider_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/light/slider_interaction.webp) | [![M3 Slider Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/dark/slider_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/dark/slider_interaction.webp) | [![Cupertino Slider Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/light/slider_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/light/slider_interaction.webp) | [![Cupertino Slider Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/dark/slider_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/dark/slider_interaction.webp) | [![Fluent 2 Slider Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/light/slider_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/light/slider_interaction.webp) | [![Fluent 2 Slider Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/dark/slider_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/dark/slider_interaction.webp) |

### Signature Morphing, Sheets, 3D Wheel Pickers & Pull-to-Refresh (Animated)

| Widget & CDK Primitive | Material 3 (Light) | Material 3 (Dark) | Cupertino (Light) | Cupertino (Dark) | Fluent 2 (Light) | Fluent 2 (Dark) |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **Signature Shape / Surface Morph**<br>CDK: [`ui_fab_base.h`](include/ui_fab_base.h), [`ui_split_button_base.h`](include/ui_split_button_base.h)<br>M3: [`md3_shape_morph.h`](include/material3/md3_shape_morph.h) (Clover/Cookie FAB)<br>HIG: [`cupertino_dynamic_island.h`](include/cupertino/cupertino_dynamic_island.h)<br>F2: [`fluent2_controls.h`](include/fluent2/fluent2_controls.h) (SplitButton Flyout) | [![M3 Signature Morph Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/light/signature_morph.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/light/signature_morph.webp) | [![M3 Signature Morph Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/dark/signature_morph.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/dark/signature_morph.webp) | [![Cupertino Dynamic Island Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/light/signature_morph.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/light/signature_morph.webp) | [![Cupertino Dynamic Island Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/dark/signature_morph.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/dark/signature_morph.webp) | [![Fluent 2 SplitButton Flyout Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/light/signature_morph.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/light/signature_morph.webp) | [![Fluent 2 SplitButton Flyout Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/dark/signature_morph.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/dark/signature_morph.webp) |
| **Detented Sheets & Acrylic Flyouts**<br>CDK: [`ui_bottom_sheet_base.h`](include/ui_bottom_sheet_base.h), [`ui_popover_base.h`](include/ui_popover_base.h)<br>M3: [`md3_overlay.h`](include/material3/md3_overlay.h)<br>HIG: [`cupertino_sheet.h`](include/cupertino/cupertino_sheet.h) (`0.92x` backdrop scale)<br>F2: [`fluent2_surfaces.h`](include/fluent2/fluent2_surfaces.h) (`fluent2_flyout`) | [![M3 Sheet Detent Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/light/sheet_detent.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/light/sheet_detent.webp) | [![M3 Sheet Detent Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/dark/sheet_detent.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/dark/sheet_detent.webp) | [![Cupertino Sheet Detent Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/light/sheet_detent.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/light/sheet_detent.webp) | [![Cupertino Sheet Detent Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/dark/sheet_detent.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/dark/sheet_detent.webp) | [![Fluent 2 Flyout Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/light/sheet_detent.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/light/sheet_detent.webp) | [![Fluent 2 Flyout Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/dark/sheet_detent.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/dark/sheet_detent.webp) |
| **Date & 3D Cylinder Wheel Pickers**<br>CDK: [`ui_datepicker_base.h`](include/ui_datepicker_base.h), [`ui_wheel_picker_base.h`](include/ui_wheel_picker_base.h)<br>M3: [`md3_date_time_pickers.h`](include/material3/md3_date_time_pickers.h)<br>HIG: [`cupertino_wheel.h`](include/cupertino/cupertino_wheel.h) (3D perspective & detent)<br>F2: [`fluent2_surfaces.h`](include/fluent2/fluent2_surfaces.h) (`fluent2_datepicker`) | [![M3 Picker Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/light/picker_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/light/picker_interaction.webp) | [![M3 Picker Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/dark/picker_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/dark/picker_interaction.webp) | [![Cupertino 3D Wheel Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/light/picker_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/light/picker_interaction.webp) | [![Cupertino 3D Wheel Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/dark/picker_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/dark/picker_interaction.webp) | [![Fluent 2 DatePicker Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/light/picker_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/light/picker_interaction.webp) | [![Fluent 2 DatePicker Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/dark/picker_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/dark/picker_interaction.webp) |
| **Expressive Progress & Pull-to-Refresh**<br>CDK: [`ui_progress_base.h`](include/ui_progress_base.h), [`ui_pull_to_refresh_base.h`](include/ui_pull_to_refresh_base.h)<br>M3: [`md3_loading_indicator.h`](include/material3/md3_loading_indicator.h)<br>HIG: [`cupertino_refresh.h`](include/cupertino/cupertino_refresh.h) (8-spoke recoil)<br>F2: [`fluent2_surfaces.h`](include/fluent2/fluent2_surfaces.h) (`fluent2_progress_ring`) | [![M3 Progress Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/light/progress_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/light/progress_interaction.webp) | [![M3 Progress Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/dark/progress_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/dark/progress_interaction.webp) | [![Cupertino Refresh Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/light/progress_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/light/progress_interaction.webp) | [![Cupertino Refresh Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/dark/progress_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/dark/progress_interaction.webp) | [![Fluent 2 Progress Ring Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/light/progress_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/light/progress_interaction.webp) | [![Fluent 2 Progress Ring Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/dark/progress_interaction.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/dark/progress_interaction.webp) |

### Button, Selection & Text Input Hierarchies

| Widget & CDK Primitive | Material 3 (Light) | Material 3 (Dark) | Cupertino (Light) | Cupertino (Dark) | Fluent 2 (Light) | Fluent 2 (Dark) |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **Button Emphasis Hierarchy**<br>CDK: [`ui_button_base.h`](include/ui_button_base.h)<br>M3: [`md3_button.h`](include/material3/md3_button.h) (Filled, Tonal, Outlined, Text)<br>HIG: [`cupertino_button.h`](include/cupertino/cupertino_button.h) (Filled, Tinted, Gray, Plain)<br>F2: [`fluent2_controls.h`](include/fluent2/fluent2_controls.h) (Primary, Standard, Outline, Subtle) | [![M3 Buttons Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/light/buttons_hierarchy.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/light/buttons_hierarchy.png) | [![M3 Buttons Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/dark/buttons_hierarchy.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/dark/buttons_hierarchy.png) | [![Cupertino Buttons Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/light/buttons_hierarchy.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/light/buttons_hierarchy.png) | [![Cupertino Buttons Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/dark/buttons_hierarchy.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/dark/buttons_hierarchy.png) | [![Fluent 2 Buttons Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/light/buttons_hierarchy.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/light/buttons_hierarchy.png) | [![Fluent 2 Buttons Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/dark/buttons_hierarchy.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/dark/buttons_hierarchy.png) |
| **Checkbox (Tri-State) & Radio Group**<br>CDK: [`ui_checkbox_base.h`](include/ui_checkbox_base.h), [`ui_radio_group_base.h`](include/ui_radio_group_base.h)<br>M3: [`md3_checkbox.h`](include/material3/md3_checkbox.h), [`md3_radio_button.h`](include/material3/md3_radio_button.h)<br>HIG: [`cupertino_checkbox.h`](include/cupertino/cupertino_checkbox.h), [`cupertino_radio.h`](include/cupertino/cupertino_radio.h)<br>F2: [`fluent2_controls.h`](include/fluent2/fluent2_controls.h) | [![M3 Checkbox Radio Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/light/checkbox_radio.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/light/checkbox_radio.png) | [![M3 Checkbox Radio Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/dark/checkbox_radio.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/dark/checkbox_radio.png) | [![Cupertino Checkbox Radio Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/light/checkbox_radio.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/light/checkbox_radio.png) | [![Cupertino Checkbox Radio Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/dark/checkbox_radio.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/dark/checkbox_radio.png) | [![Fluent 2 Checkbox Radio Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/light/checkbox_radio.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/light/checkbox_radio.png) | [![Fluent 2 Checkbox Radio Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/dark/checkbox_radio.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/dark/checkbox_radio.png) |
| **Text Field & Search Bar**<br>CDK: [`ui_input_base.h`](include/ui_input_base.h), [`ui_search_bar_base.h`](include/ui_search_bar_base.h)<br>M3: [`md3_text_field.h`](include/material3/md3_text_field.h), [`md3_search.h`](include/material3/md3_search.h)<br>HIG: [`cupertino_text_field.h`](include/cupertino/cupertino_text_field.h), [`cupertino_search_bar.h`](include/cupertino/cupertino_search_bar.h)<br>F2: [`fluent2_controls.h`](include/fluent2/fluent2_controls.h) (`fluent2_input`) | [![M3 TextField Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/light/textfield_search.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/light/textfield_search.png) | [![M3 TextField Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/dark/textfield_search.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/dark/textfield_search.png) | [![Cupertino TextField Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/light/textfield_search.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/light/textfield_search.png) | [![Cupertino TextField Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/dark/textfield_search.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/dark/textfield_search.png) | [![Fluent 2 TextField Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/light/textfield_search.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/light/textfield_search.png) | [![Fluent 2 TextField Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/dark/textfield_search.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/dark/textfield_search.png) |

### Surfaces, Navigation, Overlays & Data Grids

| Widget & CDK Primitive | Material 3 (Light) | Material 3 (Dark) | Cupertino (Light) | Cupertino (Dark) | Fluent 2 (Light) | Fluent 2 (Dark) |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **Cards & Elevated Surfaces**<br>CDK: [`ui_card_base.h`](include/ui_card_base.h), [`ui_surface_base.h`](include/ui_surface_base.h)<br>M3: [`md3_card.h`](include/material3/md3_card.h) (Tonal elevation)<br>HIG: [`cupertino_squircle.h`](include/cupertino/cupertino_squircle.h) (Lamé superellipse)<br>F2: [`fluent2_surfaces.h`](include/fluent2/fluent2_surfaces.h) (Acrylic card) | [![M3 Card Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/light/card_surface.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/light/card_surface.png) | [![M3 Card Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/dark/card_surface.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/dark/card_surface.png) | [![Cupertino Card Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/light/card_surface.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/light/card_surface.png) | [![Cupertino Card Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/dark/card_surface.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/dark/card_surface.png) | [![Fluent 2 Card Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/light/card_surface.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/light/card_surface.png) | [![Fluent 2 Card Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/dark/card_surface.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/dark/card_surface.png) |
| **Top App Bar / Navigation Bar**<br>CDK: [`ui_top_app_bar_base.h`](include/ui_top_app_bar_base.h)<br>M3: [`md3_top_app_bar.h`](include/material3/md3_top_app_bar.h)<br>HIG: [`cupertino_nav_bar.h`](include/cupertino/cupertino_nav_bar.h) (Large Title)<br>F2: [`fluent2_surfaces.h`](include/fluent2/fluent2_surfaces.h) (`fluent2_nav_view`) | [![M3 Top Nav Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/light/top_navigation.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/light/top_navigation.png) | [![M3 Top Nav Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/dark/top_navigation.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/dark/top_navigation.png) | [![Cupertino Top Nav Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/light/top_navigation.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/light/top_navigation.png) | [![Cupertino Top Nav Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/dark/top_navigation.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/dark/top_navigation.png) | [![Fluent 2 Top Nav Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/light/top_navigation.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/light/top_navigation.png) | [![Fluent 2 Top Nav Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/dark/top_navigation.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/dark/top_navigation.png) |
| **Bottom Navigation & Tabs**<br>CDK: [`ui_bottom_nav_base.h`](include/ui_bottom_nav_base.h), [`ui_tabs_base.h`](include/ui_tabs_base.h)<br>M3: [`md3_navigation.h`](include/material3/md3_navigation.h)<br>HIG: [`cupertino_tab_bar.h`](include/cupertino/cupertino_tab_bar.h)<br>F2: [`fluent2_surfaces.h`](include/fluent2/fluent2_surfaces.h) (`fluent2_tab_list`) | [![M3 Tabs Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/light/tabs_bottom_nav.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/light/tabs_bottom_nav.png) | [![M3 Tabs Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/dark/tabs_bottom_nav.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/dark/tabs_bottom_nav.png) | [![Cupertino Tabs Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/light/tabs_bottom_nav.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/light/tabs_bottom_nav.png) | [![Cupertino Tabs Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/dark/tabs_bottom_nav.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/dark/tabs_bottom_nav.png) | [![Fluent 2 Tabs Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/light/tabs_bottom_nav.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/light/tabs_bottom_nav.png) | [![Fluent 2 Tabs Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/dark/tabs_bottom_nav.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/dark/tabs_bottom_nav.png) |
| **Modal Alert Dialog**<br>CDK: [`ui_dialog_base.h`](include/ui_dialog_base.h)<br>M3: [`md3_overlay.h`](include/material3/md3_overlay.h)<br>HIG: [`cupertino_alert.h`](include/cupertino/cupertino_alert.h) (hairline dividers)<br>F2: [`fluent2_surfaces.h`](include/fluent2/fluent2_surfaces.h) (`fluent2_dialog`) | [![M3 Dialog Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/light/alert_dialog.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/light/alert_dialog.png) | [![M3 Dialog Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/dark/alert_dialog.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/dark/alert_dialog.png) | [![Cupertino Dialog Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/light/alert_dialog.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/light/alert_dialog.png) | [![Cupertino Dialog Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/dark/alert_dialog.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/dark/alert_dialog.png) | [![Fluent 2 Dialog Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/light/alert_dialog.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/light/alert_dialog.png) | [![Fluent 2 Dialog Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/dark/alert_dialog.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/dark/alert_dialog.png) |
| **Inline Alert / InfoBar & Badges**<br>CDK: [`ui_banner_base.h`](include/ui_banner_base.h), [`ui_badge_base.h`](include/ui_badge_base.h)<br>M3: [`md3_inline_alert.h`](include/material3/md3_inline_alert.h), [`md3_banner.h`](include/material3/md3_banner.h)<br>HIG: [`cupertino_badge.h`](include/cupertino/cupertino_badge.h)<br>F2: [`fluent2_surfaces.h`](include/fluent2/fluent2_surfaces.h) (`fluent2_info_bar`) | [![M3 Alert Banner Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/light/alert_banner_badge.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/light/alert_banner_badge.png) | [![M3 Alert Banner Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/dark/alert_banner_badge.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/dark/alert_banner_badge.png) | [![Cupertino Alert Banner Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/light/alert_banner_badge.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/light/alert_banner_badge.png) | [![Cupertino Alert Banner Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/dark/alert_banner_badge.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/dark/alert_banner_badge.png) | [![Fluent 2 InfoBar Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/light/alert_banner_badge.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/light/alert_banner_badge.png) | [![Fluent 2 InfoBar Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/dark/alert_banner_badge.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/dark/alert_banner_badge.png) |
| **Data Table / Virtualized DataGrid**<br>CDK: [`ui_datagrid_base.h`](include/ui_datagrid_base.h), [`ui_table_base.h`](include/ui_table_base.h)<br>M3: [`md3_table.h`](include/material3/md3_table.h), [`md3_sort_header.h`](include/material3/md3_sort_header.h)<br>HIG: [`cupertino_table_view.h`](include/cupertino/cupertino_table_view.h)<br>F2: [`fluent2_surfaces.h`](include/fluent2/fluent2_surfaces.h) (`fluent2_datagrid`) | [![M3 DataTable Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/light/data_table.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/light/data_table.png) | [![M3 DataTable Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/material3/dark/data_table.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/material3/dark/data_table.png) | [![Cupertino TableView Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/light/data_table.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/light/data_table.png) | [![Cupertino TableView Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/cupertino/dark/data_table.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/cupertino/dark/data_table.png) | [![Fluent 2 DataGrid Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/light/data_table.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/light/data_table.png) | [![Fluent 2 DataGrid Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/fluent2/dark/data_table.png)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/fluent2/dark/data_table.png) |

---

## 3. Vendor-Authentic Physics & Mathematical Parity

Unlike UI toolkits that approximate platform feel with generic cubic splines or frame-rate-dependent Euler integration, `c-multiplatform` implements the **exact closed-form differential, exponential-momentum, hyperbolic rubber-band, and predictive-back equations** published by Apple (`CASpringAnimation`, `UIScrollView`), Google (`MD3 Expressive Springs`, Android 14/15 `PredictiveBack`), and Microsoft (`Fluent 2 Motion & Reveal`).

Each telemetry animation below renders the live C89 widgets on the **left** and plots `c-multiplatform`'s live output markers directly over the analytical vendor reference equations on the **right** inside a real native OpenGL window (`max |dx| = 1.192e-7 < 1e-5` verified in CTest [`tests/test_screenshot_tool.c`](tests/test_screenshot_tool.c)):

### 2nd-Order Damped Harmonic Spring Oscillator (`max |dx| < 1e-6`)

[`ui_spring.h`](include/ui_spring.h), [`md3_spring.h`](include/material3/md3_spring.h), [`cupertino_spring.h`](include/cupertino/cupertino_spring.h), and [`fluent2_motion.h`](include/fluent2/fluent2_motion.h) solve the exact 2nd-order linear differential equation analytically across all three damping regimes ($\zeta = \frac{c}{2\sqrt{mk}}$, $\omega_0 = \sqrt{k/m}$):

$$m\ddot{x}(t) + c\dot{x}(t) + k\bigl(x(t) - x_{\text{target}}\bigr) = 0$$

- **Underdamped ($\zeta < 1$, e.g. `MD3_SPRING_TOKEN_BOUNCY` $\zeta = 0.50$, `CUPERTINO_SPRING_PRESET_BOUNCY` $m=1, k=180, c=12$):**
  $$x(t) = x_{\text{target}} + e^{-\zeta \omega_0 t}\left(\Delta x_0 \cos(\omega_d t) + \frac{v_0 + \zeta \omega_0 \Delta x_0}{\omega_d}\sin(\omega_d t)\right), \quad \omega_d = \omega_0\sqrt{1 - \zeta^2}$$
- **Critically Damped ($\zeta = 1$, e.g. `CUPERTINO_SPRING_PRESET_SHEET_DISMISS` $c = 2\sqrt{mk}$, zero overshoot):**
  $$x(t) = x_{\text{target}} + e^{-\omega_0 t}\bigl(\Delta x_0 + (v_0 + \omega_0 \Delta x_0)t\bigr)$$

| Spring Oscillator Telemetry — Light | Spring Oscillator Telemetry — Dark |
| :---: | :---: |
| [![Spring Oscillator Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/physics/spring_oscillator_light.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/physics/spring_oscillator_light.webp) | [![Spring Oscillator Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/physics/spring_oscillator_dark.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/physics/spring_oscillator_dark.webp) |

### `UIScrollView` Exponential Momentum, Hyperbolic Rubber-Band & Detent Projection

[`cupertino_spring.h`](include/cupertino/cupertino_spring.h) and [`cupertino_wheel.h`](include/cupertino/cupertino_wheel.h) replicate iOS/macOS scroll physics to exact analytical precision:

1. **Exponential Deceleration (`UIScrollViewDecelerationRateNormal`, $\gamma = 0.998$ per millisecond):**
   $$v(t_{\text{ms}}) = v_0 \cdot \gamma^{t_{\text{ms}}}, \qquad \Delta x(t_{\text{ms}}) = v_0 \cdot \frac{\gamma^{t_{\text{ms}}} - 1}{\ln \gamma}$$
2. **Hyperbolic Rubber-Band Edge Overscroll (`c = 0.55` constant resistance coefficient):**
   $$f(x) = \frac{x \cdot d \cdot c}{d + c \cdot x}, \qquad c = 0.55$$
3. **Closed-Form Magnetic Detent Projection (`cupertino_detent_find_nearest`):**
   $$x_{\text{proj}} = x_0 + \frac{v_0}{1 - \gamma}$$

| Scroll, Rubber-Band & 3D Wheel Telemetry — Light | Scroll, Rubber-Band & 3D Wheel Telemetry — Dark |
| :---: | :---: |
| [![Scroll Rubber-Band Wheel Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/physics/scroll_rubberband_wheel_light.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/physics/scroll_rubberband_wheel_light.webp) | [![Scroll Rubber-Band Wheel Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/physics/scroll_rubberband_wheel_dark.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/physics/scroll_rubberband_wheel_dark.webp) |

### Predictive-Back Gesture & 64-Vertex Expressive Shape Morphing

[`ui_predictive_back.h`](include/ui_predictive_back.h) and [`md3_shape_morph.h`](include/material3/md3_shape_morph.h) compute real-time edge-swipe spatial transforms across normalized swipe progress $p \in [0, 1]$:
- **`UI_PREDICTIVE_BACK_STYLE_MATERIAL3`**: Scales foreground card uniformly $1.0 \to 0.90$, morphs corner radius $0\,\text{dp} \to 28\,\text{dp}$, and interpolates 64-vertex closed polar polygons (`md3_shape_morph_interpolate`).
- **`UI_PREDICTIVE_BACK_STYLE_CUPERTINO`**: Slides foreground card across full viewport width while translating the previous route from $-30\%$ parallax offset to $0$.

| Predictive-Back & 64-Vertex Morph Telemetry — Light | Predictive-Back & 64-Vertex Morph Telemetry — Dark |
| :---: | :---: |
| [![Predictive Back Morph Light](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/physics/predictive_back_morph_light.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/physics/predictive_back_morph_light.webp) | [![Predictive Back Morph Dark](https://github.com/SamuelMarks/cc0-assets/raw/master/c-multiplatform/physics/predictive_back_morph_dark.webp)](https://github.com/SamuelMarks/cc0-assets/blob/master/c-multiplatform/physics/predictive_back_morph_dark.webp) |

```c
/* Strict ISO C89 physics evaluation with assertive ui_error_t percolation */
/* clang-format off */
#include "cupertino/cupertino_spring.h"
#include "fluent2/fluent2_motion.h"
#include "material3/md3_spring.h"
#include <stdio.h>
/* clang-format on */

ui_error_t sample_vendor_motion(float dt_sec, float cursor_x, float cursor_y,
                                float *out_hig_pos, float *out_reveal_border) {
  struct cupertino_spring hig;
  struct ui_rect btn_bounds = {24.0f, 24.0f, 160.0f, 40.0f};
  float vel = 0.0f, fill_i = 0.0f, hx = 0.0f, hy = 0.0f;
  int resting = 0;
  ui_error_t rc;

  if (!out_hig_pos || !out_reveal_border) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = cupertino_spring_init_preset(CUPERTINO_SPRING_PRESET_BOUNCY, &hig);
  if (rc != UI_ERROR_NONE) {
    fprintf(stderr, "cupertino_spring_init_preset failed: rc=%d\n", (int)rc);
    return rc;
  }
  hig.initial_position = 0.0f;
  hig.target_position = 1.0f;

  rc = cupertino_spring_evaluate(&hig, dt_sec, out_hig_pos, &vel, &resting);
  if (rc != UI_ERROR_NONE) {
    fprintf(stderr, "cupertino_spring_evaluate failed: rc=%d\n", (int)rc);
    return rc;
  }

  rc = fluent2_reveal_evaluate(cursor_x, cursor_y, &btn_bounds, 96.0f,
                               out_reveal_border, &fill_i, &hx, &hy);
  if (rc != UI_ERROR_NONE) {
    fprintf(stderr, "fluent2_reveal_evaluate failed: rc=%d\n", (int)rc);
    return rc;
  }

  return UI_ERROR_NONE;
}
```

---

## 4. Target Platforms & Multi-Language FFI Support

### Target Platforms

- **Windows Desktop:** Native Win32 API windowing ([`ui_window_backend_win32.h`](include/ui_window_backend_win32.h)), WGL OpenGL ES 2.0 / GDI / Direct3D render paths. Implemented with **zero `<windows.h>` header bloat** using minimal Win32 forward declarations and Safe CRT (`sprintf_s`, `strncpy_s`, `fopen_s`).
- **Linux & BSD:** Native **Wayland** (`libwayland-client`, `wayland-protocols`, `libxkbcommon`) and **X11** (`libX11`, `libGL` / EGL) via [`ui_window_backend_linux.h`](include/ui_window_backend_linux.h), plus headless DRM/KMS rendering.
- **macOS:** Native Cocoa / AppKit window backend ([`ui_window_backend_macos.h`](include/ui_window_backend_macos.h)), Quartz/CoreGraphics events, and `NSOpenGLContext` hardware acceleration.
- **iOS & Android:** UIKit native view backend with Retina scaling on iOS; Android NDK `NativeActivity` + EGL surface binding on Android.
- **Web (WebAssembly):** Compiled via Emscripten ([`ui_window_backend_web.h`](include/ui_window_backend_web.h)) with an **Inspectable Real HTML5 DOM** (`#app-root`) preserving browser accessibility, password autofill, and text selection.
- **DOS & Embedded Real-Time:** OpenWatcom DOS targets (`cmake/watcom_dos_toolchain.cmake`) and single-threaded cooperative RTOS/microcontroller framebuffers (`-DUI_SINGLE_THREADED=ON`).

### Multi-Language FFI Support

Because every engine structure is opaque and every function follows the standard C calling convention (`extern "C"`, scalar `ui_error_t` returns, explicit out-pointer parameters), binding to `c-multiplatform` requires **zero intermediate proxy code**:

- **Rust:** Bind via `bindgen` or `c-multiplatform-sys`:
  ```rust
  let mut app_state: *mut ui_app_state_registry = std::ptr::null_mut();
  let rc = unsafe { ui_app_state_registry_create(arena, &mut app_state) };
  assert_eq!(rc, UI_ERROR_NONE);
  ```
- **C# / .NET:** Direct P/Invoke with no C++/CLI glue:
  ```csharp
  [DllImport("c_multiplatform", CallingConvention = CallingConvention.Cdecl)]
  public static extern ui_error_t ui_ffi_app_state_set_string(string key, string val);
  ```
- **Python:** Direct `ctypes` or `cffi` interop:
  ```python
  import ctypes
  lib = ctypes.CDLL("libc_multiplatform.so")
  lib.ui_ffi_app_state_set_int.argtypes = [ctypes.c_char_p, ctypes.c_int]
  lib.ui_ffi_app_state_set_int.restype = ctypes.c_int
  assert lib.ui_ffi_app_state_set_int(b"user_score", 100) == 0
  ```
- **Go:** Zero-overhead `cgo` calls (`C.ui_ffi_app_state_set_string(...)`).
- **Swift, Zig, Node.js/Bun, Kotlin/Java (Panama FFM / JNI), and C++98–C++26:** Native C header import with zero wrapper generation.

---

## 5. Example Code: Reactive UI, Runtime Schemas & AoT C89 Ejection

### Two-Way Reactive Forms with Control Value Accessors (CVA)

```c
/* clang-format off */
#include "ui_arena.h"
#include "ui_button_base.h"
#include "ui_component.h"
#include "ui_control_value_accessor.h"
#include "ui_dom_node.h"
#include "ui_engine.h"
#include "ui_error.h"
#include "ui_form_builder.h"
#include "ui_form_control.h"
#include "ui_form_group.h"
#include "ui_input_base.h"
#include <stdio.h>
/* clang-format on */

/* Constructs a reactive sign-up form adhering strictly to C89 and ui_error_t */
ui_error_t build_signup_screen(struct ui_arena *arena,
                               struct ui_dom_node *container,
                               ui_form_group_t **out_form) {
  ui_error_t rc;
  struct ui_form_builder *fb = NULL;
  struct ui_input_base *email_input = NULL;
  struct ui_control_value_accessor email_cva;
  struct ui_button_base *submit_btn = NULL;
  struct ui_component *email_comp = NULL;
  struct ui_component *submit_comp = NULL;
  ui_form_control_t *email_ctrl = NULL;
  union ui_signal_payload default_email;

  if (arena == NULL || container == NULL || out_form == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* 1. Initialize reactive form group */
  rc = ui_form_builder_create(arena, &fb);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_form_builder_group_start(fb, "auth");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  default_email.ptr_val = (void *)"";
  rc = ui_form_builder_control(fb, "email", default_email,
                               UI_SIGNAL_TYPE_POINTER, NULL, NULL);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_form_builder_group_end(fb);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_form_builder_build(fb, out_form);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  /* 2. Instantiate CDK Input and bind its Control Value Accessor (CVA) */
  rc = ui_input_base_create(&email_input);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_input_base_get_cva(email_input, &email_cva);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_form_group_get_control(*out_form, "email", &email_ctrl);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_form_control_bind_cva(email_ctrl, &email_cva);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  /* 3. Instantiate Submit Button and mount components */
  rc = ui_button_base_create(&submit_btn);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_button_base_set_text(submit_btn, "Submit");
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_input_base_get_component(email_input, &email_comp);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_component_mount(email_comp, container);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_button_base_get_component(submit_btn, &submit_comp);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = ui_component_mount(submit_comp, container);

cleanup:
  if (fb != NULL) {
    ui_form_builder_destroy(fb);
  }
  if (rc != UI_ERROR_NONE) {
    if (email_input != NULL) {
      ui_input_base_destroy(email_input);
    }
    if (submit_btn != NULL) {
      ui_button_base_destroy(submit_btn);
    }
  }
  return rc;
}
```

### Runtime-Defined JSON Schemas & Zero-Overhead Ahead-of-Time (AoT) C89 Ejection

`c-multiplatform` supports an **isomorphic execution model**: load JSON UI schemas (aligned with OpenAPI 3.1 Schema Objects and Arazzo workflows) via [`ui_runtime_schema.h`](include/ui_runtime_schema.h) and [`ui_runtime_builder.h`](include/ui_runtime_builder.h), then eject validated interfaces straight to standalone ISO C89 `.c`/`.h` source files via [`ui_runtime_eject.h`](include/ui_runtime_eject.h):

```c
/* clang-format off */
#include "ui_error.h"
#include "ui_runtime_eject.h"
#include <stdio.h>
/* clang-format on */

ui_error_t eject_schema_to_disk(const struct ui_runtime_node *ast_root,
                                const char *form_prefix) {
  char c_filename[256];
  char h_filename[256];

  if (ast_root == NULL || form_prefix == NULL) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

#if defined(_MSC_VER)
  sprintf_s(c_filename, sizeof(c_filename), "%s.c", form_prefix);
  sprintf_s(h_filename, sizeof(h_filename), "%s.h", form_prefix);
#else
  sprintf(c_filename, "%s.c", form_prefix);
  sprintf(h_filename, "%s.h", form_prefix);
#endif

  return ui_runtime_eject_node_to_c(ast_root, form_prefix, c_filename,
                                    h_filename);
}
```

---

## 6. Design Languages, Headless CDK, Accessibility (a11y) & Internationalization (i18n)

### First-Class CMake Design-System Targets Over the Headless CDK

| CMake Target | CMake Option | Public Headers | Highlights |
| :--- | :--- | :--- | :--- |
| **`c-multiplatform::cdk`** | Always enabled | [`include/ui_*_base.h`](include/) | 120+ unstyled accessible behavioral primitives, W3C CSS layout, Signals, Forms/CVA, ARIA, and OpenGL ES 2.0 TrueType renderer. |
| **`c-multiplatform::material3`** | `UI_ENABLE_DESIGN_SYSTEM_M3` (`ON`) | [`include/material3/`](include/material3/) | Material Design 3 & Material 3 Expressive tokens, dynamic HCT palettes, radial ripples, bouncy springs, and 64-vertex shape morphing. |
| **`c-multiplatform::cupertino`** | `UI_ENABLE_DESIGN_SYSTEM_CUPERTINO` (`ON`) | [`include/cupertino/`](include/cupertino/) | Apple iOS & macOS HIG fidelity: Lamé squircles, `CASpringAnimation`, 3D cylinder wheel pickers, Dynamic Island, detented sheets, 8-spoke pull-to-refresh. |
| **`c-multiplatform::fluent2`** | `UI_ENABLE_DESIGN_SYSTEM_FLUENT2` (`ON`) | [`include/fluent2/`](include/fluent2/) | Microsoft Fluent 2 tokens, Acrylic surfaces, **Reveal Highlight** cursor-proximity radial falloff, InfoBars, SplitButtons, Flyouts, and DataGrids. |
| **`c-multiplatform::material2`** | `UI_ENABLE_DESIGN_SYSTEM_M2` (`ON`) | [`include/material2/`](include/material2/) | Classical Material Design 2 components, elevation shadows, and legacy enterprise theme parity. |
| **`c-multiplatform::sdk`** | Aggregate target | All enabled targets | Convenience umbrella target linking the CDK and every enabled design system. |

### First-Class Accessibility (a11y) & Internationalization (i18n)

- **W3C ARIA Node Graph ([`ui_aria.h`](include/ui_aria.h)):** Semantic roles (`BUTTON`, `DIALOG`, `SLIDER`, `GRID`, `ALERT`), live states (`aria-checked`, `aria-expanded`, `aria-invalid`), and properties (`aria-valuemin`, `aria-controls`).
- **Focus Management & Modal Trapping ([`ui_focus_manager.h`](include/ui_focus_manager.h), [`ui_focus_trap.h`](include/ui_focus_trap.h), [`ui_focus_ring.h`](include/ui_focus_ring.h)):** Deterministic Tab cycling, directional spatial navigation, and modal focus containment.
- **Screen-Reader Live Announcer ([`ui_live_announcer.h`](include/ui_live_announcer.h)):** Dispatches polite/assertive live announcements to Windows Narrator/NVDA, macOS VoiceOver, Linux Orca, and Web ARIA live regions.
- **Unicode BiDi & W3C CSS Logical Properties ([`ui_bidi_manager.h`](include/ui_bidi_manager.h), [`ui_css_logical.h`](include/ui_css_logical.h), [`ui_i18n.h`](include/ui_i18n.h)):** Full UAX #9 Bidirectional text (`LTR`/`RTL`), automatic flow-relative layout mirroring (`margin-inline-start`, `padding-block-end`), optional HarfBuzz complex shaping (`-DUI_USE_HARFBUZZ=ON`), and thread-safe translation catalogs.

---

## 7. Compiler, Toolchain & CMake Matrix

`c-multiplatform` enforces strict **ISO C90 (C89)** compliance with zero compiler extensions (`-ansi -pedantic`), **zero warning suppressions** (no `-Wno-*`, no `/wd*`, no `#pragma` disables, no `_CRT_SECURE_NO_WARNINGS`), **zero `<windows.h>` includes**, **zero `(void)` discards**, **100% Doxygen documentation coverage**, and **100% `greatest.h` + OOM fault-injection test coverage**.

### Tested Toolchains

- **MSVC 2005 (Visual Studio 8.0), MSVC 2022 & MSVC 2026:** Verified natively on Windows 11 and via `~/my_msvc` under Wine (`~/repos/c-ci/build_msvc_wine.sh`) at `/W4 /WX` with Safe CRT (`sprintf_s`, `strncpy_s`, `fopen_s`) and `/RTC1`, `/RTCs`, `/RTCu` stack/uninitialized runtime checks.
- **GCC (4.8 through 16+) & LLVM / Clang / AppleClang:** Verified on Linux, macOS (ARM64 & x86_64), MinGW-w64, and Cygwin under `-ansi -pedantic -Wall -Wextra -Werror -Wshadow -Wformat=2 -Wstrict-prototypes -Wmissing-prototypes -Wdeclaration-after-statement -Wvla` plus ASAN/UBSAN and `gcovr` coverage.
- **Emscripten (WebAssembly), iOS / Android NDK & OpenWatcom DOS:** Verified across browser WASM, mobile toolchains, and 16/32-bit DOS cross-compilation (`cmake/watcom_dos_toolchain.cmake`).

### Build Matrix Configuration

```bash
# Release build with Static CRT, Unicode, LTO, and shared vcpkg toolchain (no duplicate vcpkg install)
cmake -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="~/repos/vcpkg/scripts/buildsystems/vcpkg.cmake" \
  -DUI_CRT_STATIC=ON \
  -DUI_ENABLE_UNICODE=ON \
  -DUI_ENABLE_LTO=ON
```

| CMake Option | Values | Description |
| :--- | :--- | :--- |
| `UI_CRT_STATIC` | `OFF` (default) / `ON` | Windows CRT linkage: Shared (`/MD`, `/MDd`) vs Static (`/MT`, `/MTd`). |
| `UI_ENABLE_UNICODE` | `ON` (default) / `OFF` | Native `UNICODE` wide-character Win32 entrypoints vs `ANSI`. |
| `UI_SINGLE_THREADED` | `OFF` (default) / `ON` | Cooperative single-threaded execution for WASM and bare-metal RTOS targets. |
| `UI_SHARED_LIB` | `OFF` (default) / `ON` | Builds shared libraries (`.dll`, `.so`, `.dylib`) with `C_MULTIPLATFORM_EXPORT` visibility vs static archives. |
| `UI_ENABLE_LTO` | `OFF` (default) / `ON` | Enables Interprocedural / Link-Time Optimization (`CMAKE_INTERPROCEDURAL_OPTIMIZATION`). |
| `UI_MSVC_RUNTIME_CHECKS` | `""` / `RTC1` / `RTCs` / `RTCu` | Enables MSVC stack-frame (`/RTCs`) and uninitialized-variable (`/RTCu`, `/RTC1`) runtime checks in Debug builds. |
| `UI_ENABLE_DESIGN_SYSTEM_M3` | `ON` (default) / `OFF` | Builds `c-multiplatform::material3` (Material Design 3 & Expressive). |
| `UI_ENABLE_DESIGN_SYSTEM_CUPERTINO` | `ON` (default) / `OFF` | Builds `c-multiplatform::cupertino` (Apple iOS / macOS HIG). |
| `UI_ENABLE_DESIGN_SYSTEM_FLUENT2` | `ON` (default) / `OFF` | Builds `c-multiplatform::fluent2` (Microsoft Fluent 2). |
| `UI_ENABLE_DESIGN_SYSTEM_M2` | `ON` (default) / `OFF` | Builds `c-multiplatform::material2` (Material Design 2). |
| `UI_ENABLE_WAYLAND` | `ON` (default) / `OFF` | Enables native Wayland client backend alongside X11 on Linux. |
| `UI_USE_HARFBUZZ` | `OFF` (default) / `ON` | Enables HarfBuzz complex script shaping in `ui_font_manager`. |
| `UI_ENABLE_COVERAGE` | `OFF` (default) / `ON` | Enables `--coverage` instrumentation for `gcovr` line/branch verification. |
| `UI_ENABLE_ASAN` | `OFF` (default) / `ON` | Enables AddressSanitizer memory-safety instrumentation. |

---

## 8. Execution Modalities & Concurrency Architecture

1. **Multi-Threaded Multi-Reactor:** Main UI thread (`ui_execution_context`) owns DOM/CSSOM lock-free at 120 FPS; `ui_thread_pool` executes async tasks returning `ui_promise`; `ui_reactor` multiplexes `kqueue` / `epoll` / `select` I/O events.
2. **Single-Threaded Cooperative Mode (`-DUI_SINGLE_THREADED=ON`):** Replaces threads, mutexes, and atomics with deterministic synchronous ticks inside `ui_execution_context_tick()` for WebAssembly and single-core microcontrollers.
3. **Headless & E2E Automation Mode ([`ui_e2e_headless.h`](include/ui_e2e_headless.h)):** Runs full CSS layout, ARIA queries, pointer/keyboard simulation, and OOM fault-injection sweeps in CI with zero display server dependencies.
4. **Deterministic Arena & Pool Memory ([`ui_arena.h`](include/ui_arena.h)):** Per-frame layout/token allocations reset in $O(1)$ time with zero GC pauses and leak-free `goto cleanup;` error percolation.

---

## 9. Sample Applications (`examples/`) & Engineering Guides (`guides/`)

### Sample Applications ([`examples/`](examples/))

| Example Target | Directory | Demonstrated Capabilities |
| :--- | :--- | :--- |
| **`basic`** | [`examples/basic/`](examples/basic/) | Minimal strict-C89 engine bootstrap, arena lifecycle, and DOM/CSS layout pass. |
| **`window_basic`** | [`examples/window_basic/`](examples/window_basic/) | Cross-platform native OS window creation (`NSWindow`, `HWND`, X11/Wayland) and `ui_renderer_gles2` loop. |
| **`unstyled_components`** | [`examples/unstyled_components/`](examples/unstyled_components/) | Pure Headless CDK primitives (`ui_*_base`) with custom CSS token styling and full keyboard/ARIA support. |
| **`responsive_mosaic`** | [`examples/responsive_mosaic/`](examples/responsive_mosaic/) | W3C CSS Grid & Flexbox responsive breakpoints reflowing dynamically across viewport resizes. |
| **`compose_material_catalog`** | [`examples/compose_material_catalog/`](examples/compose_material_catalog/) | Side-by-side Material Design 2 & Material Design 3 interactive component catalog. |
| **`sampler`** | [`examples/sampler/`](examples/sampler/) | Multi-screen specification & theme-picker gallery browsing live CDK and Material components. |
| **`form_builder`** | [`examples/form_builder/`](examples/form_builder/) | Runtime JSON UI Schema live interpreter paired with Ahead-of-Time (AoT) C89 source code ejection. |
| **`auth_flow`** | [`examples/auth_flow/`](examples/auth_flow/) | Localized (`ui_i18n`) multi-step authentication flow with reactive `ui_form_group` validation and mock backend. |
| **`oauth2_sync_flow`** | [`examples/oauth2_sync_flow/`](examples/oauth2_sync_flow/) | Offline-first SQLite/ORM synchronization (`c-orm` + `c-abstract-http`) with OAuth2 token refresh and E2E tests. |
| **`web_hello`** | [`examples/web_hello/`](examples/web_hello/) | Emscripten WebAssembly entrypoint mounting real semantic HTML5 elements into `#app-root`. |

### Engineering Documentation ([`guides/`](guides/README.md))

| Category | Guides |
| :--- | :--- |
| **Getting Started & Architecture** | [Getting Started](guides/getting-started/) &bull; [Architecture Overview](guides/architecture/) &bull; [CDK Development](guides/cdk-development/) |
| **Core Engine & CSS** | [DOM, Components & Events](guides/dom-and-events/) &bull; [State Management (Signals)](guides/state-management/) &bull; [Layout & Styling](guides/layout-and-styling/) &bull; [Advanced CSS Engine](guides/css-engine/) |
| **UI, Design Systems & Motion** | [Design Systems (M3, Cupertino, Fluent 2)](guides/design-systems/) &bull; [Advanced Layouts](guides/advanced-layouts/) &bull; [Animation & Interaction Physics](guides/animation-and-interaction/) &bull; [Overlays & Portals](guides/overlays-and-portals/) |
| **Data, Forms & Routing** | [Data Presentation & Virtual Grids](guides/data-presentation/) &bull; [Data Visualization](guides/data-visualization/) &bull; [Forms & CVA Validation](guides/forms/) &bull; [Navigation & Routing](guides/navigation-and-routing/) |
| **Accessibility, i18n & Media** | [Accessibility (a11y)](guides/accessibility/) &bull; [Internationalization & BiDi](guides/i18n-and-localization/) &bull; [Keyboard & Shortcuts](guides/keyboard-and-shortcuts/) &bull; [Graphics & Shaders](guides/graphics-and-shaders/) &bull; [Media & Hardware](guides/media-and-hardware/) &bull; [Security & Auth](guides/security-and-auth/) |
| **Operations & FFI** | [Performance & Arena Memory](guides/performance/) &bull; [Testing & 100% Coverage QA](guides/quality-assurance/) &bull; [Assets & Media](guides/assets-and-media/) &bull; [Platform Integration & FFI Bindings](guides/platform-integration/) &bull; [Deployment](guides/deployment/) |

---

## 10. Building from Source & Reproducing Screenshots via Bento VMs

### Standard Build, Test & MSVC Wine Verification

```bash
# Configure, build, and run all 440+ CTest suites (Clang / GCC)
cmake -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON -DC_MULTIPLATFORM_BUILD_TOOLS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure

# Verify Windows MSVC (/W4 /WX, Shared /MDd & Static /MTd /RTC1) under Wine
~/repos/c-ci/build_msvc_wine.sh

# Update Doc Coverage (100%) and Test Coverage (100%) shields
python3 scripts/update_shields.py
```

### Reproducing Native OS Window Screenshots & Physics Animations (`macOS`, `Web`, `bento/debian-13`, `bento/windows-11`)

All visual assets in [`../cc0-assets/c-multiplatform`](https://github.com/SamuelMarks/cc0-assets/tree/master/c-multiplatform) are generated deterministically by [`tools/screenshot_tool`](tools/screenshot_tool/) and [`scripts/screenshot_all.sh`](scripts/screenshot_all.sh):

```bash
# 1. Capture macOS native NSWindow + OpenGL suites, 48 widget animations, 60 PNGs,
#    6 physics telemetry animations, and headless Chromium Web Inspectable DOM captures:
./scripts/screenshot_all.sh

# 2. Capture Linux (Debian 13 X11/Wayland + Mesa GLX) & Windows 11 (Win32 HWND + WGL)
#    native window framebuffers using local QEMU Bento Vagrant VMs:
./scripts/screenshot_all.sh --with-vms
# Or invoke each guest VM directly via Vagrant:
vagrant up debian-13 --provider=qemu
vagrant up windows-11 --provider=qemu
```

---

## License

Licensed under either of

- Apache License, Version 2.0 ([LICENSE-APACHE](LICENSE-APACHE) or <https://www.apache.org/licenses/LICENSE-2.0>)
- MIT license ([LICENSE-MIT](LICENSE-MIT) or <https://opensource.org/licenses/MIT>)

at your option.

### Contribution

Unless you explicitly state otherwise, any contribution intentionally submitted
for inclusion in the work by you, as defined in the Apache-2.0 license, shall be
dual licensed as above, without any additional terms or conditions.
