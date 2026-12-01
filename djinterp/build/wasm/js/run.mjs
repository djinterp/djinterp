/*******************************************************************************
* djinterp [wasm]                                                        run.mjs
*
* Runs a module in node, as a program: it is instantiated with host.mjs's
* imports, one export is called, its output goes to node's standard output
* and standard error as it comes, and its result is node's exit status. A
* module that stops (abort, a failed assert, a trap) exits 134, after what
* it said.
*   The module's own `main` is the default export: clang names a wasm32
* `int main(void)` so, and it is called with no arguments (0 and 0). Another
* export is called with none, and its result, a number, is the status.
*
*   usage:   node build/wasm/js/run.mjs [options] MODULE.wasm
*   options: --env NAME=VALUE    an environment variable (any number)
*            --file NAME=PATH    a file the host holds, read from PATH
*                                (any number; with none, the host holds no
*                                files)
*            --export NAME       the export to call (default: main)
*            --no-clock          a host with no clock: d_host_clock answers
*                                -1, as a host may
*   exit:    the export's result; 134 when the module stops; 2 when the
*            run could not start (no module, an import the host lacks)
*
*
* path:      /build/wasm/js/run.mjs
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.11.18
*******************************************************************************/

import { readFileSync, writeSync } from 'node:fs';
import { createHost } from './host.mjs';

function fail(message) {
  process.stderr.write('run.mjs: ' + message + '\n');
  process.exit(2);
}

const env = {};
let files = null;
let exported = 'main';
let clock;
let path = null;

const args = process.argv.slice(2);
for (let i = 0; i < args.length; i++) {
  const arg = args[i];
  const pair = () => {
    const value = args[++i];
    const at = value === undefined ? -1 : value.indexOf('=');
    if (at < 1) fail(arg + ' takes NAME=VALUE');
    return [value.slice(0, at), value.slice(at + 1)];
  };
  if (arg === '--env') { const [k, v] = pair(); env[k] = v; }
  else if (arg === '--file') {
    const [k, v] = pair();
    (files ??= {})[k] = readFileSync(v);
  } else if (arg === '--export') {
    exported = args[++i] ?? fail('--export takes a name');
  } else if (arg === '--no-clock') {
    clock = () => -1n;
  }
  else if (arg.startsWith('--')) fail('no option ' + arg);
  else if (path === null) path = arg;
  else fail('one module only');
}
if (path === null) {
  fail('usage: node run.mjs [--env N=V] [--file N=PATH] [--export NAME] '
       + '[--no-clock] MODULE.wasm');
}

// each stream's bytes straight to node's own, as they come
const host = createHost({
  env,
  files,
  clock,
  write: (stream, bytes) => {
    if (stream !== 1 && stream !== 2) return -1;
    let done = 0;
    while (done < bytes.length) {
      done += writeSync(stream, bytes, done, bytes.length - done);
    }
    return bytes.length;
  },
  abort: (why) => process.stderr.write('the module stopped: ' + why + '\n'),
});

let instance;
try {
  const module = await WebAssembly.compile(readFileSync(path));
  const lacking = WebAssembly.Module.imports(module)
    .filter((i) => i.kind === 'function' &&
                   !(i.module in host.imports &&
                     i.name in host.imports[i.module]))
    .map((i) => i.module + '.' + i.name);
  if (lacking.length > 0) fail('the host lacks ' + lacking.join(', '));
  instance = await WebAssembly.instantiate(module, host.imports);
} catch (error) {
  fail(String(error.message || error));
}
host.attach(instance);

const fn = instance.exports[exported];
if (typeof fn !== 'function') {
  fail('the module exports no function ' + exported);
}

let status;
try {
  status = exported === 'main' ? fn(0, 0) : fn();
} catch (error) {
  if (host.stopped === null) {
    process.stderr.write('the module trapped: ' + error.message + '\n');
  }
  process.exit(134);
}
process.exit(Number(status) & 0xff);
