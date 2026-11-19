// Desktop-only tweaks. scripts/copy-web.mjs adds this to the copied
// index.html after main.js, so `game` (declared in main.js) is available.
// Listeners run in the capture phase so they can stop the browser versions in
// main.js from also running.
(() => {
  const appWindow = window.__TAURI__?.window.getCurrentWindow();

  // a game has no browser right-click menu
  window.addEventListener('contextmenu', e => e.preventDefault());

  // F toggles real fullscreen on the window (browser fullscreen inside a
  // webview can stay window-sized); Esc leaves it
  window.addEventListener('keydown', async e => {
    const toggle = e.key === 'f' || e.key === 'F';
    if (!toggle && e.key !== 'Escape') return;
    if (toggle) e.stopImmediatePropagation();
    if (!appWindow || e.repeat) return;
    const fullscreen = await appWindow.isFullscreen();
    if (toggle || fullscreen) await appWindow.setFullscreen(toggle ? !fullscreen : false);
  }, true);

  // pointer lock (capturing the mouse on click) is handled by input.js
})();
