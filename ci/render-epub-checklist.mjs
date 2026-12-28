// For copyright/licensing information, see the repository COPYING file.
// Mechanical document generation: the JSON verification record is authoritative.
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const stem = path.join(root, 'doc/PHASE_7_EPUB_CHECKLIST');
const statuses = new Set(['complete', 'partial', 'pending']);

export function loadContentAcceptance(data) {
  for (const [source, target, allowed] of [
    ['contentAcceptanceSource', 'contentAcceptance', 'EPUB_REFLOWABLE_ACCEPTANCE.json'],
    ['fixedAcceptanceSource', 'fixedAcceptance', 'EPUB_FIXED_LAYOUT_ACCEPTANCE.json']
  ]) {
    if (!data[source]) continue;
    if (data[source] !== allowed) throw new Error('Invalid content acceptance source');
    data[target] = JSON.parse(fs.readFileSync(path.join(root, 'doc', data[source]), 'utf8'));
  }
  return data;
}

export function validate(data) {
  const fail = message => { throw new Error(message); };
  if (data.schema !== 1 || typeof data.phase !== 'string' || !/^\d{4}-\d{2}-\d{2}$/.test(data.updated) ||
      typeof data.declaredComplete !== 'boolean' || !Array.isArray(data.groups) || !data.groups.length)
    fail('Invalid checklist header');
  const ids = new Set();
  const groups = new Set();
  const tests = fs.readFileSync(path.join(root, 'scribus/tests/CMakeLists.txt'), 'utf8');
  for (const [id, evidence] of Object.entries(data.evidence)) {
    if (!/^E\d{2,}$/.test(id) || !evidence.detail || !evidence.label || !evidence.date)
      fail('Invalid evidence: ' + id);
    const source = path.resolve(root, evidence.source);
    if (!source.startsWith(root + path.sep) || !fs.statSync(source).isFile())
      fail('Invalid evidence source: ' + id);
  }
  if (data.latestValidation && (!Object.hasOwn(data.evidence, data.latestValidation.evidence) ||
      data.latestValidation.date !== data.evidence[data.latestValidation.evidence].date))
    fail('Latest validation must reference a dated evidence record');
  if (data.readerChecks && (data.readerChecks.id !== 'thorium-reader-checks' || !Array.isArray(data.readerChecks.items)))
    fail('Invalid reader subcheck group');
  if (data.sliceChecks && (data.sliceChecks.id !== 'reflowable-slice-checks' || !Array.isArray(data.sliceChecks.items)))
    fail('Invalid implementation subcheck group');
  const phaseIds = new Set(data.groups.flatMap(group => group.items.map(item => item.id)));
  for (const [matrix, prefix, count] of [[data.contentAcceptance, 'R', 6], [data.fixedAcceptance, 'X', 5]]) {
    if (!matrix) continue;
    if (matrix.schema !== 1 || !Array.isArray(matrix.gates) || matrix.gates.length !== count)
      fail('Invalid content acceptance matrix');
    const caseIds = new Set();
    const gateIds = new Set();
    for (const gate of matrix.gates) {
      const parent = data.groups.flatMap(group => group.items).find(item => item.id === gate.id);
      if (!new RegExp('^P7-' + prefix + '0[1-' + count + ']$').test(gate.id) || gateIds.has(gate.id) || !parent || !Array.isArray(gate.cases) || !gate.cases.length)
        fail('Invalid content acceptance gate');
      gateIds.add(gate.id);
      if (parent.status === 'complete' && gate.cases.some(item => item.status !== 'complete'))
        fail('Content gate has unfinished acceptance cases: ' + gate.id);
      for (const item of gate.cases) {
        if (!new RegExp('^' + gate.id.slice(3) + '-[0-9]{2}$').test(item.id) || caseIds.has(item.id) ||
            !statuses.has(item.status) || !item.acceptance) fail('Invalid content acceptance case');
        caseIds.add(item.id);
        if (item.status === 'complete') {
          if (!/^\d{4}-\d{2}-\d{2}$/.test(item.verifiedOn || '') || item.verifiedOn > data.updated ||
              !/^[a-z0-9-]+\.json$/.test(item.evidence || '') ||
              !fs.statSync(path.join(root, 'doc', item.evidence)).isFile()) fail('Completed acceptance case needs dated evidence');
        } else if (item.verifiedOn) fail('Open acceptance case has a completion date');
      }
    }
  }
  for (const group of [...data.groups, ...(data.readerChecks ? [data.readerChecks] : []), ...(data.sliceChecks ? [data.sliceChecks] : [])]) {
    if (!group.id || groups.has(group.id) || !group.title || !Array.isArray(group.items) || !group.items.length)
      fail('Invalid/duplicate group');
    groups.add(group.id);
    for (const item of group.items) {
      // Retain the original reader-group ID and THR IDs for saved reviews;
      // independently verified Books samples have their own ABK namespace.
      const idPattern = group === data.readerChecks ? /^(?:THR|ABK)-\d{2}$/ : group === data.sliceChecks ? /^RFL-\d{2}$/ : /^P7-[BFRXAVPC]\d{2}$/;
      if (!idPattern.test(item.id) || ids.has(item.id) || !item.title || !item.acceptance || !statuses.has(item.status))
        fail('Invalid/duplicate item: ' + item.id);
      ids.add(item.id);
      if (group === data.sliceChecks && (!/^P7-R\d{2}$/.test(item.parent || '') || !phaseIds.has(item.parent)))
        fail('Implementation subcheck needs a content phase parent: ' + item.id);
      if (item.status === 'complete' && (!/^\d{4}-\d{2}-\d{2}$/.test(item.verifiedOn || '') || item.verifiedOn > data.updated || !item.evidence?.length))
        fail('Completed item needs a dated verification record: ' + item.id);
      if (item.status !== 'complete' && item.verifiedOn)
        fail('Open items must not carry a completion date: ' + item.id);
      for (const id of item.evidence || [])
        if (!Object.hasOwn(data.evidence, id)) fail('Unknown evidence: ' + id);
      for (const name of item.tests || []) {
        if (!/^[a-zA-Z0-9_]+$/.test(name) || !new RegExp('\\bNAME\\s+' + name + '(?:\\s|\\))').test(tests))
          fail('Unknown CTest name: ' + name);
      }
    }
  }
  if (data.declaredComplete && data.groups.some(group => group.items.some(item => item.status !== 'complete')))
    fail('Cannot declare this phase complete while required checkpoints remain open');
  return data;
}

