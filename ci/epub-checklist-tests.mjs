// For copyright/licensing information, see the repository COPYING file.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import test from 'node:test';
import vm from 'node:vm';
import { validate, renderHtml, renderMarkdown, loadContentAcceptance } from './render-epub-checklist.mjs';

const source = JSON.parse(fs.readFileSync(new URL('../doc/PHASE_7_EPUB_CHECKLIST.json', import.meta.url), 'utf8'));
const copy = () => structuredClone(source);

test('fixed-layout acceptance is separate, visible and cannot close unfinished gates', () => {
  const data = validate(loadContentAcceptance(copy()));
  assert.equal(data.fixedAcceptance.gates.length, 5);
  assert.equal(data.contentAcceptance.gates.length, 6);
  assert.ok(renderMarkdown(data).includes('X01-01'));
  assert.ok(renderHtml(data).includes('fixedAcceptance'));
  const gate = data.fixedAcceptance.gates[0];
  const parent = data.groups.flatMap(group => group.items).find(item => item.id === gate.id);
  gate.cases[0].status = 'pending'; delete gate.cases[0].verifiedOn;
  parent.status = 'complete'; parent.verifiedOn = data.updated;
  assert.throws(() => validate(data), /unfinished acceptance cases/);
  const unsafe = copy(); unsafe.fixedAcceptanceSource = '../private.json';
  assert.throws(() => loadContentAcceptance(unsafe), /Invalid content acceptance source/);
});

test('finite content cases preserve parent counts and require evidence', () => {
  const data = validate(loadContentAcceptance(copy()));
  assert.equal(data.contentAcceptance.gates.length, 6);
  const gate = data.contentAcceptance.gates[0];
  const done = gate.cases.find(item => item.status === 'complete');
  assert.ok(done);
  assert.ok(renderMarkdown(data).includes('- [x] **' + done.id));
  assert.ok(renderHtml(data).includes('Acceptance cases: '));
  const parent = data.groups.flatMap(group => group.items).find(item => item.id === gate.id);
  parent.status = 'complete'; parent.verifiedOn = data.updated;
  // Construct an unfinished case explicitly; the real first gate may now be
  // fully verified. A regression must still prevent its parent from closing.
  done.status = 'pending'; delete done.verifiedOn;
  assert.throws(() => validate(data), /unfinished acceptance cases/);
  done.status = 'complete';
  parent.status = 'partial'; delete parent.verifiedOn;
  delete done.verifiedOn;
  assert.throws(() => validate(data), /dated evidence/);
});

