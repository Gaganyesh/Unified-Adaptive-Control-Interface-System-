#pragma once
#include <Arduino.h>

const char KIRA_INDEX_HTML[] PROGMEM = R"rawliteral(
<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta name="theme-color" content="#101116">
  <title>KIRA — Button Setup</title>
  <style>
    :root {
      color-scheme: dark;
      --bg: #101116;
      --surface: #181a22;
      --surface-raised: #20232d;
      --border: #2b2e39;
      --text: #f3f4f7;
      --muted: #9a9eac;
      --accent: #a895ff;
      --accent-strong: #8c75f5;
      --green: #6ed6a3;
      --red: #ff8484;
      --radius: 16px;
      font-family: Inter, ui-sans-serif, system-ui, -apple-system, BlinkMacSystemFont, "Segoe UI", sans-serif;
    }
    * { box-sizing: border-box; }
    body {
      margin: 0; min-height: 100vh;
      background: radial-gradient(ellipse at 70% -20%, rgba(116, 94, 210, .16), transparent 42%), var(--bg);
      color: var(--text);
    }
    button, select { font: inherit; }
    .app { width: min(1120px, calc(100% - 40px)); margin: 0 auto; padding: 32px 0 64px; }
    .topbar, .brand, .connection, .section-heading, .button-heading, .editor-header, .field-heading, .actions { display: flex; align-items: center; }
    .topbar, .section-heading, .editor-header, .field-heading { justify-content: space-between; }
    .brand { gap: 12px; }
    .brand-mark {
      display: grid; width: 42px; height: 42px; place-items: center;
      border: 1px solid rgba(168, 149, 255, .4); border-radius: 13px;
      background: rgba(168, 149, 255, .12); color: var(--accent);
      font-size: 15px; font-weight: 800; letter-spacing: .08em;
    }
    .brand-name { font-size: 18px; font-weight: 750; letter-spacing: .16em; }
    .brand-subtitle { margin-top: 3px; color: var(--muted); font-size: 12px; }
    .connection { gap: 9px; padding: 9px 12px; border: 1px solid var(--border); border-radius: 999px; color: var(--muted); font-size: 12px; }
    .status-dot { width: 8px; height: 8px; border-radius: 50%; background: #777b89; }
    .status-dot.online { background: var(--green); box-shadow: 0 0 12px rgba(110, 214, 163, .45); }
    .status-dot.error { background: var(--red); }
    main { padding-top: 62px; }
    .eyebrow { margin: 0 0 10px; color: var(--accent); font-size: 11px; font-weight: 750; letter-spacing: .16em; text-transform: uppercase; }
    h1 { margin: 0; font-size: clamp(30px, 5vw, 44px); letter-spacing: -.04em; }
    .intro { max-width: 650px; margin: 13px 0 0; color: var(--muted); line-height: 1.65; }
    .section-heading { margin: 42px 0 16px; }
    .section-heading h2 { margin: 0; font-size: 17px; }
    .section-heading p { margin: 5px 0 0; color: var(--muted); font-size: 13px; }
    .text-button, .primary-button, .secondary-button { border: 1px solid var(--border); border-radius: 10px; cursor: pointer; transition: background .16s ease, border-color .16s ease, transform .16s ease; }
    .text-button, .secondary-button { padding: 9px 13px; background: var(--surface); color: var(--text); }
    .text-button:hover, .secondary-button:hover { border-color: #55596a; background: var(--surface-raised); }
    .primary-button { padding: 10px 16px; border-color: transparent; background: var(--accent-strong); color: #fff; font-weight: 700; }
    .primary-button:hover { background: #9b87ff; transform: translateY(-1px); }
    button:disabled { cursor: not-allowed; opacity: .48; transform: none !important; }
    .button-grid { display: grid; grid-template-columns: repeat(3, minmax(0, 1fr)); gap: 14px; }
    .button-card { min-height: 154px; padding: 18px; border: 1px solid var(--border); border-radius: var(--radius); background: linear-gradient(145deg, rgba(32, 35, 45, .96), rgba(24, 26, 34, .96)); }
    .button-heading { justify-content: space-between; gap: 12px; }
    .button-heading h3 { margin: 0; font-size: 15px; }
    .button-id { color: var(--muted); font-size: 11px; letter-spacing: .08em; }
    .badge { padding: 5px 8px; border: 1px solid var(--border); border-radius: 999px; color: var(--muted); font-size: 10px; white-space: nowrap; }
    .badge.ready { border-color: rgba(110, 214, 163, .25); color: var(--green); }
    .badge.locked { color: #b7bac5; }
    .button-summary { min-height: 35px; margin: 18px 0 14px; color: var(--muted); font-size: 12px; line-height: 1.5; }
    .button-card .text-button { width: 100%; }
    .notice, .empty-state { border: 1px solid var(--border); border-radius: var(--radius); background: rgba(24, 26, 34, .85); }
    .notice { display: none; margin-top: 18px; padding: 14px 16px; color: var(--muted); font-size: 13px; line-height: 1.6; }
    .notice.visible { display: block; }
    .notice.error { border-color: rgba(255, 132, 132, .35); color: #ffc0c0; }
    .notice.success { border-color: rgba(110, 214, 163, .3); color: #a9edca; }
    .empty-state { grid-column: 1 / -1; padding: 28px; color: var(--muted); line-height: 1.6; text-align: center; }
    .editor { display: none; margin-top: 22px; padding: 22px; border: 1px solid var(--border); border-radius: var(--radius); background: var(--surface); }
    .editor.open { display: block; }
    .editor-header { gap: 16px; margin-bottom: 20px; }
    .editor-header h2 { margin: 0; font-size: 18px; }
    .editor-header p { margin: 5px 0 0; color: var(--muted); font-size: 13px; }
    .fields { display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 14px; }
    .field { padding: 16px; border: 1px solid var(--border); border-radius: 12px; background: #14161d; }
    .field-heading { margin-bottom: 12px; }
    .field-heading label { font-size: 13px; font-weight: 650; }
    .optional { color: var(--muted); font-size: 11px; }
    select { width: 100%; padding: 11px 12px; border: 1px solid var(--border); border-radius: 9px; outline: none; background: var(--surface-raised); color: var(--text); }
    select:focus { border-color: var(--accent); }
    .actions { justify-content: flex-end; gap: 10px; margin-top: 18px; }
    .footer-note { margin-top: 30px; color: #777b89; font-size: 12px; line-height: 1.6; }
    @media (max-width: 760px) { .button-grid { grid-template-columns: repeat(2, minmax(0, 1fr)); } main { padding-top: 44px; } }
    @media (max-width: 520px) { .app { width: min(100% - 28px, 1120px); padding-top: 20px; } .brand-subtitle { display: none; } .connection { padding: 8px 10px; } .button-grid, .fields { grid-template-columns: 1fr; } .section-heading { align-items: flex-start; gap: 12px; } .editor { padding: 16px; } }
  </style>
</head>
<body>
  <div class="app">
    <header class="topbar">
      <div class="brand" aria-label="KIRA">
        <div class="brand-mark">K</div>
        <div>
          <div class="brand-name">KIRA</div>
          <div class="brand-subtitle">Unified Multimedia Controller</div>
        </div>
      </div>
      <div class="connection" aria-live="polite">
        <span id="statusDot" class="status-dot"></span>
        <span id="connectionText">Connecting to device…</span>
      </div>
    </header>
    <main>
      <p class="eyebrow">Device setup</p>
      <h1>Button programming</h1>
      <p class="intro">Configure the actions KIRA reports as supported. Changes are saved to the device; the browser only shows success after the ESP32 confirms the save.</p>
      <section aria-labelledby="buttonsTitle">
        <div class="section-heading">
          <div>
            <h2 id="buttonsTitle">Physical buttons</h2>
            <p id="buttonCount">Loading button configuration from KIRA…</p>
          </div>
          <button id="refreshButton" class="text-button" type="button">Refresh</button>
        </div>
        <div id="buttonGrid" class="button-grid" aria-live="polite"></div>
        <div id="notice" class="notice" role="status"></div>
        <section id="editor" class="editor" aria-labelledby="editorTitle">
          <div class="editor-header">
            <div>
              <h2 id="editorTitle">Edit button</h2>
              <p>Choose an action for each press type supported by this button.</p>
            </div>
            <button id="closeEditor" class="text-button" type="button" aria-label="Close editor">Close</button>
          </div>
          <div id="fields" class="fields"></div>
          <div class="actions">
            <button id="cancelButton" class="secondary-button" type="button">Cancel</button>
            <button id="saveButton" class="primary-button" type="button">Save to KIRA</button>
          </div>
        </section>
      </section>
      <p class="footer-note">Wi-Fi and Bluetooth mode buttons are intentionally not listed here: the current firmware uses them for mode switching. Only controls marked programmable can be edited here. The firmware must also implement the selected actions for them to take effect.</p>
    </main>
  </div>
  <script>
    "use strict";
    const API = { buttons: "/api/buttons" };
    const EVENT_FIELDS = [
      { key: "singlePress", label: "Single press" },
      { key: "longPress", label: "Long press" }
    ];
    const NO_ACTION = { type: "none", action: "none" };
    let buttonData = [], selectedButton = null, isSaving = false, isLoading = false;
    const grid = document.getElementById("buttonGrid");
    const count = document.getElementById("buttonCount");
    const notice = document.getElementById("notice");
    const editor = document.getElementById("editor");
    const fields = document.getElementById("fields");
    const saveButton = document.getElementById("saveButton");
    const refreshButton = document.getElementById("refreshButton");

    function setConnection(state, text) {
      document.getElementById("connectionText").textContent = text;
      document.getElementById("statusDot").className = "status-dot" + (state ? " " + state : "");
    }
    function showNotice(message, type) {
      notice.textContent = message;
      notice.className = "notice visible" + (type ? " " + type : "");
    }
    function clearNotice() { notice.textContent = ""; notice.className = "notice"; }

    async function readJson(response) {
      let body;
      try { body = await response.json(); } catch { throw new Error("The device returned an invalid or empty JSON response."); }
      if (!response.ok || body.ok === false) { throw new Error(body.error || `Request failed (HTTP ${response.status}).`); }
      return body;
    }

    async function loadButtons(options = {}) {
      if (isLoading || (isSaving && !options.afterSave)) return;
      isLoading = true; refreshButton.disabled = true;
      if (!options.keepNotice) clearNotice();
      setConnection("", "Connecting to device…");
      count.textContent = "Loading button configuration from KIRA…";
      grid.replaceChildren(); closeEditor();
      try {
        const response = await fetch(API.buttons, { method: "GET", headers: { "Accept": "application/json" }, cache: "no-store" });
        const data = await readJson(response);
        if (!Array.isArray(data.buttons)) throw new Error("Button API response is missing the buttons array.");
        buttonData = data.buttons;
        setConnection("online", "KIRA connected");
        renderButtons();
      } catch (error) {
        buttonData = []; setConnection("error", "KIRA API unavailable");
        count.textContent = "Could not load button configuration.";
        const errorBox = document.createElement("div");
        errorBox.className = "empty-state";
        errorBox.textContent = `${error.message} Confirm that the ESP32 is serving this page and implements GET /api/buttons.`;
        grid.append(errorBox);
      } finally {
        isLoading = false; refreshButton.disabled = false;
      }
    }

    function renderButtons() {
      const total = buttonData.length;
      count.textContent = `${total} button${total === 1 ? "" : "s"} reported by device`;
      grid.replaceChildren();
      if (total === 0) {
        const empty = document.createElement("div");
        empty.className = "empty-state";
        empty.textContent = "The device did not report any buttons.";
        grid.append(empty); return;
      }
      for (const button of buttonData) {
        if (!button || typeof button !== "object") continue;
        const card = document.createElement("article");
        card.className = "button-card";
        const heading = document.createElement("div");
        heading.className = "button-heading";
        const titleGroup = document.createElement("div");
        const title = document.createElement("h3");
        title.textContent = button.label || button.id || "Unnamed button";
        const id = document.createElement("div");
        id.className = "button-id";
        id.textContent = button.id || "";
        titleGroup.append(title, id);
        const badge = document.createElement("span");
        const programmable = button.programmable === true;
        badge.className = "badge " + (programmable ? "ready" : "locked");
        badge.textContent = programmable ? "Programmable" : "Fixed control";
        heading.append(titleGroup, badge);
        const summary = document.createElement("p");
        summary.className = "button-summary";
        summary.textContent = describeConfig(button.config, button.actions);
        const edit = document.createElement("button");
        edit.className = "text-button";
        edit.type = "button";
        edit.textContent = programmable ? "Configure" : "Fixed in firmware";
        edit.disabled = !programmable;
        edit.addEventListener("click", () => openEditor(button));
        card.append(heading, summary, edit);
        grid.append(card);
      }
    }

    function isNoAction(action) { return !!action && action.type === NO_ACTION.type && action.action === NO_ACTION.action; }

    function getActionLabel(action, actions) {
      if (!action) return "Not configured";
      if (isNoAction(action)) return "No action";
      const matchingAction = Array.isArray(actions) ? actions.find(item => item && item.type === action.type && item.action === action.action) : null;
      return matchingAction?.label || action.label || `${action.type || "Action"}: ${action.action || "unknown"}`;
    }

    function describeConfig(config, actions) {
      if (!config || typeof config !== "object") return "No configuration reported by device.";
      const parts = EVENT_FIELDS.map(({ key, label }) => {
        if (!Object.prototype.hasOwnProperty.call(config, key)) return null;
        return `${label}: ${getActionLabel(config[key], actions)}`;
      }).filter(Boolean);
      return parts.length ? parts.join(" · ") : "No actions assigned.";
    }

    function openEditor(button) {
      if (!button || button.programmable !== true) return;
      selectedButton = button; clearNotice();
      document.getElementById("editorTitle").textContent = `Configure ${button.label || button.id || "button"}`;
      fields.replaceChildren();
      const supportedEvents = Array.isArray(button.events) ? button.events : [];
      const actions = Array.isArray(button.actions) ? button.actions : [];
      for (const event of EVENT_FIELDS) {
        if (!supportedEvents.includes(event.key)) continue;
        const field = document.createElement("div");
        field.className = "field";
        const heading = document.createElement("div");
        heading.className = "field-heading";
        const label = document.createElement("label");
        label.textContent = event.label;
        const optional = document.createElement("span");
        optional.className = "optional"; optional.textContent = "Optional";
        heading.append(label, optional);
        const select = document.createElement("select");
        select.dataset.event = event.key;
        select.setAttribute("aria-label", event.label);
        const current = button.config && button.config[event.key];
        const noneAction = actions.find(isNoAction) || NO_ACTION;
        const noneOption = document.createElement("option");
        noneOption.value = JSON.stringify(noneAction);
        noneOption.textContent = "No action";
        select.append(noneOption);
        let currentValueFound = !current || isNoAction(current);
        for (const action of actions) {
          if (!action || typeof action.type !== "string" || typeof action.action !== "string" || isNoAction(action)) continue;
          const option = document.createElement("option");
          option.value = JSON.stringify({ type: action.type, action: action.action });
          option.textContent = action.label || `${action.type}: ${action.action}`;
          if (current && current.type === action.type && current.action === action.action) {
            option.selected = true; currentValueFound = true;
          }
          select.append(option);
        }
        if (current && !currentValueFound && typeof current.type === "string" && typeof current.action === "string") {
          const existingOption = document.createElement("option");
          existingOption.value = JSON.stringify({ type: current.type, action: current.action });
          existingOption.textContent = `Currently saved: ${current.type} / ${current.action}`;
          existingOption.selected = true;
          select.append(existingOption);
        }
        field.append(heading, select);
        fields.append(field);
      }
      if (fields.children.length === 0) {
        const message = document.createElement("div");
        message.className = "empty-state";
        message.textContent = "The device has not reported configurable press events for this button.";
        fields.append(message);
        saveButton.disabled = true;
      } else { saveButton.disabled = false; }
      editor.classList.add("open");
      editor.scrollIntoView({ behavior: "smooth", block: "nearest" });
    }

    function closeEditor() {
      editor.classList.remove("open"); selectedButton = null; fields.replaceChildren();
      if (!isSaving) saveButton.disabled = false;
    }

    async function saveConfiguration() {
      if (!selectedButton || isSaving) return;
      const buttonId = selectedButton.id;
      if (typeof buttonId !== "string" || !buttonId) { showNotice("Cannot save: the selected button has no valid ID.", "error"); return; }
      const config = {};
      try {
        for (const select of fields.querySelectorAll("select[data-event]")) {
          const parsed = JSON.parse(select.value);
          if (!parsed || typeof parsed.type !== "string" || typeof parsed.action !== "string") throw new Error(`Invalid selection for ${select.dataset.event}.`);
          config[select.dataset.event] = parsed;
        }
      } catch (error) { showNotice(`Cannot save configuration: ${error.message}`, "error"); return; }
      if (Object.keys(config).length === 0) { showNotice("There are no supported press events to save.", "error"); return; }
      isSaving = true; saveButton.disabled = true; refreshButton.disabled = true; saveButton.textContent = "Saving…"; clearNotice();
      try {
        const response = await fetch(API.buttons, {
          method: "POST", headers: { "Content-Type": "application/json", "Accept": "application/json" },
          body: JSON.stringify({ button: buttonId, ...config })
        });
        await readJson(response);
        closeEditor();
        await loadButtons({ keepNotice: true, afterSave: true });
        showNotice("Configuration saved and confirmed by KIRA.", "success");
      } catch (error) { showNotice(`Save failed: ${error.message}`, "error"); }
      finally { isSaving = false; saveButton.disabled = false; saveButton.textContent = "Save to KIRA"; refreshButton.disabled = false; }
    }

    document.getElementById("refreshButton").addEventListener("click", () => loadButtons());
    document.getElementById("closeEditor").addEventListener("click", closeEditor);
    document.getElementById("cancelButton").addEventListener("click", closeEditor);
    saveButton.addEventListener("click", saveConfiguration);
    loadButtons();
  </script>
</body>
</html>
)rawliteral";