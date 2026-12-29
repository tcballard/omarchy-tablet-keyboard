import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import vm from 'node:vm';
import {root,hash} from '../scripts/template.mjs';
const file=p=>fs.readFileSync(root+'/'+p);
const text=p=>file(p).toString('utf8');
const keys=vm.runInNewContext(text('ui/Keys.js')+'\n;({layout, fun, legend})',{}, {timeout:500});
const board=keys.layout();
const get=code=>board.find(k=>k.code===code);

test('five rows, reachable key centres and unique physical codes',()=>{
  assert.equal(new Set(board.map(k=>k.code)).size,board.length);
  for(let row=0;row<5;row++){
    const rowKeys=board.filter(k=>k.row===row);
    assert.equal(rowKeys.length,[15,15,14,15,10][row]);
    let end=0;
    for(const k of rowKeys){
      assert(k.left>=end && k.right<=1276 && k.right-k.left>48);
      end=k.right;
    }
  }
  assert.equal(board.find(k=>k.row===4).code,125);
  assert.equal(get(28).row,1);
  assert.equal(get(57).label,'space');
});
test('UK symbols, Shift, Caps and the momentary function layer',()=>{
  for(const [code,expected] of [[3,'"'],[4,'£'],[40,'@'],[86,'|']])
    assert.equal(keys.legend(get(code),false,true,false),expected);
  assert.equal(keys.legend(get(30),false,true,true),'a');
  assert.equal(keys.legend(get(30),false,false,true),'A');
  assert.equal(keys.legend(get(86),true,false,false),'#');
  assert.equal(keys.fun(86),43);
  assert.equal(keys.fun(14),111);
  for(let i=1;i<=12;i++){
    assert.equal(keys.fun(i+1),i<11?58+i:76+i);
    assert.equal(keys.legend(get(i+1),true,false,false),'F'+i);
  }
});
test('plugin and native builds agree on release identity',()=>{
  const m=JSON.parse(text('manifest.json'));
  assert.equal(m.version,text('VERSION').trim());
  assert.equal(m.id,'io.github.tcballard.keyboard');
  assert(text('native/common.h').includes('setApplicationVersion("'+m.version+'")'));
  assert(text('Service.qml').includes('return "'+m.version+'"'));
  assert(text('BarWidget.qml').includes(m.id));
  for(const [exe,machine] of [['x86_64/host',62],['x86_64/keyboard',62],['aarch64/keyboard',183]]){
    const path='libexec/'+exe,b=file(path);
    assert.equal(b.readUInt16LE(18),machine);
    assert(!b.includes('TEST_LOCK')&&!b.includes('LAB_CODE')&&!b.includes('libQt6Test'));
    assert(fs.statSync(root+'/'+path).mode&0o111);
  }
});
test('integrity of the distributed runtime',()=>{
  const sums=text('SHA256SUMS').trim().split('\n');
  for(const line of sums){
    const [digest,p]=line.split('  ');
    assert.equal(hash(file(p)),digest,p);
  }
  for(const p of ['bin/check','bin/open','install','libexec/aarch64/keyboard','libexec/x86_64/host','libexec/x86_64/keyboard']){
    assert(sums.some(line=>line.endsWith('  ./'+p)));
    assert(fs.statSync(root+'/'+p).mode&0o111);
  }
});

test('tablet comparison ships both ARM64 controllers with verified inputs',()=>{
  const sums=text('ab/SHA256SUMS').trim().split('\n');
  for(const line of sums){
    const [digest,p]=line.split('  ');
    assert.equal(hash(file(p)),digest,p);
  }
  for(const name of ['blood','fast']){
    for(const tool of ['wire-test','keyboard']){
      const p='ab/'+name+'/'+tool, b=file(p);
      assert(sums.some(line=>line.endsWith('  '+p)));
      assert.equal(b.readUInt16LE(18),183);
      assert(fs.statSync(root+'/'+p).mode&0o111);
      assert(!b.includes('TEST_LOCK')&&!b.includes('LAB_CODE')&&!b.includes('libQt6Test'));
    }
  }
  assert(fs.statSync(root+'/ab/run').mode&0o111);
});
