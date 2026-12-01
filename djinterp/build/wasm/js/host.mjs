/*******************************************************************************
* djinterp [wasm]                                                       host.mjs
*
* The host's imports, implemented: the five of the host interface (d_host_*)
* and, for modules built before them, the four old ones (gt_host_*). It runs
* in a page, in a Worker and in node, and needs nothing but the language.
*   createHost(options) gives a host. A module is instantiated with its
* `imports`, and the instance is given back with `attach(instance)`, after
* which the imports can reach the module's memory. Each import has a
* default, and options replace them:
*     env     an object of names and values: the environment. Default: none.
*     files   an object of names and contents (a Uint8Array, or a string,
*             read as UTF-8): the files d_host_read reads. Default: none, so
*             a read answers that the host holds no files.
*     write   (stream, bytes) => the count taken: stream 1 is standard
*             output and 2 standard error. Default: each is written to the
*             console a line at a time; flush() writes a last, unended line.
*     clock   (which) => nanoseconds, as a BigInt, or -1n for no such
*             clock: 0 is the real time since 1970-01-01 00:00 UTC, 1 a
*             monotonic count. Default: Date.now() and performance.now().
*     abort   (why) => nothing: the module says why it stops, just before
*             it traps. Default: written to the console's errors. Either
*             way the host keeps it, as `stopped`.
* Pointers come as wasm32's i32, and are read as unsigned.
*   The interface's rules: an import is called only from a module's
* exported call, never while it is instantiated; one thread; a pointer is
* valid for the call alone; names and values pass as bytes, and a value
* holding a NUL is refused, since C could not tell it from its end.
*
*
* path:      /build/wasm/js/host.mjs
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.11.18
*******************************************************************************/

const encoder = new TextEncoder();
const decoder = new TextDecoder();

// what d_host_read answers when the host holds no files at all
const NO_FILES = -2;


/*==============================================================================
  1.  REALS, FOR THE OLD IMPORTS
================================================================================
  printf's real conversions (%f %e %g, their upper-case forms, and the flags
'+', ' ' and '#'): every digit is made from the double's exact value, in
BigInt, and an exact tie goes to the even digit, as C's printf does on
Linux, macOS and Windows. ECMAScript's toFixed and toExponential take the
larger digit on a tie, so they are not used. Then strtod: the longest
prefix C would read, valued by ECMAScript's exact conversion. */

const VIEW = new DataView(new ArrayBuffer(8));
const TEN = 10n;

// a finite a >= 0 as m * 2^e exactly, m a BigInt
function exact(a) {
  VIEW.setFloat64(0, a);
  const hi = VIEW.getUint32(0), lo = VIEW.getUint32(4);
  const bits = (hi >>> 20) & 0x7ff;
  const m = (BigInt(hi & 0xfffff) << 32n) | BigInt(lo);
  return bits === 0 ? { m, e: -1074 } : { m: m | (1n << 52n), e: bits - 1075 };
}

// a * 10^k rounded to a whole number, a tie to the even one
function scaled(x, k) {
  let num = x.m, den = 1n;
  if (x.e >= 0) num <<= BigInt(x.e); else den <<= BigInt(-x.e);
  if (k >= 0) num *= TEN ** BigInt(k); else den *= TEN ** BigInt(-k);
  const q = num / den, r2 = (num % den) * 2n;
  return (r2 > den || (r2 === den && (q & 1n) === 1n)) ? q + 1n : q;
}

// the decimal exponent of a > 0: 10^X <= a < 10^(X+1)
function decade(x, a) {
  let X = Math.floor(Math.log10(a));
  const below = (k) => { // a < 10^k, exactly
    let num = x.m, den = 1n;
    if (x.e >= 0) num <<= BigInt(x.e); else den <<= BigInt(-x.e);
    return k >= 0 ? num < den * TEN ** BigInt(k)
                  : num * TEN ** BigInt(-k) < den;
  };
  while (below(X)) X -= 1;
  while (!below(X + 1)) X += 1;
  return X;
}

function fixedDigits(a, p) {
  const s = scaled(exact(a), p).toString().padStart(p + 1, '0');
  return p > 0 ? s.slice(0, s.length - p) + '.' + s.slice(s.length - p) : s;
}

function expDigits(a, p) {
  if (a === 0) return { mant: p > 0 ? '0.' + '0'.repeat(p) : '0', e: 0 };
  const x = exact(a);
  let e = decade(x, a);
  let n = scaled(x, p - e);
  if (n >= TEN ** BigInt(p + 1)) { e += 1; n = scaled(x, p - e); }
  const s = n.toString();
  return { mant: p > 0 ? s[0] + '.' + s.slice(1) : s, e };
}

