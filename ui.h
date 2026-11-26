// ui.h - the whole web front end, embedded in the C++ binary and served from memory.
// Split into several raw string literals (MSVC limits the size of a single literal).
#pragma once
#include <string>

static const std::string &indexHtml() {
  static const std::string page =
      std::string(R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Skill Tracker</title>
<style>
:root{
  --paper:#eef2f0; --panel:#ffffff; --ink:#17302f; --muted:#5d7270; --line:#cfdad7;
  --teal:#1d6b66; --gold:#e0a100; --gold-soft:#f6e3a6; --danger:#a43b2f;
  --serif:"Iowan Old Style","Palatino Linotype",Palatino,Georgia,serif;
  --sans:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;
}
@media (prefers-color-scheme:dark){
  :root{ --paper:#10201f; --panel:#172a29; --ink:#e6f0ee; --muted:#93aba8; --line:#2b4442;
         --teal:#59b8b0; --gold:#f0b429; --gold-soft:#4a3d12; --danger:#e07a6d; }
}
*{box-sizing:border-box}
html{background:var(--paper)}
body{margin:0;color:var(--ink);font:16px/1.5 var(--sans);background:var(--paper)}
header{display:flex;align-items:baseline;gap:16px;flex-wrap:wrap;max-width:960px;margin:0 auto;padding:32px 20px 8px}
h1{font:600 2.2rem/1.1 var(--serif);margin:0;letter-spacing:-.01em}
header .grow{flex:1}
main{max-width:960px;margin:0 auto;padding:8px 20px 64px}
h2{font:600 1.25rem/1.2 var(--serif);margin:32px 0 12px}
a{color:var(--teal)}
.btn{font:inherit;font-size:.9rem;padding:6px 12px;border:1px solid var(--line);background:var(--panel);color:var(--ink);border-radius:6px;cursor:pointer;text-decoration:none;display:inline-block}
.btn:hover{border-color:var(--teal)}
.btn:focus-visible,input:focus-visible,select:focus-visible,summary:focus-visible{outline:2px solid var(--teal);outline-offset:2px}
.btn.primary{background:var(--teal);color:var(--paper);border-color:var(--teal)}
.btn.danger{color:var(--danger)}
.totals{display:flex;gap:32px;flex-wrap:wrap;margin:16px 0 8px}
.totals div{min-width:90px}
.totals b{display:block;font:600 2rem/1.1 var(--serif)}
.totals span{color:var(--muted);font-size:.9rem}
.strip{display:grid;grid-template-columns:repeat(14,1fr);gap:6px;align-items:end;height:150px;padding:12px;background:var(--panel);border:1px solid var(--line);border-radius:8px}
.strip .day{display:flex;flex-direction:column;justify-content:flex-end;align-items:center;height:100%;gap:4px;font-size:.75rem;color:var(--muted)}
.strip .col{width:100%;background:var(--gold);border-radius:3px 3px 0 0;min-height:2px}
.strip .col.zero{background:var(--line)}
.strip .day.today{color:var(--ink);font-weight:700}
form.add{display:flex;gap:10px;flex-wrap:wrap;align-items:end}
label{display:flex;flex-direction:column;gap:4px;font-size:.85rem;color:var(--muted)}
input,select{font:inherit;padding:7px 9px;border:1px solid var(--line);border-radius:6px;background:var(--panel);color:var(--ink)}
input[type=number]{width:90px}
#msg{min-height:1.4em;margin:8px 0 0;color:var(--danger);font-size:.9rem}
.skill{background:var(--panel);border:1px solid var(--line);border-left:6px solid var(--teal);border-radius:6px;padding:16px;margin-bottom:14px}
.skill .top{display:flex;gap:12px;align-items:baseline;flex-wrap:wrap}
.skill h3{font:600 1.25rem/1.2 var(--serif);margin:0}
.badge{font-size:.8rem;padding:1px 8px;border-radius:99px;background:var(--gold-soft);color:var(--ink)}
.muted{color:var(--muted);font-size:.9rem}
.track{height:12px;background:var(--line);border-radius:99px;overflow:hidden;margin:12px 0 6px}
.track i{display:block;height:100%;background:var(--gold)}
.meta{display:flex;justify-content:space-between;gap:12px;flex-wrap:wrap;font-size:.9rem}
.actions{display:flex;gap:8px;flex-wrap:wrap;align-items:center;margin-top:12px}
.actions input[type=text]{flex:1;min-width:120px}
details{margin-top:10px}
summary{cursor:pointer;color:var(--muted);font-size:.9rem}
ul.hist{margin:8px 0 0;padding-left:18px;font-size:.9rem}
.empty{padding:28px;border:1px dashed var(--line);border-radius:8px;color:var(--muted);text-align:center}
@media (prefers-reduced-motion:no-preference){.track i{transition:width .4s ease}}

[hidden]{display:none!important}
header input[type=search]{flex:1;min-width:180px;max-width:320px}
nav#tabs{display:flex;gap:8px;flex-wrap:wrap;max-width:960px;margin:8px auto 0;padding:0 20px}
nav#tabs button[aria-pressed=true]{background:var(--teal);color:var(--paper);border-color:var(--teal)}
ul.tl{list-style:none;padding:0;margin:0}
li.topic{display:flex;gap:10px;align-items:center;padding:8px 0;border-bottom:1px solid var(--line)}
li.topic .tn{flex:1}
li.st-2 .tn{text-decoration:line-through;color:var(--muted)}
.tsec{margin-bottom:24px}
.tsec h3{font:600 1.15rem/1.2 var(--serif);margin:0 0 6px}
.pg{margin-bottom:22px}
</style>
</head>
<body>
<header>
  <h1>Skill Tracker</h1>
  <input id="search" type="search" placeholder="Search skill or topic" aria-label="Search skills and topics">
  <span class="grow"></span>
  <span id="saved" class="muted" aria-live="polite"></span>
  <button class="btn primary" id="saveBtn" type="button">Save data</button>
</header>
<nav id="tabs" aria-label="Sections">
  <button class="btn" data-t="skills" aria-pressed="true">View Skills</button>
  <button class="btn" data-t="addskill" aria-pressed="false">Add Skill</button>
  <button class="btn" data-t="topics" aria-pressed="false">View Topics</button>
  <button class="btn" data-t="addtopic" aria-pressed="false">Add Topic</button>
  <button class="btn" data-t="progress" aria-pressed="false">Show Progress</button>
</nav>
<main>
  <p id="msg" role="alert"></p>
  <section class="pane" id="p-skills"></section>
  <section class="pane" id="p-addskill" hidden>
    <h2>Add a skill</h2>
    <form class="add" id="addForm">
      <label>Skill<input id="fName" required maxlength="60" placeholder="Guitar, SQL, Spanish"></label>
      <label>Category<input id="fCat" maxlength="30" placeholder="Music"></label>
      <label>Target hours<input id="fTarget" type="number" min="1" max="10000" value="100"></label>
      <button class="btn primary" type="submit">Add skill</button>
    </form>
  </section>
  <section class="pane" id="p-topics" hidden>
    <p class="muted">Change a topic's status with its drop-down.</p>
    <div id="tList"></div>
  </section>
  <section class="pane" id="p-addtopic" hidden>
    <h2>Add a topic to a skill</h2>
    <form class="add" id="topicForm">
      <label>Skill<select id="tSkill" required></select></label>
      <label>Topic<input id="tName" required maxlength="80" placeholder="Barre chords"></label>
      <button class="btn primary" type="submit">Add topic</button>
    </form>
  </section>
  <section class="pane" id="p-progress" hidden>
    <div class="totals" id="totals" aria-live="polite"></div>
    <h2>Last 14 days</h2>
    <div class="strip" id="strip" role="img" aria-label="Minutes practiced per day for the last 14 days"></div>
    <h2>Progress by skill</h2>
    <div id="pgList"></div>
  </section>
</main>
)HTML") +
      R"HTML(<script>
const $ = s => document.querySelector(s);
const STATUSES = ['Not started', 'In progress', 'Done'];
let tab = 'skills', q = '', shown = [], all = [], timer = null;
function h(tag, props, ...kids) {
  const e = document.createElement(tag);
  for (const k in props || {}) {
    if (k === 'class') e.className = props[k];
    else if (k.startsWith('on')) e.addEventListener(k.slice(2), props[k]);
    else e.setAttribute(k, props[k]);
  }
  for (const c of kids.flat()) { if (c == null) continue; e.append(c.nodeType ? c : document.createTextNode(c)); }
  return e;
}
async function api(path, method, body) {
  const r = await fetch(path, { method: method || 'GET', headers: { 'Content-Type': 'application/json' },
                                body: body ? JSON.stringify(body) : undefined });
  const j = await r.json().catch(() => ({}));
  if (!r.ok) throw new Error(j.error || r.statusText);
  return j;
}
function fmt(m) { const hh = Math.floor(m / 60), mm = m % 60; return hh ? hh + 'h ' + (mm ? mm + 'm' : '') : mm + 'm'; }
function say(t) { $('#msg').textContent = t || ''; }
async function act(fn) { try { say(''); await fn(); await refresh(); } catch (e) { say(e.message); } }
function bar(pct) {
  const p = Math.min(100, pct), i = h('i', {}); i.style.width = p + '%';
  return h('div', { class: 'track', role: 'progressbar', 'aria-valuenow': String(p), 'aria-valuemin': '0', 'aria-valuemax': '100' }, i);
}
function show(t) {
  tab = t; say('');
  document.querySelectorAll('.pane').forEach(p => { p.hidden = p.id !== 'p-' + t; });
  document.querySelectorAll('#tabs button').forEach(b => b.setAttribute('aria-pressed', String(b.dataset.t === t)));
}
function renderTotals(st) {
  const box = $('#totals'); box.replaceChildren();
  const tt = all.reduce((a, s) => a + s.topics.length, 0), td = all.reduce((a, s) => a + s.topicsDone, 0);
  [[(st.totalMinutes / 60).toFixed(1), 'hours logged'], [st.streak, 'day streak'], [fmt(st.weekMinutes), 'past 7 days'],
   [st.skillCount, 'skills'], [td + '/' + tt, 'topics done']]
    .forEach(([v, l]) => box.append(h('div', {}, h('b', {}, v), h('span', {}, l))));
}
function renderStrip(st) {
  const strip = $('#strip'); strip.replaceChildren();
  const max = Math.max(30, ...st.days.map(d => d.minutes));
  st.days.forEach((d, i) => {
    const col = h('div', { class: 'col' + (d.minutes ? '' : ' zero'), title: d.date + ': ' + fmt(d.minutes) });
    col.style.height = (d.minutes ? Math.max(4, Math.round(d.minutes / max * 100)) : 2) + '%';
    strip.append(h('div', { class: 'day' + (i === st.days.length - 1 ? ' today' : '') }, col, d.date.slice(8)));
  });
}
function skillRow(s) {
  const pct = Math.min(100, s.progress);
  const mins = h('input', { type: 'number', min: '1', max: '1440', placeholder: 'min', 'aria-label': 'Minutes' });
  const note = h('input', { type: 'text', maxlength: '120', placeholder: 'What did you practice?', 'aria-label': 'Note' });
  const hist = s.recent.length
    ? h('details', {}, h('summary', {}, 'Recent sessions'),
        h('ul', { class: 'hist' }, s.recent.map(l => h('li', {}, l.date + ': ' + fmt(l.minutes) + (l.note ? ' - ' + l.note : '')))))
    : null;
  return h('article', { class: 'skill' },
    h('div', { class: 'top' }, h('h3', {}, s.name), h('span', { class: 'badge' }, s.level),
      h('span', { class: 'muted' }, (s.category || 'General') + ', goal ' + s.targetHours + 'h')),
    bar(pct),
    h('div', { class: 'meta' }, h('span', {}, fmt(s.totalMinutes) + ' of ' + s.targetHours + 'h (' + pct + '%)'),
      h('span', {}, s.topics.length ? s.topicsDone + ' of ' + s.topics.length + ' topics done' : 'No topics yet'),
      h('span', { class: 'muted' }, s.lastPracticed ? 'Last practiced ' + s.lastPracticed : 'Not practiced yet')),
    h('div', { class: 'actions' },
      [15, 30, 60].map(m => h('button', { class: 'btn', onclick: () => act(() => api('/api/skills/' + s.id + '/logs', 'POST', { minutes: m })) }, '+' + m + ' min')),
      mins, note,
      h('button', { class: 'btn primary', onclick: () => { const v = parseInt(mins.value, 10); if (!v) { say('Enter the minutes you practiced.'); return; } act(() => api('/api/skills/' + s.id + '/logs', 'POST', { minutes: v, note: note.value })); } }, 'Log session'),
      h('button', { class: 'btn danger', onclick: () => { if (confirm('Delete "' + s.name + '" and all its sessions and topics?')) act(() => api('/api/skills/' + s.id, 'DELETE')); } }, 'Delete')),
    hist);
}
function topicRow(s, t) {
  const sel = h('select', { 'aria-label': 'Status of ' + t.name }, STATUSES.map(x => h('option', { value: x }, x)));
  sel.value = t.status;
  sel.addEventListener('change', () => act(() => api('/api/skills/' + s.id + '/topics/' + t.id, 'POST', { status: sel.value })));
  return h('li', { class: 'topic st-' + STATUSES.indexOf(t.status) }, h('span', { class: 'tn' }, t.name), sel,
    h('button', { class: 'btn danger', onclick: () => act(() => api('/api/skills/' + s.id + '/topics/' + t.id, 'DELETE')) }, 'Remove'));
}
function render(st) {
  const sk = $('#p-skills'); sk.replaceChildren();
  if (!shown.length) sk.append(h('div', { class: 'empty' }, q ? 'No skills match "' + q + '".' : 'No skills yet. Open Add Skill to start.'));
  shown.forEach(s => sk.append(skillRow(s)));
  const tl = $('#tList'); tl.replaceChildren();
  if (!shown.length) tl.append(h('div', { class: 'empty' }, q ? 'Nothing matches "' + q + '".' : 'Add a skill first, then add topics to it.'));
  shown.forEach(s => tl.append(h('section', { class: 'tsec' },
    h('h3', {}, s.name, ' ', h('span', { class: 'muted' }, s.topicsDone + ' of ' + s.topics.length + ' done')),
    s.topics.length ? h('ul', { class: 'tl' }, s.topics.map(t => topicRow(s, t))) : h('p', { class: 'muted' }, 'No topics yet. Use Add Topic.'))));
  const sel = $('#tSkill'), cur = sel.value;
  sel.replaceChildren(...all.map(s => h('option', { value: String(s.id) }, s.name)));
  if (cur) sel.value = cur;
  renderTotals(st); renderStrip(st);
  const pl = $('#pgList'); pl.replaceChildren();
  if (!all.length) pl.append(h('div', { class: 'empty' }, 'Nothing to show yet.'));
  all.forEach(s => {
    const tp = s.topics.length ? Math.round(100 * s.topicsDone / s.topics.length) : 0;
    pl.append(h('div', { class: 'pg' }, h('b', {}, s.name + ' (' + s.level + ')'),
      bar(s.progress), h('div', { class: 'muted' }, fmt(s.totalMinutes) + ' of ' + s.targetHours + 'h, ' + Math.min(100, s.progress) + '% of goal'),
      bar(tp), h('div', { class: 'muted' }, s.topics.length ? s.topicsDone + ' of ' + s.topics.length + ' topics done (' + tp + '%)' : 'No topics added')));
  });
}
async function refresh() {
  const [list, st] = await Promise.all([api('/api/skills' + (q ? '?q=' + encodeURIComponent(q) : '')), api('/api/stats')]);
  shown = list; all = q ? await api('/api/skills') : list;
  render(st);
}
document.querySelectorAll('#tabs button').forEach(b => b.addEventListener('click', () => show(b.dataset.t)));
$('#search').addEventListener('input', ev => {
  clearTimeout(timer);
  timer = setTimeout(() => { q = ev.target.value.trim(); if (tab !== 'skills' && tab !== 'topics') show('skills'); refresh().catch(e => say(e.message)); }, 200);
});
$('#saveBtn').addEventListener('click', () => act(async () => {
  await api('/api/save', 'POST', {});
  $('#saved').textContent = 'Saved at ' + new Date().toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' });
}));
$('#addForm').addEventListener('submit', ev => {
  ev.preventDefault();
  act(async () => {
    await api('/api/skills', 'POST', { name: $('#fName').value, category: $('#fCat').value, targetHours: parseInt($('#fTarget').value, 10) || 100 });
    $('#fName').value = ''; $('#fCat').value = ''; show('skills');
  });
});
$('#topicForm').addEventListener('submit', ev => {
  ev.preventDefault();
  act(async () => {
    await api('/api/skills/' + $('#tSkill').value + '/topics', 'POST', { name: $('#tName').value });
    $('#tName').value = ''; show('topics');
  });
});
refresh().catch(e => say(e.message));
</script>
</body>
</html>
)HTML";
  return page;
}
