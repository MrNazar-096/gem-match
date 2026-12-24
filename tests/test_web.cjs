// 在 source 运行 node tests/test_web.cjs。只依赖 Node.js 内置模块。
// 从交付的单页文件加载实际脚本。DOM、时钟、音频为测试替身，不测浏览器绘制和播放效果。
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");
const html = fs.readFileSync(path.join(__dirname, "../web/index.html"), "utf8");
const script = html.match(/<script>([\s\S]*?)<\/script>/)[1];
const nodes = new Map();
function element() {
  const classes = new Set();
  return {
    classList: {add: x => classes.add(x), remove: x => classes.delete(x),
      toggle: (x, on) => on ? classes.add(x) : classes.delete(x)},
    style: {setProperty() {}}, setAttribute() {}, addEventListener() {},
    remove() {}, appendChild() {}, querySelectorAll: () => []
  };
}
for (const [, id] of html.matchAll(/\bid="([^"]+)"/g)) nodes.set(id, element());
const document = {createElement: element, addEventListener() {},
  getElementById(id) { assert(nodes.has(id), id); return nodes.get(id); }};
let seed = 4;
const random = () => ((seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0) / 2**32);
const ctx = {document, window: {matchMedia: () => ({matches:true})},
  Math: Object.assign(Object.create(Math), {random}), assert,
  setTimeout: fn => fn(), clearTimeout() {}, requestAnimationFrame: fn => fn()};
// 将断言插入闭包的测试副本，发布的 HTML 不暴露任何测试接口。
const tests = async function () {
  soundOn = false;
  const colors = () => grid.flat().map(g => g.type);
  function check() {
    assert.equal(colors().length, 64);
    assert(!anyMatch());
    assert(findPossibleMove());
    grid.forEach((row,r) => row.forEach((g,c) => {
      assert.equal(g.r, r); assert.equal(g.c, c);
    }));
  }
  function dead() {
    grid.forEach((row,r) => row.forEach((g,c) => {g.type=(r+c)%6;}));
  }
  for (let k=0;k<200;k++) {newGame(); check();}
  dead();
  const before = colors();
  assert.equal(findPossibleMove(), null);
  await attemptSwap(0,0,0,1);
  assert.deepEqual(colors(),before);
  assert.equal(moves,30); assert.equal(score,0); assert(!busy);
  // 让前59次打乱原地不动，第60次按预先找到的可行排列重排，验证最后一次仍有效。
  const orig = Math.random;
  let plan;
  for (let attempt=0;attempt<1000;attempt++) {
    const p=[], a=before.slice();
    for (let i=63;i>0;i--) {
      const x=orig(), j=Math.floor(x*(i+1));
      p.push(x); [a[i],a[j]]=[a[j],a[i]];
    }
    grid.flat().forEach((g,i)=>g.type=a[i]);
    if (!anyMatch() && findPossibleMove()) {plan=p;break;}
  }
  assert(plan);
  dead();
  let calls=0;
  Math.random=()=>calls++ < 59*63 ? 0.99999 : plan.shift();
  reshuffleTypes(false);
  assert.equal(calls,60*63);
  assert.deepEqual(colors().sort(),before.slice().sort()); check();
  // 60 次都无解，必须执行重建。
  dead(); calls=0;
  Math.random=()=>calls++ < 60*63 ? 0.99999 : orig();
  reshuffleTypes(true);
  assert(calls>60*63); check();
  Math.random=orig;
  // 先用顶部交换造成三连，固定补位为 0、1、2，恰好生成死局。
  function setup() {
    dead();
    grid[0][1].type=0; grid[0][2].type=3; grid[0][3].type=0;
    const fills=[0,1,2];
    Math.random=()=>fills.length ? (fills.shift()+0.1)/6 : orig();
  }
  setup();
  await attemptSwap(0,2,0,3);
  assert.equal(moves,29); assert.equal(score,60); check();
  assert.match(toastEl.textContent,/洗牌/);
  for (const start of [2940,2920]) {
    newGame(); setup(); moves=1; score=start;
    await attemptSwap(0,2,0,3);
    assert.equal(score,start+60); assert.equal(moves,0); assert(over);
    assert.deepEqual(colors(),before); // 末步保持死局，未洗牌
    assert.match(endTitleEl.textContent, start===2940 ? /赢了/ : /步数用完/);
  }
  Math.random=orig;
  newGame();
  assert(!over && !busy && !score && !bestChain && moves===30);
  score=2940;
  const pending=attemptSwap(...findPossibleMove());
  assert(busy);
  newGame(); assert.equal(score,2940);
  await pending;
  assert(score>=3000 && moves===29 && !over);
  await attemptSwap(...findPossibleMove());
  assert(moves===28 && !over);
  newGame();
  for (let i=1;i<=30;i++) {
    await attemptSwap(...findPossibleMove());
    assert.equal(moves,30-i); assert.equal(over,i===30);
    assert(!busy && !anyMatch());
  }
  assert(bestChain>=2);
  // 下面的固定棋盘与 Python 测试的种子 1 棋局相同，分两轮各消三颗。
  newGame();
  const rows=['51052204','20255142','30544543','43432152','41044011','13240242','42313505','20542445'];
  grid.flat().forEach((g,i)=>g.type=Number(rows[i>>3][i%8]));
  const fills=[4,5,4,0,4,2];
  Math.random=()=>fills.length ? (fills.shift()+0.1)/6 : orig();
  await attemptSwap(2,5,2,6);
  assert.equal(bestChain,2); assert.equal(score,180); assert.equal(moves,29);
  check();
  return "PASS: 200 openings, rollback, shuffle/rescue, last turn, win/loss, reset, busy, 30 moves, 2-round cascade";
};
const mark = script.lastIndexOf("})();");
assert(mark>0);
const run = script.slice(0,mark) + "return ("+tests.toString()+")();\n" + script.slice(mark);
vm.runInNewContext(run,ctx,{timeout:5000}).then(console.log).catch(e=>{console.error(e);process.exitCode=1;});