test('completed slices retain dated evidence and parent references', () => {
  assert.ok(validate(copy()).sliceChecks.items.length >= 3);
  for (const item of source.sliceChecks.items) {
    assert.ok(item.evidence.length);
    if (item.status === 'complete') assert.ok(item.verifiedOn);
    assert.ok(source.groups.flatMap(group => group.items).some(parent => parent.id === item.parent));
  }
});
test('a slice cannot refer to a missing or reader-only parent', () => {
  for (const parent of ['P7-R99', 'THR-01', 'ABK-01', 'P7-X01', '']) {
    const data = copy(); data.sliceChecks.items[0].parent = parent;
    assert.throws(() => validate(data), /content phase parent/);
  }
});
test('slice completion requires current dated evidence', () => {
  const data = copy(); delete data.sliceChecks.items[0].verifiedOn;
  assert.throws(() => validate(data), /dated verification/);
  data.sliceChecks.items[0].verifiedOn = '9999-01-01';
  assert.throws(() => validate(data), /dated verification/);
});
test('unknown evidence and duplicate slice IDs fail validation', () => {
  const data = copy();
  const nextEvidence = Math.max(0, ...Object.keys(data.evidence).map(id => Number(id.slice(1))).filter(Number.isFinite)) + 1;
  data.sliceChecks.items[0].evidence = ['E' + nextEvidence];
  assert.throws(() => validate(data), /Unknown evidence/);
  const duplicate = copy(); duplicate.sliceChecks.items[1].id = duplicate.sliceChecks.items[0].id;
  assert.throws(() => validate(duplicate), /duplicate item/);
});
test('evidence IDs can grow beyond two digits without changing phase counts', () => {
  const data = copy();
  const next = Math.max(99, ...Object.keys(data.evidence).map(id => Number(id.slice(1))).filter(Number.isFinite)) + 1;
  const id = 'E' + next;
  data.evidence[id] = {...data.evidence[data.latestValidation.evidence], label: 'Three-digit evidence regression'};
  data.sliceChecks.items[0].evidence = [id];
  assert.doesNotThrow(() => validate(data));
  assert.ok(renderHtml(data).includes(id));
  assert.ok(renderMarkdown(data).includes(id));
  const count = value => value.groups.flatMap(group => group.items).filter(item => item.status === 'complete').length;
  assert.equal(count(data), count(source));
  const invalid = copy();
  invalid.evidence.E10x = {...data.evidence[id]};
  assert.throws(() => validate(invalid), /Invalid evidence/);
});
test('implementation progress cannot declare unfinished phase complete', () => {
  const data = copy(); data.declaredComplete = true;
  const parent = data.groups.flatMap(group => group.items).find(item => item.id === data.sliceChecks.items[0].parent);
  parent.status = 'partial'; delete parent.verifiedOn;
  assert.throws(() => validate(data), /required checkpoints remain open/);
});
test('Markdown ticks slices separately from unchanged parent/phase counts', () => {
  const text = renderMarkdown(source);
  const items = source.groups.flatMap(group => group.items);
  assert.ok(text.includes('Verified checkpoints: ' + items.filter(item => item.status === 'complete').length + '/' + items.length));
  for (const item of source.sliceChecks.items) {
    assert.ok(text.includes('- [' + (item.status === 'complete' ? 'x' : ' ') + '] **' + item.id));
    const parent = items.find(parent => parent.id === item.parent);
    assert.ok(text.includes('- [' + (parent.status === 'complete' ? 'x' : ' ') + '] **' + item.parent));
  }
});
test('partial slices stay unticked and cannot gain undated completion', () => {
  const data = copy();
  const item = data.sliceChecks.items[0];
  item.status = 'partial'; delete item.verifiedOn;
  assert.doesNotThrow(() => validate(data));
  const text = renderMarkdown(data);
  assert.ok(text.includes('- [ ] **' + item.id));
  assert.ok(!text.includes('- [x] **' + item.id));
  const items = data.groups.flatMap(group => group.items);
  assert.ok(text.includes('Verified checkpoints: ' + items.filter(item => item.status === 'complete').length + '/' + items.length));
  item.status = 'complete';
  assert.throws(() => validate(data), /dated verification/);
});
test('HTML contains the slice data and valid offline script', () => {
  const html = renderHtml(source);
  assert.ok(html.includes('Reflowable slices:'));
  const scripts = [...html.matchAll(/<script(?: [^>]*)?>([\s\S]*?)<\/script>/g)];
  assert.equal(scripts.length, 2);
  const data = JSON.parse(scripts[0][1]);
  assert.deepEqual(data.sliceChecks, source.sliceChecks);
  assert.doesNotThrow(() => new vm.Script(scripts[1][1]));
});
test('Books sample evidence is separate from Thorium and phase completion', () => {
  const data = validate(copy());
  const books = data.readerChecks.items.filter(item => item.id.startsWith('ABK-'));
  assert.ok(books.length >= 8);
  for (const item of books.filter(item => item.status === 'complete')) {
    assert.match(item.verifiedOn, /^\d{4}-\d{2}-\d{2}$/);
    assert.ok(item.verifiedOn <= data.updated && item.evidence.length);
  }
  assert.ok(!data.groups.flatMap(group => group.items).some(item => item.id.startsWith('ABK-')));
  const markdown = renderMarkdown(data);
  for (const item of books)
    assert.ok(markdown.includes('- [' + (item.status === 'complete' ? 'x' : ' ') + '] **' + item.id));
  const phaseItems = data.groups.flatMap(group => group.items);
  assert.ok(markdown.includes('Verified checkpoints: ' + phaseItems.filter(item => item.status === 'complete').length + '/' + phaseItems.length));
  const html = renderHtml(data);
  assert.ok(html.includes("['THR-', 'Thorium'], ['ABK-', 'Apple Books']"));
  const invalid = copy();
  invalid.readerChecks.items.find(item => item.id === 'ABK-01').id = 'BOOK-01';
  assert.throws(() => validate(invalid), /Invalid\/duplicate item/);
  const undated = copy();
  undated.readerChecks.items.find(item => item.id === 'ABK-01').status = 'complete';
  delete undated.readerChecks.items.find(item => item.id === 'ABK-01').verifiedOn;
  assert.throws(() => validate(undated), /dated verification/);
});
test('offline Books ticks restore without altering verified reader or phase counters', () => {
  const key = 'apscribe-epub-phase7-personal-review-v1';
  const storage = new Map([[key, JSON.stringify({schema:1, phase:source.phase, reviewed:{'THR-01':false}})]]);
  function run() {
    const nodes = [];
    const element = tag => {
      const node = {tag, children:[], dataset:{}, listeners:{}, textContent:'',
        append(...children) { this.children.push(...children); },
        setAttribute(name, value) { this[name] = value; },
        addEventListener(name, callback) { this.listeners[name] = callback; }};
      nodes.push(node); return node;
    };
    for (const id of ['checklist-data','feedback','review-count','entry-count','review-explanation','revision','verified-count','phase-status',
      'verified-progress','checklist','save-review','load-review','print']) element('div').id = id;
    const get = id => nodes.find(node => node.id === id);
    get('checklist-data').textContent = JSON.stringify(source);
    const window = {localStorage:{getItem:key=>storage.get(key), setItem:(key,value)=>storage.set(key,value)},
      addEventListener() {}};
    const html = renderHtml(source);
    const script = [...html.matchAll(/<script(?: [^>]*)?>([\s\S]*?)<\/script>/g)][1][1];
    vm.runInNewContext(script, {document:{createElement:element, getElementById:get}, window});
    return get;
  }
  const get = run();
  const counts = get('verified-count').textContent;
  const phase = source.groups.flatMap(group => group.items);
  assert.ok(counts.includes('Verified phase checkpoints: ' + phase.filter(item => item.status === 'complete').length + '/' + phase.length));
  for (const [prefix, label] of [['THR-', 'Thorium'], ['ABK-', 'Apple Books']]) {
    const samples = source.readerChecks.items.filter(item => item.id.startsWith(prefix));
    assert.ok(counts.includes(label + ' sample subchecks: ' + samples.filter(item => item.status === 'complete').length + '/' + samples.length));
  }
  assert.equal(get('review-THR-01').checked, false);
  const book = source.readerChecks.items.find(item => item.id.startsWith('ABK-'));
  const checkbox = get('review-' + book.id);
  assert.equal(checkbox.checked, book.status === 'complete');
  checkbox.checked = !checkbox.checked; checkbox.listeners.change();
  assert.equal(get('verified-count').textContent, counts);
  assert.equal(get('phase-status').textContent, 'Phase 7 is still in progress — not complete.');
  const restored = run();
  assert.equal(restored('review-' + book.id).checked, checkbox.checked);
  assert.equal(restored('verified-count').textContent, counts);
  assert.equal(restored('status-' + book.id).textContent, get('status-' + book.id).textContent);
});

