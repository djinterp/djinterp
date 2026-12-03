/*******************************************************************************
* djinterp [wasm]                                                 transcript.mjs
*
* The check of a module against its native tool (the wasm module's decision
* 13): a module's console is opened with a configuration and given lines,
* and what it answers is written as a transcript, which must be the native
* tool's byte for byte. The native tool writes the same frame from the same
* configuration and lines; this side makes the module's, and compares.
*   The frame: a first line "= STATUS", open's answer; then, for each line,
* "> LINE" and the reply as it stands, then a newline; a line with no reply
* gives "(none)". Lines are the lines file's, one a line, without their
* newline.
*
*   usage:   node tests/djinterp/modules/wasm/c/check/transcript.mjs
*                 [options] MODULE.wasm
*   options: --config FILE      the configuration's text (default: empty)
*            --lines FILE       the lines (default: none)
*            --env NAME=VALUE   an environment variable (any number)
*            --file NAME=PATH   a file the host holds (any number)
*            --expect FILE      the native tool's transcript, to compare
*            --out FILE         where to write the module's (default:
*                               standard output, when there is nothing to
*                               compare)
*   exit:    0 when written, or the same as --expect's; 1 when it differs
*            (the first line that does is named); 2 when the run could not
*            start
*
*
* path:      /tests/djinterp/modules/wasm/c/check/transcript.mjs
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.11.18
*******************************************************************************/

import { readFileSync, writeFileSync } from 'node:fs';
import { load } from '../../../../../../build/wasm/js/load.mjs';

function fail(message) {
  process.stderr.write('transcript.mjs: ' + message + '\n');
  process.exit(2);
}

const options = { config: '', lines: [], env: {}, files: null,
                  expect: null, out: null, module: null };
const args = process.argv.slice(2);

for (let i = 0; i < args.length; i++) {
  const arg = args[i];
  const value = () => args[++i] ?? fail(arg + ' takes a value');
  const pair = () => {
    const text = value();
    const at = text.indexOf('=');
    if (at < 1) fail(arg + ' takes NAME=VALUE');
    return [text.slice(0, at), text.slice(at + 1)];
  };
  if (arg === '--config') options.config = readFileSync(value(), 'utf8');
  else if (arg === '--lines') {
    const text = readFileSync(value(), 'utf8');
    options.lines = text === '' ? [] : text.replace(/\n$/, '').split('\n');
  } else if (arg === '--env') {
    const [k, v] = pair();
    options.env[k] = v;
  } else if (arg === '--file') {
    const [k, v] = pair();
    (options.files ??= {})[k] = readFileSync(v);
  } else if (arg === '--expect') options.expect = value();
  else if (arg === '--out') options.out = value();
  else if (arg.startsWith('--')) fail('no option ' + arg);
  else if (options.module === null) options.module = arg;
  else fail('one module only');
}
if (options.module === null) fail('no module named');

let module;
try {
  module = await load(readFileSync(options.module),
                      { env: options.env, files: options.files });
} catch (error) {
  fail(String(error.message || error));
}

const parts = ['= ' + module.open(options.config) + '\n'];

for (const line of options.lines) {
  const reply = module.line(line);
  parts.push('> ' + line + '\n' + (reply === null ? '(none)' : reply) + '\n');
}
module.host.flush();

const transcript = parts.join('');

if (options.out !== null) writeFileSync(options.out, transcript);
if (options.expect === null) {
  if (options.out === null) process.stdout.write(transcript);
  process.exit(0);
}

const expected = readFileSync(options.expect, 'utf8');

if (expected === transcript) {
  console.log('the same: ' + options.lines.length + ' lines, '
              + Buffer.byteLength(transcript) + ' bytes');
  process.exit(0);
}

const ours = transcript.split('\n');
const theirs = expected.split('\n');
let at = 0;
while (at < ours.length && at < theirs.length && ours[at] === theirs[at]) at++;
console.log('differs at line ' + (at + 1) + ':');
console.log('  native: ' + JSON.stringify(theirs[at] ?? '(the end)'));
console.log('  module: ' + JSON.stringify(ours[at] ?? '(the end)'));
process.exit(1);
