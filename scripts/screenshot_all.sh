#!/usr/bin/env bash
#
# screenshot_all.sh
# End-to-end native OS window framebuffer & Web Inspectable DOM screenshot/animation
# orchestrator across macOS (host Cocoa NSWindow + OpenGL), Web (headless Chromium),
# Linux (Bento debian-13 QEMU VM + Xvfb/Openbox + GLX), and Windows 11 (Bento
# windows-11 QEMU VM + Win32 HWND + WGL OpenGL).
#
# Outputs to ../cc0-assets/c-multiplatform/
#

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build"
OUTPUT_BASE="${ROOT_DIR}/../cc0-assets/c-multiplatform"
WITH_VMS=0
EXTRA_ARGS=()

for arg in "$@"; do
  if [ "$arg" = "--with-vms" ]; then
    WITH_VMS=1
  else
    EXTRA_ARGS+=("$arg")
  fi
done

echo "==> [1/4] Building screenshot_tool..."
cmake -B "${BUILD_DIR}" -S "${ROOT_DIR}" -DC_MULTIPLATFORM_BUILD_TOOLS=ON
cmake --build "${BUILD_DIR}" --target screenshot_tool -j 8

echo "==> [2/4] Capturing macOS Native NSWindow + OpenGL suites, Widget Matrix & Physics Telemetry..."
if [ ${#EXTRA_ARGS[@]} -gt 0 ]; then
  "${BUILD_DIR}/bin/screenshot_tool" --output-base "${OUTPUT_BASE}" "${EXTRA_ARGS[@]}"
else
  "${BUILD_DIR}/bin/screenshot_tool" --output-base "${OUTPUT_BASE}"
fi

echo "==> [3/4] Exporting & Capturing WebAssembly Inspectable HTML5 DOM (#app-root)..."
WEB_DOM_DIR="${BUILD_DIR}/web_dom_export"
"${BUILD_DIR}/bin/screenshot_tool" --emit-web-dom "${WEB_DOM_DIR}" --platforms-only --no-switch-anim --output-base "${BUILD_DIR}/web_tmp_unused" >/dev/null || true

CHROME_BIN=""
for cand in \
  "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome" \
  "/Applications/Chromium.app/Contents/MacOS/Chromium" \
  "$(command -v chromium 2>/dev/null || true)" \
  "$(command -v google-chrome 2>/dev/null || true)"; do
  if [ -n "${cand}" ] && [ -x "${cand}" ]; then
    CHROME_BIN="${cand}"
    break
  fi
done

mkdir -p "${OUTPUT_BASE}/platforms"
if [ -n "${CHROME_BIN}" ]; then
  for theme in light dark; do
    "${CHROME_BIN}" --headless=new --disable-gpu --hide-scrollbars \
      --window-size=1040,640 \
      --screenshot="${OUTPUT_BASE}/platforms/web_${theme}.png" \
      "file://${WEB_DOM_DIR}/web_${theme}.html" >/dev/null 2>&1
  done
  echo "    Captured platforms/web_{light,dark}.png via headless Chrome."
elif command -v npx >/dev/null 2>&1; then
  node -e "
    const { chromium } = require('playwright');
    (async () => {
      const b = await chromium.launch();
      const p = await b.newPage({ viewport: { width: 1040, height: 640 } });
      for (const t of ['light', 'dark']) {
        await p.goto('file://${WEB_DOM_DIR}/web_' + t + '.html');
        await p.screenshot({ path: '${OUTPUT_BASE}/platforms/web_' + t + '.png' });
      }
      await b.close();
    })();
  "
  echo "    Captured platforms/web_{light,dark}.png via Playwright Chromium."
else
  echo "    WARNING: Neither Chrome nor Playwright found for Web DOM capture."
fi

if [ "${WITH_VMS}" -eq 1 ]; then
  echo "==> [4/4] Capturing Linux (bento/debian-13) & Windows 11 (bento/windows-11) Native Window Framebuffers..."
  (
    cd "${ROOT_DIR}"
    vagrant up debian-13 --provider=qemu
    SSH_CFG="$(mktemp)"
    vagrant ssh-config debian-13 > "${SSH_CFG}"
    scp -F "${SSH_CFG}" \
      debian-13:/tmp/linux_screenshots/platforms/linux_light.png \
      debian-13:/tmp/linux_screenshots/platforms/linux_dark.png \
      "${OUTPUT_BASE}/platforms/"
    rm -f "${SSH_CFG}"
    vagrant halt debian-13
  )
  echo "    Captured platforms/linux_{light,dark}.png from bento/debian-13."

  if [ -d "${HOME}/my_msvc/bin" ]; then
    (
      cd "${ROOT_DIR}"
      ARCH_BIN="${HOME}/my_msvc/bin/arm64"
      [ ! -d "${ARCH_BIN}" ] && ARCH_BIN="${HOME}/my_msvc/bin/x64"
      export PATH="${ARCH_BIN}:${PATH}"
      export WINEDEBUG=-all
      WIN_BUILD="$(mktemp -d /tmp/build_msvc_win11.XXXXXX)"
      cmake -S "${ROOT_DIR}" -B "${WIN_BUILD}" \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_SYSTEM_NAME=Windows \
        -DCMAKE_C_COMPILER=cl \
        -DCMAKE_CXX_COMPILER=cl \
        -DBUILD_SHARED_LIBS=OFF \
        -DUI_CRT_STATIC=ON \
        -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded \
        -DCMAKE_INTERPROCEDURAL_OPTIMIZATION=OFF \
        -DBUILD_TESTING=OFF \
        -DC_MULTIPLATFORM_BUILD_TOOLS=ON \
        -DC_MULTIPLATFORM_BUILD_EXAMPLES=OFF
      cmake --build "${WIN_BUILD}" --target screenshot_tool --parallel 4
      vagrant up windows-11 --provider=qemu
      SSH_CFG="$(mktemp)"
      vagrant ssh-config windows-11 > "${SSH_CFG}"
      scp -F "${SSH_CFG}" "${WIN_BUILD}/bin/screenshot_tool.exe" windows-11:C:/Users/vagrant/screenshot_tool.exe
      ssh -F "${SSH_CFG}" windows-11 '
        Remove-Item -Recurse -Force C:\Users\vagrant\win_shots -ErrorAction SilentlyContinue;
        Remove-Item -Force C:\Users\vagrant\cap.log, C:\Users\vagrant\cap.done -ErrorAction SilentlyContinue;
        Set-Content -Path C:\Users\vagrant\run_cap.bat -Encoding Ascii -Value "@echo off`r`nC:\Users\vagrant\screenshot_tool.exe --output-base C:/Users/vagrant/win_shots --platforms-only --platform-tag windows > C:\Users\vagrant\cap.log 2>&1`r`necho %ERRORLEVEL% > C:\Users\vagrant\cap.done";
        schtasks /Create /TN CapWin /TR "C:\Users\vagrant\run_cap.bat" /SC ONCE /ST 00:00 /RU vagrant /IT /F;
        schtasks /Run /TN CapWin;
        for ($i = 0; $i -lt 60; $i++) { if (Test-Path C:\Users\vagrant\cap.done) { break }; Start-Sleep -Seconds 1 }
      '
      scp -F "${SSH_CFG}" \
        "windows-11:C:/Users/vagrant/win_shots/platforms/windows_light.png" \
        "windows-11:C:/Users/vagrant/win_shots/platforms/windows_dark.png" \
        "${OUTPUT_BASE}/platforms/"
      rm -f "${SSH_CFG}"
      rm -rf "${WIN_BUILD}"
      vagrant halt windows-11
    )
    echo "    Captured platforms/windows_{light,dark}.png from bento/windows-11."
  fi
else
  echo "==> [4/4] Skipping QEMU Bento VM captures (pass --with-vms to run debian-13 & windows-11)."
fi

echo "==> Done! Assets written to: ${OUTPUT_BASE}"
