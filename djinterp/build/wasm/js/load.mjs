/*******************************************************************************
* djinterp [wasm]                                                       load.mjs
*
* Loads a module and speaks to it: compiles its bytes, checks what it
* imports against what the host supplies (refusing it, by name, for any it
* lacks) and what it exports against the set every module shares (saying
* which are missing: a module may still be checked when it cannot be drawn),
* starts it, and gives back its form, its console and a way to call any
* export with strings. Runs in a page, in a Worker and in node, and needs
* nothing but the language and host.mjs.
*
*   usage:
*     import { load } from './load.mjs';
*     const module = await load(bytes, { env: { NAME: 'value' } });
*     module.form;                      // 'djinterp-wasm/2026-11-18'
*     module.open('a configuration');   // 0, or the program's status
*     module.line('a line');            // the reply, as text
*     module.call('hc_run', 'text', 7); // strings in, a number out
*
*   load(source, options)
*     source    the module's bytes (an ArrayBuffer or a typed array), a
*               WebAssembly.Module, or a Response, which is streamed
*     options   host.mjs's createHost options (env, files, write, clock,
*               abort), or host: a host made already
*   It throws when the module imports what the host lacks, naming each.
*   What it gives:
*     instance, exports, host   the module, as WebAssembly gives it
*     form                      d_wasm_form's text, or null without it
*     missing                   the shared exports it lacks
*     open(config)              d_console_open over the text, as bytes
*     line(text)                d_console_line; the reply, or null
*     call(name, ...args)       an export, each string argument passed as
*                               its address and its length (freed after)
*
*
* path:      /build/wasm/js/load.mjs
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.11.18
*******************************************************************************/

import { createHost } from './host.mjs';

const encoder = new TextEncoder();
const decoder = new TextDecoder();

// the form this loader speaks, and the exports every module shares
export const FORM = 'djinterp-wasm/2026-11-18';
export const SHARED = ['memory', 'd_wasm_alloc', 'd_wasm_free', 'd_wasm_form',
                       'd_console_open', 'd_console_line',
                       'd_console_reply_size'];

async function compile(source) {
  if (source instanceof WebAssembly.Module) return source;
  if (typeof Response !== 'undefined' && source instanceof Response) {
    return WebAssembly.compileStreaming(source);
  }
  return WebAssembly.compile(source);
}

// the imports a module asks for that the host does not supply
export function lacking(module, imports) {
  return WebAssembly.Module.imports(module)
    .filter((i) => i.kind === 'function' &&
                   !(i.module in imports && i.name in imports[i.module]))
    .map((i) => i.module + '.' + i.name);
}

export async function load(source, options = {}) {
  const module = await compile(source);
  const host = options.host ?? createHost(options);
  const absent = lacking(module, host.imports);

  if (absent.length > 0) {
    throw new Error('the host lacks ' + absent.join(', '));
  }

  const names = WebAssembly.Module.exports(module).map((e) => e.name);
  const missing = SHARED.filter((name) => !names.includes(name));
  const instance = await WebAssembly.instantiate(module, host.imports);
  const x = instance.exports;

  host.attach(instance);

  const need = (name) => {
    if (typeof x[name] !== 'function') {
      throw new Error('the module exports no ' + name);
    }
    return x[name];
  };

  // a text into the module's memory: its address and its length
  const place = (text) => {
    const bytes = encoder.encode(text);
    const at = need('d_wasm_alloc')(Math.max(1, bytes.length)) >>> 0;
    if (at === 0) throw new Error('the module has no memory for the text');
    host.bytes().set(bytes, at);
    return [at, bytes.length];
  };

  const withText = (text, fn) => {
    const [at, size] = place(text);
    try {
      return fn(at, size);
    } finally {
      need('d_wasm_free')(at);
    }
  };

  return {
    instance,
    exports: x,
    host,
    missing,
    form: names.includes('d_wasm_form')
      ? host.readString(x.d_wasm_form() >>> 0) : null,

    open(config) {
      return withText(config, (at, size) => need('d_console_open')(at, size));
    },

    line(text) {
      return withText(text, (at, size) => {
        const reply = need('d_console_line')(at, size) >>> 0;
        const length = need('d_console_reply_size')() >>> 0;
        return reply === 0
          ? null
          : decoder.decode(host.bytes().slice(reply, reply + length));
      });
    },

    call(name, ...args) {
      const fn = need(name);
      const held = [];
      try {
        const flat = [];
        for (const arg of args) {
          if (typeof arg === 'string') {
            const [at, size] = place(arg);
            held.push(at);
            flat.push(at, size);
          } else {
            flat.push(arg);
          }
        }
        return fn(...flat);
      } finally {
        for (const at of held) need('d_wasm_free')(at);
      }
    },
  };
}