function expText(e) {
  return (e < 0 ? '-' : '+') + String(Math.abs(e)).padStart(2, '0');
}

function stripZeros(s) {
  const at = s.indexOf('e');
  let mant = at < 0 ? s : s.slice(0, at);
  const tail = at < 0 ? '' : s.slice(at);
  if (mant.includes('.')) mant = mant.replace(/0+$/, '').replace(/\.$/, '');
  return mant + tail;
}

export function formatReal(v, conv, prec, flags) {
  const ch = String.fromCharCode(conv);
  const c = ch.toLowerCase();
  const upper = ch !== c;
  const plus = flags & 1, space = flags & 2, alt = flags & 4;
  const neg = (v < 0) || Object.is(v, -0);
  const a = Math.abs(v);
  let body;
  if (Number.isNaN(v)) body = 'nan';
  else if (!Number.isFinite(a)) body = 'inf';
  else {
    const p = prec < 0 ? 6 : prec;
    if (c === 'f') {
      body = fixedDigits(a, p) + (alt && p === 0 ? '.' : '');
    } else if (c === 'e' || c === 'a') {
      const { mant, e } = expDigits(a, p);
      body = mant + (alt && p === 0 ? '.' : '') + 'e' + expText(e);
    } else {
      const P = p === 0 ? 1 : p;
      const X = a === 0 ? 0 : expDigits(a, P - 1).e;
      if (P > X && X >= -4) body = fixedDigits(a, P - 1 - X);
      else {
        const { mant, e } = expDigits(a, P - 1);
        body = mant + 'e' + expText(e);
      }
      if (alt) { if (!body.includes('.')) body = body.replace(/(e|$)/, '.$1'); }
      else body = stripZeros(body);
    }
  }
  if (upper) body = body.toUpperCase();
  const sign = (neg && !Number.isNaN(v)) ? '-' : plus ? '+' : space ? ' ' : '';
  return sign + body;
}

export function readReal(str) {
  let i = 0;
  while (i < str.length && ' \t\n\v\f\r'.includes(str[i])) i++;
  let sign = 1;
  if (str[i] === '+' || str[i] === '-') { if (str[i] === '-') sign = -1; i++; }
  const rest = str.slice(i);
  let m;
  const read = (value, length, range) =>
    ({ value, consumed: i + length, range: range ? 1 : 0 });
  if ((m = /^(infinity|inf)/i.exec(rest))) {
    return read(sign * Infinity, m[0].length, false);
  }
  if ((m = /^nan(\([0-9A-Za-z_]*\))?/i.exec(rest))) {
    return read(NaN, m[0].length, false);
  }
  const HEX = /^0[xX]([0-9a-fA-F]*)(?:\.([0-9a-fA-F]*))?(?:[pP]([+-]?\d+))?/;
  if ((m = HEX.exec(rest)) && (m[1].length + (m[2] || '').length) > 0) {
    const frac = m[2] || '';
    const mant = Number(BigInt('0x' + (m[1] || '0') + frac));
    const e = (m[3] ? parseInt(m[3], 10) : 0) - 4 * frac.length;
    const value = mant * Math.pow(2, e);
    return read(sign * value, m[0].length, !Number.isFinite(value));
  }
  if ((m = /^(\d+\.?\d*|\.\d+)([eE][+-]?\d+)?/.exec(rest))) {
    const value = Number(m[0]);
    const range = (!Number.isFinite(value)) ||
                  (value === 0 && /[1-9]/.test(m[1]));
    return read(sign * value, m[0].length, range);
  }
  return { value: 0, consumed: 0, range: 0 };
}


/*==============================================================================
  2.  THE DEFAULTS
==============================================================================*/

// each stream written to the console a line at a time
function consoleWriter() {
  const pending = { 1: '', 2: '' };
  const decoders = { 1: new TextDecoder(), 2: new TextDecoder() };
  const say = (stream, line) =>
    (stream === 2 ? console.error : console.log)(line);
  const write = (stream, bytes) => {
    if (stream !== 1 && stream !== 2) return -1;
    const text = pending[stream] +
                 decoders[stream].decode(bytes, { stream: true });
    const lines = text.split('\n');
    pending[stream] = lines.pop();
    for (const line of lines) say(stream, line);
    return bytes.length;
  };
  write.flush = () => {
    for (const stream of [1, 2]) {
      const rest = pending[stream] + decoders[stream].decode();
      pending[stream] = '';
      if (rest !== '') say(stream, rest);
    }
  };
  return write;
}