// Isolated DOM/storage model: never access the user's browser or personal review.
function reviewPage({data=copy(), storage=new Map(), readThrows=false, writeThrows=false}={}) {
  const nodes=[];let writes=0;
  const element=tag=>{
    const node={tag,children:[],dataset:{},listeners:{},textContent:'',
      append(...children){this.children.push(...children);},
      setAttribute(name,value){this[name]=value;},
      addEventListener(name,callback){this.listeners[name]=callback;},
      querySelectorAll(){return nodes.filter(node=>node.tag==='input'&&node.type==='checkbox');}};
    nodes.push(node);return node;
  };
  for(const id of ['checklist-data','feedback','review-count','entry-count','review-explanation','revision','verified-count','phase-status','verified-progress','checklist','save-review','load-review','print'])element('div').id=id;
  const get=id=>nodes.find(node=>node.id===id);
  get('checklist-data').textContent=JSON.stringify(data);
  const window={localStorage:{getItem(key){if(readThrows)throw Error('Storage blocked');return storage.get(key);},setItem(key,value){++writes;if(writeThrows)throw Error('Quota');storage.set(key,value);}},addEventListener(){}};
  const script=[...renderHtml(data).matchAll(/<script(?: [^>]*)?>([\s\S]*?)<\/script>/g)][1][1];
  vm.runInNewContext(script,{document:{createElement:element,getElementById:get},window});
  return {get,storage,writes:()=>writes};
}
const reviewKey='apscribe-epub-phase7-personal-review-v1';
const reviewItems=data=>[...data.groups.flatMap(g=>g.items),...data.readerChecks.items,...data.sliceChecks.items];
const storedReview=reviewed=>JSON.stringify({schema:1,phase:source.phase,checklistRevision:'2026-11-04',reviewed});

