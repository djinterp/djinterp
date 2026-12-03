/*******************************************************************************
* djinterp [wasm]                                                    console.mjs
*
* module.sh's checks of a module through build/wasm/js/load.mjs:
* probe_console.c's module, loaded with an environment, for its form, the
* shared exports, its console and the environment reader; and a module that
* imports what no host supplies, which load must refuse by name. A line per
* check, then exit 0 when all held.
*
*   usage:   node tests/djinterp/modules/wasm/c/check/console.mjs
*                 CONSOLE.wasm UNKNOWN.wasm
*
*
* path:      /tests/djinterp/modules/wasm/c/check/console.mjs
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.11.18
*******************************************************************************/

import { readFileSync } from 'node:fs';
import { FORM, load } from '../../../../../../build/wasm/js/load.mjs';

let failed = 0;

function check(what, held) {
  console.log((held ? 'held:   ' : 'FAILED: ') + what);
  failed += held ? 0 : 1;
}

const [consolePath, unknownPath] = process.argv.slice(2);
const module = await load(readFileSync(consolePath), {
  env: { SHORT: 'abc', LONG: 'x'.repeat(100), EMPTY: '' },
});

check('the form is ' + FORM, module.form === FORM);
check('every shared export is there', module.missing.length === 0);
check('a line before open is answered', module.line('early') === '|early|1');
check('open "bad" is the program\'s 7', module.open('bad') === 7);
check('open is 0', module.open('cfg') === 0);
check('a line', module.line('hello') === 'cfg|hello|1');
check('another, counted', module.line('again') === 'cfg|again|2');
check('an empty line', module.line('') === 'cfg||3');
check('UTF-8 both ways', module.line('é ✓') === 'cfg|é ✓|4');
check('no reply is null', module.line('none') === null);
check('a long line, cut by the program',
      module.line('y'.repeat(400)).length === 255);

// result * 1000 + length: 1 read, 0 unset, -1 too small
const getenv = (name, size) => module.call('d_probe_console_getenv', name,
                                           size);
check('getenv: a value read', getenv('SHORT', 64) === 1003);
check('getenv: an empty value read', getenv('EMPTY', 64) === 1000);
check('getenv: unset', getenv('NOT_SET', 64) === 0);
check('getenv: too long for the buffer, its length said',
      getenv('LONG', 64) === -1000 + 100);
check('getenv: no buffer, its length said', getenv('SHORT', 0) === -1000 + 3);
check('getenv: a buffer of exactly length + 1', getenv('SHORT', 4) === 1003);
check('getenv: a buffer of exactly its length', getenv('SHORT', 3) === -997);

let refused = '';
try {
  await load(readFileSync(unknownPath));
} catch (error) {
  refused = String(error.message);
}
check('a module importing what the host lacks is refused, by name',
      refused === 'the host lacks env.d_probe_link_nowhere');

process.exit(failed === 0 ? 0 : 1);
