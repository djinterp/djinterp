/*******************************************************************************
* djinterp [wasm]                                                    ostream.mjs
*
* module.sh's checks of the console stream in a module: probe_ostream.c's
* module, instantiated over js/host.mjs with a host that keeps what each stream
* is given and takes as much of it as the check says. A line per check, then
* exit 0 when all held.
*
*   usage:   node tests/djinterp/modules/wasm/c/check/ostream.mjs OSTREAM.wasm
*
*
* path:      /tests/djinterp/modules/wasm/c/check/ostream.mjs
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2026.12.29
*******************************************************************************/

import { readFileSync } from 'node:fs';
import { createHost } from '../../../../../../build/wasm/js/host.mjs';

const OUT = 1, ERR = 2;     // dj_ostream_console_channel
const TEXT = 0, BINARY = 4; // D_OSTREAM_BINARY
const HOST = 500 + 1;       // the host's backend, no terminal, bytes unaltered
const WRITTEN = 'caf\u00c3\u00a9 \u0001\r\n';

let failed = 0;

function check(what, held) {
  console.log((held ? 'held:   ' : 'FAILED: ') + what);
  failed += held ? 0 : 1;
}

const compiled = new WebAssembly.Module(readFileSync(process.argv[2]));

// a module over a host that takes `room(stream, size)` bytes of each write;
// what each stream was given, a character for each byte
async function open(room) {
  const given = { 1: '', 2: '' };
  const host = createHost({
    write(stream, bytes) {
      const taken = room(stream, bytes.length);
      if (taken > 0) {
        given[stream] += Buffer.from(bytes).toString('latin1', 0, taken);
      }
      return taken;
    },
  });
  const instance = await WebAssembly.instantiate(compiled, host.imports);
  host.attach(instance);
  return { given, calls: instance.exports };
}

const all = (stream, size) => size;

check('nothing but the host\'s write is imported',
      WebAssembly.Module.imports(compiled).map((i) => i.name).join() ===
      'd_host_write');

for (const [flags, name] of [[TEXT, 'text'], [BINARY, 'binary']]) {
  const out = await open(all);
  check(name + ': the host\'s backend, and what it says of itself',
        out.calls.d_probe_ostream_info(OUT, flags) === HOST);
  check(name + ': every byte goes',
        out.calls.d_probe_ostream_write(OUT, flags) === 0);
  check(name + ': as it is, and in order with printf',
        out.given[1] === '[' + WRITTEN + ']' && out.given[2] === '');

  const err = await open(all);
  check(name + ': standard error is the host\'s other stream',
        err.calls.d_probe_ostream_write(ERR, flags) === 0 &&
        err.given[1] === '[]' && err.given[2] === WRITTEN);
}

const full = await open((stream, size) => Math.min(size, 3));
check('a host with no room for the rest is ENOSPC',
      full.calls.d_probe_ostream_write(OUT, TEXT) === 1 &&
      full.given[1] === '[caf]');

const without = await open((stream, size) => (stream === 2 ? -1 : size));
check('a host without the stream is EBADF',
      without.calls.d_probe_ostream_write(ERR, TEXT) === 2 &&
      without.given[1] === '[]' && without.given[2] === '');

process.exit(failed === 0 ? 0 : 1);