function defaultClock(which) {
  if (which === 0) return BigInt(Date.now()) * 1000000n;
  if (which === 1 && typeof performance !== 'undefined') {
    return BigInt(Math.floor(performance.now() * 1e6));
  }
  return -1n;
}


/*==============================================================================
  3.  THE HOST
==============================================================================*/

export function createHost({ env = {}, files = null, write = null,
                             clock = defaultClock, abort = null } = {}) {
  const writer = write || consoleWriter();
  const held = files === null ? null : new Map(
    Object.entries(files).map(([name, data]) =>
      [name, typeof data === 'string' ? encoder.encode(data) : data]));

  const host = {
    instance: null,
    stopped: null,  // why the module stopped, once it says
    get memory() { return host.instance.exports.memory; },
    bytes() { return new Uint8Array(host.memory.buffer); },

    // a NUL-terminated string at _ptr, or _size bytes of one
    readString(ptr, size = -1) {
      const u8 = host.bytes();
      let end = ptr;
      if (size < 0) { while (u8[end] !== 0) end++; } else end = ptr + size;
      return decoder.decode(u8.subarray(ptr, end));
    },

    // at most size - 1 bytes and a NUL into the module; returns the whole
    // length
    copyOut(ptr, size, bytes) {
      if (size > 0) {
        const n = Math.min(bytes.length, size - 1);
        const u8 = host.bytes();
        u8.set(bytes.subarray(0, n), ptr);
        u8[ptr + n] = 0;
      }
      return bytes.length;
    },

    // the value of an environment variable as bytes, or null when unset or
    // when it holds a NUL
    envBytes(name) {
      if (!Object.prototype.hasOwnProperty.call(env, name)) return null;
      const bytes = encoder.encode(String(env[name]));
      return bytes.includes(0) ? null : bytes;
    },

    // a last line not ended by a newline, when the default writer holds one
    flush() { if (writer.flush) writer.flush(); },

    attach(instance) { host.instance = instance; return host; },
  };

  host.imports = {
    env: {
      d_host_write(stream, ptr, size) {
        ptr >>>= 0;
        const bytes = host.bytes().slice(ptr, ptr + (size >>> 0));
        const took = writer(stream, bytes);
        return took < 0 ? -1 : Math.min(took, bytes.length);
      },
      d_host_getenv(namePtr, ptr, size) {
        const bytes = host.envBytes(host.readString(namePtr >>> 0));
        return bytes === null ? -1 : host.copyOut(ptr >>> 0, size >>> 0, bytes);
      },
      d_host_read(namePtr, offset, ptr, size) {
        if (held === null) return NO_FILES;
        const data = held.get(host.readString(namePtr >>> 0));
        if (data === undefined) return -1;
        const from = Math.min(offset >>> 0, data.length);
        const until = Math.min(data.length, from + (size >>> 0));
        const part = data.subarray(from, until);
        host.bytes().set(part, ptr >>> 0);
        return part.length;
      },
      d_host_clock(which) {
        const ns = clock(which);
        return typeof ns === 'bigint' ? ns : -1n;
      },
      d_host_abort(ptr, size) {
        host.stopped = host.readString(ptr >>> 0, size >>> 0);
        host.flush();
        if (abort) abort(host.stopped);
        else console.error('the module stopped: ' + host.stopped);
      },

      // the old names, for modules built before the interface
      gt_host_format_real(value, conv, prec, flags, ptr, size) {
        const text = formatReal(value, conv, prec, flags);
        return host.copyOut(ptr >>> 0, size, encoder.encode(text));
      },
      gt_host_strtod(textPtr, consumedPtr, rangePtr) {
        // read at most what a number could need
        const u8 = host.bytes();
        textPtr >>>= 0;
        let end = textPtr;
        while (u8[end] !== 0 && end - textPtr < 4096) end++;
        const text = decoder.decode(u8.subarray(textPtr, end));
        const { value, consumed, range } = readReal(text);
        const view = new DataView(host.memory.buffer);
        view.setInt32(consumedPtr >>> 0, consumed, true);
        view.setInt32(rangePtr >>> 0, range, true);
        return value;
      },
      gt_host_getenv(namePtr, ptr, size) {
        const bytes = host.envBytes(host.readString(namePtr >>> 0));
        return bytes === null ? -1 : host.copyOut(ptr >>> 0, size, bytes);
      },
      gt_host_write(ptr, size) {
        ptr >>>= 0;
        writer(1, host.bytes().slice(ptr, ptr + size));
      },
    },
  };

  return host;
}
