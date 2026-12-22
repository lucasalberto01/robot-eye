const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const html = fs.readFileSync(path.join(__dirname, '../../simulator/index.html'), 'utf8');
const script = html.match(/<script>([\s\S]*?)<\/script>/)[1];
const elements = new Map();
const buttons = [];
const canvas = new Proxy({}, { get: () => () => {} });
function element() {
    return {
        dataset: {},
        style: {},
        classList: { toggle() {} },
        append(child) { buttons.push(child); },
        getContext() { return canvas; }
    };
}
const doc = {
    getElementById(id) {
        if (!elements.has(id)) elements.set(id, element());
        return elements.get(id);
    },
    createElement: element,
    querySelectorAll(selector) {
        const key = selector === '[data-emotion]' ? 'emotion' : 'gaze';
        return buttons.filter(b => key in b.dataset);
    }
};

let now = 0, frame;
vm.runInNewContext(script, {
    document: doc,
    performance: { now: () => now },
    requestAnimationFrame(fn) { frame = fn; }
});
const get = id => doc.getElementById(id);
const emotion = id => buttons.find(b => b.dataset.emotion === id).onclick();
function tick(t) { now = t; frame(t); }
function startle(t) { now = t; get('startle').onclick(); }

emotion('happy');
tick(700);
startle(1000);
tick(1200);
startle(1200);
tick(2180);
assert.equal(get('emotionName').textContent, 'FELIZ');
tick(3000);

emotion('surprise');
tick(3300);
startle(3400);
tick(5000);
assert.equal(get('emotionName').textContent, 'SURPRESO');

emotion('sleep');
tick(6800);
startle(7000);
startle(7100);
tick(8180);
assert.equal(get('emotionName').textContent, 'NORMAL');
console.log('RobotEyes simulator startle checks passed');
