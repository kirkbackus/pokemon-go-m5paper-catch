"use strict";

const status = document.querySelector("#copy-status");
const ports = { windows: "COM7", macos: "/dev/cu.usbmodem101", linux: "/dev/ttyACM0" };
const platform = document.querySelector("#platform");
const flashCommand = document.querySelector("#flash-command");
const portName = document.querySelector("#port-name");

if (platform && flashCommand && portName) {
  platform.closest(".port-example").hidden = false;
  platform.addEventListener("change", () => {
    const port = ports[platform.value] || ports.windows;
    flashCommand.textContent = "python -m platformio run -e papercolor -t upload --upload-port " + port;
    portName.textContent = port;
    if (status) status.textContent = "";
  });
}

for (const button of document.querySelectorAll("[data-copy]")) {
  const label = button.textContent;
  let resetTimer = 0;
  button.hidden = false;
  button.addEventListener("click", async () => {
    const code = document.getElementById(button.dataset.copy);
    if (!code) return;
    window.clearTimeout(resetTimer);
    button.disabled = true;
    try {
      if (!navigator.clipboard || !window.isSecureContext) throw new Error("Clipboard unavailable");
      await navigator.clipboard.writeText(code.textContent);
      button.textContent = "Copied";
      if (status) status.textContent = button.dataset.copy === "build-command"
        ? "Build commands copied."
        : "Upload command copied. Replace the example USB port before uploading.";
      resetTimer = window.setTimeout(() => { button.textContent = label; }, 1800);
    } catch {
      button.textContent = label;
      const selection = window.getSelection();
      if (selection) {
        const range = document.createRange();
        range.selectNodeContents(code);
        selection.removeAllRanges();
        selection.addRange(range);
      }
      if (status) status.textContent = "Clipboard access is unavailable. The command is selected; copy it with your keyboard.";
    } finally {
      button.disabled = false;
    }
  });
}

for (const pre of document.querySelectorAll(".code-panel pre")) {
  pre.tabIndex = 0;
  pre.setAttribute("aria-label", "Terminal commands. Scroll horizontally if needed.");
}
