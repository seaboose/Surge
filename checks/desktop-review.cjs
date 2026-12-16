// Drive an extracted Windows package twice with one new profile. The save
// picker is the only stub. Preserve the report and screenshots for review.
const { _electron: electron } = require("playwright");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const { tmpdir } = require("node:os");
const version = require("../desktop/package.json").version;
if (!process.argv[2])
  throw new Error("Pass the path to an extracted Surge.exe");
const executablePath = path.resolve(process.argv[2]);
const out = fs.mkdtempSync(path.join(tmpdir(), "surge-review-"));
const profile = path.join(out, "profile");
const report = path.join(out, "trace.html");
const errors = [];
const env = { ...process.env };
delete env.ELECTRON_RUN_AS_NODE;
let app, page;
const button = (name) =>
  page.getByRole("button", { name, exact: typeof name === "string" });
const click = (name) => button(name).click();
const go = async (label) =>
  page.locator(".survive-workflow button").filter({ hasText: label }).click();
async function shot(id) {
  await page.evaluate(() => document.fonts.ready);
  await page.screenshot({ path: path.join(out, id + ".png") });
}
const dump = async () =>
  console.log((await page.locator("body").innerText()).slice(-1500));
async function open() {
  app = await electron.launch({
    executablePath,
    args: ["--user-data-dir=" + profile],
    cwd: path.dirname(executablePath),
    chromiumSandbox: true,
    env,
  });
  // This covers Electron and renderer creation as well as the worker handshake.
  // Keep the separate 30-second worker deadline in the shipped application.
  page = await app.firstWindow({ timeout: 60000 });
  page.setDefaultTimeout(6500);
  page.on("pageerror", (e) => errors.push(e.message));
  await app.evaluate(({ BrowserWindow, dialog }, dest) => {
    const w = BrowserWindow.getAllWindows()[0];
    w.unmaximize();
    w.setContentSize(1320, 840);
    dialog.showSaveDialog = async () => ({ canceled: false, filePath: dest });
  }, report);
  await button("Review example").waitFor();
  const prefs = await app.evaluate(({ BrowserWindow }) => {
    const { contextIsolation, nodeIntegration, sandbox } =
      BrowserWindow.getAllWindows()[0].webContents.getLastWebPreferences();
    return { contextIsolation, nodeIntegration, sandbox };
  });
  assert.deepEqual(prefs, {
    contextIsolation: true,
    nodeIntegration: false,
    sandbox: true,
  });
  assert.equal(
    await page.evaluate(() => typeof window.require === "undefined"),
    true,
  );
  assert.equal(await app.evaluate(({ app }) => app.getVersion()), version);
  assert.equal(
    await page.locator(".home-shortcuts small").textContent(),
    "v" + version,
  );
}
async function selectFireRecord() {
  await shot("01-home");
  await button("Review example").focus();
  await page.keyboard.press("Tab");
  assert(
    await button("Play & record").evaluate((b) => b === document.activeElement),
  );
  await page.keyboard.press("Shift+Tab");
  await page.keyboard.press("Enter");
  const trace = page.getByRole("region", { name: "Threat history" });
  await trace.getByText(/750 ms/).waitFor();
  assert.match(await trace.locator("[aria-pressed=true]").innerText(), /#25/);
  await page.locator('[data-impact="25"]').waitFor();
  await shot("02-hit");
  await trace.locator("summary").click();
  await trace.getByText(/when a player saw/).waitFor();
  await trace.locator("summary").click();
  await trace.getByRole("button", { name: /#24/ }).click();
  const overview = page.locator(".survive-timeline-overview");
  const settings = page.locator(".survive-range-settings summary");
  await settings.click();
  await click("Zoom in timeline");
  assert(await button("Whole round").isEnabled());
  assert.match(await trace.locator("[aria-pressed=true]").innerText(), /#24/);
  await click("Whole round");
  await click("Zoom range");
  // Closing the panel intentionally exits range selection.
  await page.locator('.survive-timeline-overview[data-zoom-mode="true"]').waitFor();
  await overview.scrollIntoViewIfNeeded();
  const box = await overview.boundingBox();
  const middle = box.y + box.height / 2;
  await page.mouse.move(box.x + box.width * 0.2, middle);
  await page.mouse.down();
  await page.mouse.move(box.x + box.width * 0.6, middle, { steps: 5 });
  await page.mouse.up();
  assert(await button("Whole round").isEnabled());
  assert.match(await trace.locator("[aria-pressed=true]").innerText(), /#24/);
  await click("Zoom range");
  await click("Whole round");
  await settings.click();
  await overview.focus();
  await page.keyboard.press("Home");
  await page.locator('.survive-timeline-overview[aria-valuenow="0"]').waitFor();
  // At zero there is no threat history. Return to the shared tick before
  // selecting the fire record explicitly.
  await settings.click();
  await page.getByLabel("Seek time", { exact: true }).fill("2.050");
  await click("Go to time");
  await settings.click();
  await trace.getByRole("button", { name: /#24/ }).click();
  await page
    .locator(".survive-inspector summary")
    .filter({ hasText: "Raw source record" })
    .click();
  const raw = page.locator(".survive-inspector details[open] pre").last();
  await raw.filter({ hasText: '"seq": 24' }).waitFor();
  assert.equal(JSON.parse(await raw.innerText()).event, "threat_fire");
  await raw.scrollIntoViewIfNeeded();
  await shot("03-raw");
  for (const [seq, event] of [
    [15, "threat_warning"],
    [25, "threat_hit"],
    [24, "threat_fire"],
  ]) {
    await trace.getByRole("button", { name: new RegExp("#" + seq) }).click();
    await raw.filter({ hasText: '"seq": ' + seq }).waitFor();
    assert.equal(JSON.parse(await raw.innerText()).event, event);
  }
}
async function createDraft() {
  const trace = page.getByRole("region", { name: "Threat history" });
  await click("Add selection to investigation");
  await page
    .getByLabel("New investigation title", { exact: true })
    .fill("Did the attack fire on the recorded hit tick?");
  await page
    .getByLabel("New investigation author", { exact: true })
    .fill("Automated walkthrough");
  await shot("04-create");
  await click("Create investigation");
  await page
    .getByText("Evidence references verified", { exact: true })
    .first()
    .waitFor();
  await shot("05-explain");
  for (const [seq, count] of [
    [25, 2],
    [15, 3],
  ]) {
    await go("Review");
    await trace.getByRole("button", { name: new RegExp("#" + seq) }).click();
    await click("Add selection to investigation");
    await page
      .getByText(new RegExp(count + " items"))
      .first()
      .waitFor();
  }
  const write = async (tab, label, text) => {
    await page.getByRole("tab", { name: tab, exact: true }).click();
    await page.getByRole("textbox", { name: label, exact: true }).fill(text);
  };
  await write(
    "Question",
    "Investigation question",
    "Did the attack fire on the recorded hit tick?",
  );
  await write(
    "Observations",
    "Observations",
    'Lab <b>sample</b> & "control" [E1]. The warning appears at 1.300 s [E3]. Fire and hit [E2] are separate events at 2.050 s on tick 123.',
  );
  await write(
    "Conclusion",
    "Conclusion and limitations",
    "The simulated warning lasted 750 ms before fire. These records cannot show when a person saw it or reacted.",
  );
  await page
    .getByLabel("Revision reason", { exact: true })
    .fill("Cite both events on the same tick.");
  const review = page.getByRole("checkbox", {
    name: /I checked the citations/,
  });
  assert.equal(await review.isEnabled(), true);
  // Exercise the reset without ever saving a human review.
  await review.check();
  await page
    .getByLabel("Revision reason", { exact: true })
    .fill("Check the warning interval against the two events.");
  assert.equal(await review.isChecked(), false);
  await click("Save revision");
  await page
    .getByText(/A new revision was saved/)
    .first()
    .waitFor();
  await shot("06-conclusion");
}
async function verifyRevisionBoundaries() {
  const history = page.getByLabel("Investigation revision", { exact: true });
  const heading = page.locator(".investigation-document-heading");
  await page
    .getByText("Report details and revision history", { exact: true })
    .click();
  const latest = await history.inputValue();
  assert(Number(latest) > 1);
  await history.selectOption("1");
  await heading.filter({ hasText: /Historical revision/ }).waitFor();
  assert(await page.getByLabel("Report title", { exact: true }).isDisabled());
  assert.equal(await button("Save revision").count(), 0);
  await click("Reload latest and verify");
  await button("Save revision").waitFor();
  assert.equal(await history.inputValue(), latest);

  const conclusion = page.getByRole("textbox", {
    name: "Conclusion and limitations",
    exact: true,
  });
  const saved = await conclusion.inputValue();
  const draft = saved + " Unsaved check.";
  await conclusion.fill(draft);
  await click("Continue to export");
  assert(await button("Export investigation report").isDisabled());
  await click("Recheck evidence");
  await page.getByText(/Evidence sources rechecked/).waitFor();
  assert(await button("Export investigation report").isDisabled());
  await click("Edit report");
  assert.equal(await conclusion.inputValue(), draft);
  await conclusion.fill(saved);
  await heading.filter({ hasText: /Saved/ }).waitFor();
  assert.equal(await history.inputValue(), latest);
  await page
    .getByText("Report details and revision history", { exact: true })
    .click();
}

async function exportDraft() {
  await click("Continue to export");
  await shot("07-export");
  await click("Export investigation report");
  await page
    .getByText(/Portable investigation report exported/)
    .first()
    .waitFor();
  const html = fs.readFileSync(report, "utf8");
  assert(html.includes("DRAFT"));
  assert(html.includes("&lt;b&gt;sample&lt;/b&gt;"));
  assert(!html.includes("<b>sample</b>"));
  assert.equal((html.match(/tick 123<\/p>/g) || []).length, 2);
  for (const id of ["E1", "E2", "E3"])
    assert(html.includes('href="#' + id + '"'));
  assert(
    html.includes("750 ms") &&
      html.includes("simulated") &&
      html.includes("Evidence verification: verified"),
  );
}
async function verifyRestoredLinks() {
  await button("Resume report").waitFor();
  await shot("08-home-report");
  await click("Resume report");
  assert.equal(await page.locator(".threat-trace").count(), 0);
  await page
    .getByText("Evidence references verified", { exact: true })
    .first()
    .waitFor();
  for (const [id, seq] of [
    ["E1", 24],
    ["E2", 25],
    ["E3", 15],
  ]) {
    await click("Open " + id + " in replay");
    await page
      .locator(".threat-trace [aria-pressed=true]")
      .filter({ hasText: "#" + seq })
      .waitFor();
    if (seq === 25) await page.locator('[data-impact="25"]').waitFor();
    if (seq === 24) {
      await shot("08-restored");
      await click("Attached as E1");
      await click("Back to replay");
      await page
        .locator(".threat-trace [aria-pressed=true]")
        .filter({ hasText: "#24" })
        .waitFor();
    }
    await go("Explain");
  }
}

(async () => {
  console.log(out);
  await open();
  await selectFireRecord();
  await createDraft();
  await verifyRevisionBoundaries();
  await exportDraft();
  await app.close();
  app = null;
  await open();
  await verifyRestoredLinks();
  const startup = fs
    .readFileSync(path.join(profile, "logs/startup.jsonl"), "utf8")
    .trim()
    .split(/\r?\n/)
    .map(JSON.parse);
  for (const phase of ["worker", "renderer"])
    assert.equal(
      startup.filter(
        (r) =>
          r.phase === phase && r.status === "ready" && r.version === version,
      ).length,
      2,
    );
  assert.deepEqual(errors, []);
  const result = {
    version,
    executablePath,
    report,
    restart: true,
    records: [24, 25, 15],
    errors,
  };
  fs.writeFileSync(
    path.join(out, "verified.json"),
    JSON.stringify(result, null, 2),
  );
  console.log(result);
})()
  .catch(async (e) => {
    console.error(e.message, errors);
    fs.writeFileSync(path.join(out, "failure.txt"), String(e.stack));
    if (page) {
      await shot("error");
      await dump();
    }
    process.exitCode = 1;
  })
  .finally(async () => {
    if (app) await app.close();
  });
