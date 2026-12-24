// 3DS specific behaviour. Everything else is the unmodified game.
(() => {
    const N = __native;
    // The original's usage statistics and error reports stay off: this port never reports to the author's forms.
    // Feedback about this port goes to its own GitHub page, never to the author's form. The QR code is from tools/make_qr.py.
    const FEEDBACK = "https://github.com/deathbygin/tamaweb-3ds/issues", FEEDBACK_QR = "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAWgAAAFoAQAAAABSnlx4AAABz0lEQVR42u3b7WrDMAxAUb3/S2s0sT7TFBarsMFtR2DN8X7MWJYUV/Q3L0Gj0Wj0X9JyvvT187ocH13uosd0+tefzsad7wrR+/qYG9V1OUasAXFFT+tzQawRthDQX9TiE2RThP6GXmPWL+XmbaxCP9a2u75/3+3F6Ifak0MPQBbsP+Wa6KdaLAJFuLe91j5uawe9p0vkiXkqd9CTOpaCpY4WkdKSQc/oM2HRuIqn7yujEfScVonPLNREvbRmCj2mlxCbmIj1aadFz2n1rVU09QB8KYgoelBHc6WFIt8HSnWE3tU51Pt49636Rw/okrHbIC9Ve6xC72mTDuy2aNRG6Ckd2bhHoEhl4uEQekxLyh5tR400Ut/sxejHei0EV5GblwYMekiL5jLI4734H+m5JnpTe4JYKyLrJip6UvuDztLrKm1d9KA2acXopXsrih7U0VDx+qh1bwU9q3tZGt3b9EQOPaNtF80ng7Tssa36R2/pVOj7iaDYWfsUond1nO6UiPwRhtDT2h8JpWcU0b29OY2Ffq7T2aD39VI7cIue0JHIlERSrgec0SM6Ze2pe6voaZ2OBtVsxjuM6EGdKyHJX0bpD+XQE5rvkKHRaPS/0z8UlSEgEmMaDAAAAABJRU5ErkJggg==";
    App.sendFeedback = () => App.displayConfirm(`<div style="text-align: center"><small>Feedback page:</small><br><img src="${FEEDBACK_QR}" style="width: 72px; height: 72px; image-rendering: pixelated"><br><small>on our GitHub</small></div>`, [
        { name: "open", onclick: () => { N.openURL?.(FEEDBACK); } }, { name: "back", class: "back-btn", onclick: () => {} }]);
    const displayList = App.displayList;
    App.displayList = function (items, ...a) { for (const i of items) if (i && i.name === "send feedback") i.onclick = () => { App.sendFeedback(); return true; }; return displayList.call(this, items, ...a); };
    App.sendAnalytics = () => {}; App.sendErrorLog = () => {};
    // ---- platform services the browser provided ----
    const H = __hooks, T = "tw:missing";
    N.imgReg(T, N.b64d("iVBORw0KGgoAAAANSUhEUgAAABAAAAAQCAYAAAAf8/9hAAAAAXNSR0IArs4c6QAAAARnQU1BAACxjwv8YQUAAAAJcEhZcwAADsMAAA7DAcdvqGQAAAAYdEVYdFNvZnR3YXJlAFBhaW50Lk5FVCA1LjEuNBLfpoMAAAC2ZVhJZklJKgAIAAAABQAaAQUAAQAAAEoAAAAbAQUAAQAAAFIAAAAoAQMAAQAAAAIAAAAxAQIAEAAAAFoAAABphwQAAQAAAGoAAAAAAAAAYAAAAAEAAABgAAAAAQAAAFBhaW50Lk5FVCA1LjEuNAADAACQBwAEAAAAMDIzMAGgAwABAAAAAQAAAAWgBAABAAAAlAAAAAAAAAACAAEAAgAEAAAAUjk4AAIABwAEAAAAMDEwMAAAAADX5rshveZftAAAADNJREFUOE9jZGBg+M+ABxzHL83AhC5AKhg1YDAYwHic4T/eiLZkYEQXQgEUu2DUgMFgAABKkwXjX3A3rgAAAABJRU5ErkJggg=="));                           // the game's own "missing sprite" picture
    H.spriteSrc = (u) => App.checkResourceOverride(u);   // mods can replace any sprite
    document.addEventListener("DOMContentLoaded", () => { globalThis.localStorage = undefined; }); // saves go to the SD card once, not to a second in-browser copy
    // File pickers list what the player put in sdmc:/3ds/Tamaweb/import.
    __ui.openFile = (input) => {
        const names = N.importList?.() || [], want = input.id === "shell-image-file" ? /\.(png|jpe?g|gif|bmp)$/i : null;
        const l = names.filter((n) => !want || want.test(n)).sort();
        if (!l.length) return App.displayPopup("No files found. Copy them to <b>/3ds/Tamaweb/import</b> on the SD card first.", 5000);
        const d = App.displayList([{ name: "Files in the import folder:", type: "info" }, ...l.map((n) => ({ name: n.replace(/[<&]/g, "_"), onclick: () => {
            const b = N.importRead(n); d.close?.();
            if (!b) { App.displayPopup("Could not read that file."); return true; }
            const type = /\.png$/i.test(n) ? "image/png" : /\.jpe?g$/i.test(n) ? "image/jpeg" : /\.gif$/i.test(n) ? "image/gif" : "text/plain";
            input.files = [new File([b], n, { type })]; __ui.changed(input); return true;
        } }))]);
    };
    __ui.exported = (path, name) => { if (path) App.displayPopup(`Saved to the SD card:<br><small style="word-break: break-all">${path}</small>`, 4000); else App.displayPopup("Could not write to the SD card."); };
    // Colour picker: three sliders and a preview.
    __ui.openColor = (input) => {
        const v = /^#[0-9a-f]{6}$/i.test(input.value) ? input.value : "#ffdead", rgb = [1, 3, 5].map((i) => parseInt(v.slice(i, i + 2), 16));
        const hex = () => "#" + rgb.map((n) => Math.round(n).toString(16).padStart(2, "0")).join("");
        const d = App.displayEmpty("bg-white flex flex-dir-col inner-padding flex-gap-1"); d.style.background = "var(--prim-clr-b-bg)";
        d.innerHTML = `<div class="tw-preview" style="height: 40px; flex-shrink: 0; border-radius: 10px; border: 2px solid var(--prim-clr-b-border); background: ${v}"></div>` + ["Red", "Green", "Blue"].map((n, i) => `<div>${n}<input type="range" min="0" max="255" value="${rgb[i]}" style="width: 100%"></div>`).join("") + `<button class="generic-btn stylized primary solid">ok</button>`;
        d.querySelectorAll("input").forEach((e, i) => (e.oninput = () => { rgb[i] = +e.value; d.querySelector(".tw-preview").style.background = hex(); }));
        d.querySelector("button").onclick = () => { input.value = hex(); __ui.changed(input); d.close(); };
    };
    // Saving on exit, called by the platform layer.
    globalThis.__exit = () => { try { if (App.pet) { App.temp.lastSaved = 0; App.save(true); } } catch (e) { console.error(e); } };
    // Native versions of two pixel-heavy helpers (same results, see engine/canvas.cpp and images.cpp).
    if (!globalThis.__noNative) {
        const hex = (h) => { h = h.replace("#", ""); if (h.length === 3) h = h.split("").map((c) => c + c).join(""); return parseInt(h, 16); };
        recolorImage = function (img, colors) { if (!img.naturalWidth || !img.naturalHeight) return img; const flat = []; for (const [a, b] of colors) flat.push(hex(a), hex(b)); const src = N.recolor.call(img, img, colors.toString(), flat); if (src === null) return img; const o = new Image(); o.src = src; return o; };
        recolorImage.cache = [];
        Drawer.prototype.sorted = function (l) { return N.sortObjects(l, Object2d.DEPTH_MODE.y) ? l : l.sort(this.compareRenderOrder); };
        Drawer.prototype.drawSprite = function (o, x, y) { N.drawSprite(this.context, o, x, y); };
    }
})();