export function renderMarkdown(data) {
  const items = data.groups.flatMap(group => group.items);
  const count = items.filter(item => item.status === 'complete').length;
  const lines = [
    '# Apscribe — Phase 7 EPUB checklist', '',
    '**Phase status: ' + (data.declaredComplete ? 'COMPLETE' : 'IN PROGRESS — not complete') + '**', '',
    'Updated: ' + data.updated + ' · App: ' + data.applicationVersion + ' · Verified checkpoints: ' + count + '/' + items.length + '.', '',
    '[Open the clickable checklist](PHASE_7_EPUB_CHECKLIST.html). Browser ticks are personal cross-checks, not technical verification or phase sign-off.', '',
    'This generated document is maintained from [the verification record](PHASE_7_EPUB_CHECKLIST.json). Edit that record and run `node ci/render-epub-checklist.mjs`; do not independently edit these generated ticks.', '',
    'Checkpoint counts are not estimates of development effort. Checked items are complete only for their stated scope; all partial/pending items remain unchecked.', '',
    'The HTML separately shows technically verified entries and your saved personal ticks. A saved unchecked tick can override the default for an entry that is now verified; this does not undo implementation or testing. Entry totals include overlapping phase gates, reader samples and slices, not an overall completion percentage.', '',
    '## Update and completion rules', '',
    ...data.maintenance.map(rule => '- ' + rule), ''
  ];
  for (const group of [...data.groups, ...(data.readerChecks ? [data.readerChecks] : []), ...(data.sliceChecks ? [data.sliceChecks] : [])]) {
    lines.push('## ' + group.title, '');
    for (const item of group.items) {
      lines.push('- [' + (item.status === 'complete' ? 'x' : ' ') + '] **' + item.id + ' — ' + item.title + '** — ' +
        (item.status === 'complete' ? 'Verified ' + item.verifiedOn : item.status === 'partial' ? 'Partial; not complete' : 'Pending'), '',
        '  Acceptance/scope: ' + item.acceptance, '');
      if (item.progress) lines.push('  Progress: ' + item.progress, '');
      if (item.parent) lines.push('  Part of phase gate: ' + item.parent + ' (this slice does not close the parent gate).', '');
      if (item.evidence?.length) lines.push('  Evidence: ' + item.evidence.join(', ') + '.', '');
      if (item.tests?.length) lines.push('  CTest: ' + item.tests.map(name => '`' + name + '`').join(', ') + '.', '');
      const gate = data.contentAcceptance?.gates.find(gate => gate.id === item.id) || data.fixedAcceptance?.gates.find(gate => gate.id === item.id);
      if (gate) {
        lines.push('  Finite acceptance cases (' + gate.cases.filter(part => part.status === 'complete').length + '/' + gate.cases.length + ' verified):', '');
        for (const part of gate.cases) {
          lines.push('  - [' + (part.status === 'complete' ? 'x' : ' ') + '] **' + part.id + '** — ' + part.acceptance, '');
          if (part.result) lines.push('    Result: ' + part.result, '');
          if (part.evidence) lines.push('    [Evidence](' + part.evidence + ')' + (part.verifiedOn ? ' · ' + part.verifiedOn : ' · Partial work; not a completion date'), '');
        }
      }
    }
  }
  lines.push('## Evidence register', '');
  for (const [id, record] of Object.entries(data.evidence))
    lines.push('### ' + id + ' — ' + record.label, '', record.date + ': ' + record.detail, '',
      '[Source record](../' + record.source + ')', '');
  lines.push('## Change log', '', ...data.history.map(entry => '- ' + entry.date + ': ' + entry.note), '',
    '## Phase-completion announcement', '',
    'The assistant will explicitly announce “Phase 7 — EPUB is complete” only after all required checkpoints and final review are verified. Manual browser ticks cannot trigger that declaration. No background monitoring or GitHub publication is created by this document.', '');
  return lines.join('\n');
}