test('partial acceptance evidence has a clear label without an undefined completion date',()=>{
  const data=loadContentAcceptance(copy()),gate=data.fixedAcceptance.gates[0],part=gate.cases[0];
  part.status='partial';delete part.verifiedOn;
  const parent=data.groups.flatMap(g=>g.items).find(i=>i.id===gate.id);
  parent.status='partial';delete parent.verifiedOn;validate(data);
  const markdown=renderMarkdown(data);
  assert.ok(markdown.includes('[Evidence]('+part.evidence+') · Partial work; not a completion date'));
  assert.doesNotMatch(markdown,/\[Evidence\][^\n]*undefined/);
  const page=reviewPage({data}),links=[];
  const visit=node=>{if(node.tag==='a')links.push(node);for(const child of node.children||[])if(typeof child==='object')visit(child);};
  visit(page.get('checklist'));
  assert.ok(links.some(link=>link.href===part.evidence&&link.textContent==='Evidence (partial work)'));
  const done=gate.cases[1];assert.equal(done.status,'complete');
  assert.ok(links.some(link=>link.href===done.evidence&&link.textContent==='Evidence · '+done.verifiedOn));
  assert.ok(links.every(link=>!link.textContent.includes('undefined')));
  assert.equal(page.writes(),0);
});

test('fresh checklist separates technical entries from default personal ticks without writing storage',()=>{
  const count=reviewItems(source).filter(i=>i.status==='complete').length,total=reviewItems(source).length;
  const page=reviewPage();
  assert.equal(page.get('entry-count').textContent,'Technically verified entries: '+count+'/'+total);
  assert.equal(page.get('review-count').textContent,'Your personal cross-checks: '+count+'/'+total);
  assert.match(page.get('review-explanation').textContent,/Using verified defaults/);
  assert.match(page.get('review-explanation').textContent,/0 verified entries are unchecked/);
  assert.equal(page.writes(),0);
});
test('nine saved false overrides explain the reported 111-to-102 case without resetting ticks',()=>{
  const items=reviewItems(source),complete=items.filter(i=>i.status==='complete'),total=items.length;
  const reviewed=Object.fromEntries(complete.slice(0,9).map(i=>[i.id,false]));
  const raw=storedReview(reviewed),storage=new Map([[reviewKey,raw]]),page=reviewPage({storage});
  assert.equal(page.get('entry-count').textContent,'Technically verified entries: '+complete.length+'/'+total);
  assert.equal(page.get('review-count').textContent,'Your personal cross-checks: '+(complete.length-9)+'/'+total);
  assert.match(page.get('review-explanation').textContent,/Saved personal review restored/);
  assert.match(page.get('review-explanation').textContent,/9 verified entries are unchecked/);
  for(const id of Object.keys(reviewed))assert.equal(page.get('review-'+id).checked,false);
  assert.equal(storage.get(reviewKey),raw);assert.equal(page.writes(),0);
});
test('opposite personal overrides remain visible even when their net count cancels',()=>{
  const items=reviewItems(source),done=items.find(i=>i.status==='complete'),unfinished=items.find(i=>i.status!=='complete');
  const page=reviewPage({storage:new Map([[reviewKey,storedReview({[done.id]:false,[unfinished.id]:true})]])});
  assert.match(page.get('review-explanation').textContent,/1 verified entries are unchecked/);
  assert.match(page.get('review-explanation').textContent,/1 unfinished entries are personally ticked/);
  assert.equal(page.get('status-'+unfinished.id).textContent,unfinished.status==='partial'?'Partial — not complete':'Pending');
  assert.equal(page.get('phase-status').textContent,'Phase 7 is still in progress — not complete.');
});
test('explicit tick change persists and reloads without changing technical counts',()=>{
  const storage=new Map(),page=reviewPage({storage}),item=reviewItems(source).find(i=>i.status==='complete');
  const technical=page.get('entry-count').textContent,phase=page.get('verified-count').textContent;
  const box=page.get('review-'+item.id);box.checked=false;box.listeners.change();
  assert.equal(page.writes(),1);assert.equal(JSON.parse(storage.get(reviewKey)).reviewed[item.id],false);
  const reopened=reviewPage({storage});assert.equal(reopened.get('review-'+item.id).checked,false);
  assert.equal(reopened.get('entry-count').textContent,technical);assert.equal(reopened.get('verified-count').textContent,phase);assert.equal(reopened.writes(),0);
});
test('an earlier unchecked review remains personal when that entry becomes verified',()=>{
  const data=copy(),item=data.groups.flatMap(g=>g.items).find(i=>i.status==='complete');
  const page=reviewPage({data,storage:new Map([[reviewKey,storedReview({[item.id]:false})]])});
  assert.equal(page.get('review-'+item.id).checked,false);
  assert.match(page.get('status-'+item.id).textContent,/Verified/);
  assert.match(page.get('review-explanation').textContent,/1 verified entries are unchecked/);
});
test('malformed stored review falls back honestly without overwriting it',()=>{
  const raw='{broken',storage=new Map([[reviewKey,raw]]),page=reviewPage({storage});
  assert.match(page.get('feedback').textContent,/Saved review was not recognized|cannot restore/);
  assert.match(page.get('review-explanation').textContent,/no saved personal review loaded/);
  assert.equal(storage.get(reviewKey),raw);assert.equal(page.writes(),0);
});
test('unavailable storage explains fallback and does not change verified entries',()=>{
  const page=reviewPage({readThrows:true});assert.match(page.get('feedback').textContent,/cannot restore your ticks/);
  assert.match(page.get('review-explanation').textContent,/Using verified defaults/);assert.equal(page.writes(),0);
  const technical=page.get('entry-count').textContent,item=reviewItems(source)[0];
  page.get('review-'+item.id).checked=false;page.get('review-'+item.id).listeners.change();
  assert.match(page.get('feedback').textContent,/this open page only/);assert.equal(page.get('entry-count').textContent,technical);
});
test('storage write failure keeps the open-page tick and warns about durability',()=>{
  const page=reviewPage({writeThrows:true}),item=reviewItems(source)[0];
  const technical=page.get('entry-count').textContent,box=page.get('review-'+item.id);box.checked=false;box.listeners.change();
  assert.equal(box.checked,false);assert.equal(page.writes(),1);assert.match(page.get('feedback').textContent,/Save a review copy before closing/);
  assert.equal(page.get('entry-count').textContent,technical);assert.match(page.get('review-explanation').textContent,/1 verified entries are unchecked/);
});
test('loading a review copy updates only personal ticks and rejects invalid copies transactionally',async()=>{
  const page=reviewPage(),item=reviewItems(source)[0],technical=page.get('entry-count').textContent;
  const input=page.get('load-review'),raw=storedReview({[item.id]:false});
  await input.listeners.change({target:{files:[{size:raw.length,text:async()=>raw}],value:'proof.json'}});
  assert.equal(page.get('review-'+item.id).checked,false);assert.match(page.get('review-explanation').textContent,/Personal review copy loaded/);
  assert.equal(page.get('entry-count').textContent,technical);const stored=page.storage.get(reviewKey);
  const invalid=storedReview({'unknown-item':true});
  await input.listeners.change({target:{files:[{size:invalid.length,text:async()=>invalid}],value:'invalid.json'}});
  assert.match(page.get('feedback').textContent,/Review was not loaded/);assert.equal(page.storage.get(reviewKey),stored);assert.equal(page.get('review-'+item.id).checked,false);
});
test('all personally ticked entries still cannot certify the unfinished phase',()=>{
  const items=reviewItems(source),page=reviewPage({storage:new Map([[reviewKey,storedReview(Object.fromEntries(items.map(i=>[i.id,true])))]])});
  assert.equal(page.get('review-count').textContent,'Your personal cross-checks: '+items.length+'/'+items.length);
  assert.match(page.get('review-explanation').textContent,new RegExp(items.filter(i=>i.status!=='complete').length+' unfinished entries are personally ticked'));
  assert.equal(page.get('phase-status').textContent,'Phase 7 is still in progress — not complete.');
});