export function renderHtml(data) {
  const safeJson = JSON.stringify(data).replace(/[<>&\u2028\u2029]/g, ch => '\\u' + ch.charCodeAt(0).toString(16).padStart(4, '0'));
  return `<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; connect-src 'none'; object-src 'none'; base-uri 'none'; form-action 'none'">
<title>Apscribe — EPUB phase checklist</title>
<style>
:root{color-scheme:light dark;--bg:#f5f6f8;--panel:#fff;--ink:#18202b;--muted:#526174;--line:#cbd3dd;--blue:#075cc0;--good:#136631;--good-bg:#e4f3e9;--warn:#784300;--warn-bg:#fff0d4}
@media(prefers-color-scheme:dark){:root{--bg:#151920;--panel:#202630;--ink:#eef2f8;--muted:#bac5d5;--line:#485466;--blue:#9bc6ff;--good:#a4e0b9;--good-bg:#183d29;--warn:#ffd090;--warn-bg:#4b341b}}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.55 system-ui,-apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif}main{max-width:1040px;margin:auto;padding:32px 20px 64px}h1{font-size:28px;line-height:1.2;margin:8px 0 16px}h2{font-size:20px;margin-top:28px}.kicker,.meta,.small{color:var(--muted)}.kicker{font-weight:600;margin:0}.meta{font-size:14px}.notice{padding:16px;background:var(--panel);border-left:4px solid var(--blue);border-radius:6px;margin:18px 0}.notice strong{display:block}.stats,.actions{display:flex;flex-wrap:wrap;gap:12px 20px;align-items:center;margin:16px 0}.stats span{font-variant-numeric:tabular-nums}progress{display:block;width:100%;height:12px;accent-color:var(--good);border:0}.actions button,.file-label{font:inherit;color:var(--ink);background:var(--panel);border:1px solid var(--line);border-radius:6px;padding:8px 12px;min-height:44px;cursor:pointer}input[type=file]{max-width:100%;font:inherit}a{color:var(--blue);overflow-wrap:anywhere}button:focus-visible,input:focus-visible,summary:focus-visible,a:focus-visible{outline:3px solid var(--blue);outline-offset:3px}details.group{border-top:1px solid var(--line);padding:8px 0}summary{cursor:pointer;padding:12px 0;min-height:44px;font-weight:650}summary .count{font-size:14px;font-weight:400;color:var(--muted)}.task{background:var(--panel);padding:14px 16px;margin:8px 0;border-radius:8px}.task-label{display:flex;gap:12px;align-items:flex-start;min-height:44px;cursor:pointer}.task-label input{flex:0 0 auto;margin:6px 0;width:20px;height:20px;accent-color:var(--good)}.task-title{min-width:0;overflow-wrap:anywhere;font-weight:600}.task-id{display:block;color:var(--muted);font-weight:400;font-size:13px}.badge{display:inline-block;font-size:13px;padding:2px 8px;border-radius:4px;background:var(--bg);color:var(--muted);margin:0 0 6px 32px}.complete{background:var(--good-bg);color:var(--good)}.partial{background:var(--warn-bg);color:var(--warn)}.acceptance,.proof{margin:6px 0 0 32px;overflow-wrap:anywhere}.proof{font-size:14px;color:var(--muted)}code{font-size:13px;overflow-wrap:anywhere}.evidence{margin:8px 0 8px 32px;font-size:14px}.evidence summary{font-weight:500;padding:6px 0}.evidence p{margin:6px 0}#feedback{min-height:24px;overflow-wrap:anywhere}.small{font-size:14px}footer{margin-top:28px;border-top:1px solid var(--line);padding-top:16px}.print-only{display:none}
.file-label{min-width:0;max-width:100%}input[type=file]{display:block;width:100%;min-width:0}
.stats>div{flex:1 1 280px;min-width:0;background:var(--panel);border:1px solid var(--line);border-radius:8px;padding:12px 16px;overflow-wrap:anywhere}.stats p{margin:6px 0 0}
@media(max-width:480px){main{padding:20px 12px 44px}h1{font-size:24px}.task{padding:12px}.acceptance,.proof,.evidence{margin-left:0}.badge{margin-left:32px}.actions{gap:8px}}
@media print{body{background:white;color:black}main{max-width:none;padding:0}.actions,#feedback{display:none}.task{background:transparent;break-inside:avoid}.notice{background:transparent}.meta,.small,.proof,.task-id,summary .count{color:#333}.badge{border:1px solid #777;background:transparent!important;color:black!important}a{color:black}footer{break-inside:avoid}.print-only{display:block}}
</style>
</head>
<body>
<main>
  <header>
    <p class="kicker">Apscribe · Development cross-check</p>
    <h1>Phase 7 — EPUB checklist</h1>
    <p id="revision" class="meta"></p>
    <div class="notice"><strong id="phase-status"></strong><span>Verified status is maintained from implementation and test evidence. The clickable ticks are your personal cross-checks; they do not certify unfinished work or close the phase.</span></div>
    <div class="stats" aria-live="polite">
      <div><strong id="entry-count"></strong><p class="small">Maintained from test evidence, independently of your ticks. Includes overlapping phase gates, reader samples and implementation slices—not an overall completion percentage.</p></div>
      <div><strong id="review-count"></strong><p id="review-explanation" class="small"></p></div>
    </div>
    <p id="verified-count" class="small"></p>
    <progress id="verified-progress" aria-label="Verified checkpoints, not development-effort percentage"></progress>
    <p class="small">Verified entries are pre-ticked unless your saved personal review overrides them. You can change your review ticks by clicking a row; a lower personal count does not remove verified work. Save a review copy to back up your ticks. No saved ticks are reset automatically.</p>
    <div class="actions"><button id="save-review" type="button">Save review copy</button><label class="file-label">Load review copy <input id="load-review" type="file" accept=".json,application/json"></label><button id="print" type="button">Print checklist</button><a href="PHASE_7_EPUB_CHECKLIST.md">Readable Markdown copy</a></div>
    <p id="feedback" class="small" role="status" aria-live="polite"></p>
  </header>
  <noscript>This clickable checklist needs JavaScript. Use the Markdown copy for the complete static checklist.</noscript>
  <section id="checklist" aria-label="Required EPUB checkpoints"></section>
  <footer><h2>Completion rule</h2><p>I will update verified statuses after each completed implementation slice and announce <strong>“Phase 7 — EPUB is complete”</strong> only after every required checkpoint and final review is verified.</p><p class="small">This document works offline and sends no data. Browser storage may be unavailable or cleared; save a review copy if you want a backup or to share your cross-check. Review copies cannot modify verified statuses. No background monitoring, GitHub push or release is started here.</p><p><a href="phase7-epub.md">Technical implementation journal</a> · <a href="PHASE_7_EPUB_CHECKLIST.json">Authoritative verification record</a></p></footer>
</main>
<script id="checklist-data" type="application/json">__CHECKLIST_DATA__</script>
<script>
(() => {
  'use strict';
  const data = JSON.parse(document.getElementById('checklist-data').textContent);
  const phaseItems = data.groups.flatMap(group => group.items);
  const readerItems = data.readerChecks ? data.readerChecks.items : [];
  const sliceItems = data.sliceChecks ? data.sliceChecks.items : [];
  const items = [...phaseItems, ...readerItems, ...sliceItems];
  const ids = new Set(items.map(item => item.id));
  const key = 'apscribe-epub-phase7-personal-review-v1';
  const feedback = document.getElementById('feedback');
  let overrides = Object.create(null);
  let storageAvailable = true;
  let reviewSource = 'Using verified defaults; no saved personal review loaded.';
  function validReview(value) {
    return value && value.schema === 1 && value.phase === data.phase && value.reviewed && typeof value.reviewed === 'object' && !Array.isArray(value.reviewed) &&
      Object.keys(value.reviewed).length <= items.length && Object.entries(value.reviewed).every(([id, checked]) => ids.has(id) && typeof checked === 'boolean');
  }
  try {
    const raw = window.localStorage.getItem(key);
    if (raw) {
      const saved = JSON.parse(raw);
      if (validReview(saved)) {
        overrides = Object.assign(Object.create(null), saved.reviewed);
        reviewSource = 'Saved personal review restored; its ticks can differ from current verification.';
      }
      else feedback.textContent = 'Saved review was not recognized. Verified statuses are unchanged; load a valid review copy if needed.';
    }
  } catch (_) {
    storageAvailable = false;
    feedback.textContent = 'This browser cannot restore your ticks. Use Save review copy before closing.';
  }
  function checked(item) { return Object.hasOwn(overrides, item.id) ? overrides[item.id] : item.status === 'complete'; }
  function snapshot() { return {schema:1, phase:data.phase, checklistRevision:data.updated, reviewed:Object.fromEntries(items.map(item => [item.id, checked(item)]))}; }
  function updateCounters() {
    document.getElementById('entry-count').textContent = 'Technically verified entries: ' + items.filter(item => item.status === 'complete').length + '/' + items.length;
    document.getElementById('review-count').textContent = 'Your personal cross-checks: ' + items.filter(checked).length + '/' + items.length;
    const uncheckedVerified = items.filter(item => item.status === 'complete' && !checked(item)).length;
    const checkedUnfinished = items.filter(item => item.status !== 'complete' && checked(item)).length;
    document.getElementById('review-explanation').textContent = reviewSource + ' ' + uncheckedVerified + ' verified entries are unchecked in your review; ' + checkedUnfinished + ' unfinished entries are personally ticked. Your ticks do not change verified results or phase sign-off.';
  }
  function persist() {
    if (storageAvailable) {
      try { window.localStorage.setItem(key, JSON.stringify(snapshot())); }
      catch (_) { storageAvailable = false; }
    }
    if (!storageAvailable) feedback.textContent = 'Ticks are kept for this open page only. Save a review copy before closing.';
  }
  function node(tag, text, className) {
    const element = document.createElement(tag);
    if (text !== undefined) element.textContent = text;
    if (className) element.className = className;
    return element;
  }
  const complete = phaseItems.filter(item => item.status === 'complete').length;
  document.getElementById('revision').textContent = 'Updated ' + data.updated + ' · App ' + data.applicationVersion + ' · Latest recorded verification: ' + (data.latestValidation ? data.latestValidation.date : data.evidence.E01.date);
  const readerCounts = [['THR-', 'Thorium'], ['ABK-', 'Apple Books']].map(([prefix, name]) => {
    const samples = readerItems.filter(item => item.id.startsWith(prefix));
    return samples.length ? ' · ' + name + ' sample subchecks: ' + samples.filter(item => item.status === 'complete').length + '/' + samples.length + ' (separate from phase gates)' : '';
  }).join('');
  document.getElementById('verified-count').textContent = 'Verified phase checkpoints: ' + complete + '/' + phaseItems.length + readerCounts + (sliceItems.length ? ' · Reflowable slices: ' + sliceItems.filter(item => item.status === 'complete').length + '/' + sliceItems.length + ' (not extra phase gates)' : '');
  document.getElementById('phase-status').textContent = data.declaredComplete && complete === phaseItems.length ? 'Phase 7 is complete.' : 'Phase 7 is still in progress — not complete.';
  document.getElementById('verified-progress').max = phaseItems.length;
  document.getElementById('verified-progress').value = complete;
  const checklist = document.getElementById('checklist');
  for (const group of [...data.groups, ...(data.readerChecks ? [data.readerChecks] : []), ...(data.sliceChecks ? [data.sliceChecks] : [])]) {
    const section = node('details', undefined, 'group');
    section.open = !!group.open;
    section.id = group.id;
    const summary = node('summary');
    summary.append(node('span', group.title + ' '), node('span', '(' + group.items.filter(item => item.status === 'complete').length + '/' + group.items.length + ' verified)', 'count'));
    section.append(summary);
    for (const item of group.items) {
      const article = node('article', undefined, 'task');
      article.id = item.id;
      const label = node('label', undefined, 'task-label');
      const checkbox = node('input');
      checkbox.type = 'checkbox';
      checkbox.id = 'review-' + item.id;
      checkbox.dataset.itemId = item.id;
      checkbox.checked = checked(item);
      checkbox.setAttribute('aria-label', 'Your cross-check: ' + item.id + ' — ' + item.title);
      checkbox.setAttribute('aria-describedby', 'status-' + item.id + ' acceptance-' + item.id);
      const title = node('span', undefined, 'task-title');
      title.append(node('span', item.id, 'task-id'), node('span', item.title));
      label.append(checkbox, title);
      const badge = node('span', item.status === 'complete' ? '✓ Verified ' + item.verifiedOn : item.status === 'partial' ? 'Partial — not complete' : 'Pending', 'badge ' + item.status);
      badge.id = 'status-' + item.id;
      const acceptance = node('p', item.acceptance, 'acceptance');
      acceptance.id = 'acceptance-' + item.id;
      article.append(label, badge, acceptance);
      if (item.progress) article.append(node('p', 'Progress: ' + item.progress, 'proof'));
      const gate = (data.contentAcceptance && data.contentAcceptance.gates.find(gate => gate.id === item.id)) || (data.fixedAcceptance && data.fixedAcceptance.gates.find(gate => gate.id === item.id));
      if (gate) {
        const cases = node('details', undefined, 'evidence');
        cases.append(node('summary', 'Acceptance cases: ' + gate.cases.filter(part => part.status === 'complete').length + '/' + gate.cases.length + ' verified'));
        cases.append(node('p', 'Technical verification below is read-only. Your personal gate cross-check above does not change these results.'));
        for (const part of gate.cases) {
          cases.append(node('p', (part.status === 'complete' ? '✓ Verified ' : '□ Not verified ') + part.id + ' — ' + part.acceptance));
          if (part.result) cases.append(node('p', part.result));
          if (part.evidence) {
            const link = node('a', part.verifiedOn ? 'Evidence · ' + part.verifiedOn : 'Evidence (partial work)');
            link.href = part.evidence; cases.append(link);
          }
        }
        article.append(cases);
      }
      if (item.parent) article.append(node('p', 'Part of phase gate: ' + item.parent + '. This slice does not close the parent gate.', 'proof'));
      if (item.evidence && item.evidence.length) {
        const evidence = node('details', undefined, 'evidence');
        evidence.append(node('summary', 'Verification evidence and scope'));
        for (const id of item.evidence) {
          const record = data.evidence[id];
          evidence.append(node('p', id + ' · ' + record.date + ' · ' + record.label + ': ' + record.detail));
          const link = node('a', 'Source: ' + record.source);
          link.href = '../' + record.source;
          evidence.append(link);
        }
        if (item.tests && item.tests.length) evidence.append(node('p', 'CTest: ' + item.tests.join(', '), 'proof'));
        article.append(evidence);
      }
      checkbox.addEventListener('change', () => {
        overrides[item.id] = checkbox.checked;
        reviewSource = 'Your personal review ticks; technical verification is unchanged.';
        persist(); updateCounters();
      });
      section.append(article);
    }
    checklist.append(section);
  }
  updateCounters();
  document.getElementById('save-review').addEventListener('click', () => {
    const blob = new Blob([JSON.stringify(snapshot(), null, 2)], {type:'application/json'});
    const url = URL.createObjectURL(blob);
    const link = node('a');
    link.href = url; link.download = 'apscribe-epub-review-' + data.updated + '.json';
    document.body.append(link); link.click(); link.remove();
    setTimeout(() => URL.revokeObjectURL(url), 1000);
    feedback.textContent = 'Review copy prepared. Verified statuses and phase sign-off are unchanged.';
  });
  document.getElementById('load-review').addEventListener('change', async event => {
    try {
      const file = event.target.files[0];
      if (!file) return;
      if (file.size > 512 * 1024) throw new Error('Review copy is too large.');
      const saved = JSON.parse(await file.text());
      if (!validReview(saved)) throw new Error('Not a valid review copy for these checkpoint IDs.');
      overrides = Object.assign(Object.create(null), saved.reviewed);
      reviewSource = 'Personal review copy loaded; its ticks can differ from current verification.';
      for (const input of checklist.querySelectorAll('input[type=checkbox]')) input.checked = checked(items.find(item => item.id === input.dataset.itemId));
      persist(); updateCounters();
      feedback.textContent = 'Personal cross-checks loaded. Verified statuses and phase sign-off are unchanged.' + (storageAvailable ? '' : ' Save a review copy before closing.');
    } catch (error) { feedback.textContent = 'Review was not loaded: ' + error.message; }
    event.target.value = '';
  });
  let printState = [];
  window.addEventListener('beforeprint', () => {
    printState = Array.from(document.querySelectorAll('details.group')).map(element => [element, element.open]);
    printState.forEach(([element]) => { element.open = true; });
  });
  window.addEventListener('afterprint', () => { printState.forEach(([element, open]) => { element.open = open; }); });
  document.getElementById('print').addEventListener('click', () => window.print());
})();
</script>
</body>
</html>
`.replace('__CHECKLIST_DATA__', safeJson);
}

export function main(args = process.argv.slice(2)) {
  if (args.length && (args.length !== 1 || args[0] !== '--check')) throw new Error('Usage: node ci/render-epub-checklist.mjs [--check]');
  const data = validate(loadContentAcceptance(JSON.parse(fs.readFileSync(stem + '.json', 'utf8'))));
  const outputs = [['.html', renderHtml(data)], ['.md', renderMarkdown(data)]];
  for (const [extension, contents] of outputs) {
    const file = stem + extension;
    if (args[0] === '--check') {
      if (!fs.existsSync(file) || fs.readFileSync(file, 'utf8') !== contents) throw new Error('Regenerate stale checklist: ' + file);
    } else fs.writeFileSync(file, contents);
  }
  const items = data.groups.flatMap(group => group.items);
  console.log(items.filter(item => item.status === 'complete').length + '/' + items.length + ' verified; phase ' + (data.declaredComplete ? 'COMPLETE' : 'IN PROGRESS') + '; generated documents ' + (args[0] === '--check' ? 'consistent' : 'updated'));
}

if (process.argv[1] && pathToFileURL(path.resolve(process.argv[1])).href === import.meta.url) {
  try { main(); } catch (error) { console.error(error.message); process.exitCode = 1; }
}
