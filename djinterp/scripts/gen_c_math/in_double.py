"""gen_c_math.in_double - a kernel's text written in long double, in double
(S833).

One module of scripts/gen_c_math_float.py, which runs them all; see it. The
kernels are written once, in long double, whose format they ask of <float.h>
alone. Float's and double's functions take them in double, wherever the target
evaluates double in double: in_double makes that text of the one there is, its
columns kept; and by_kernel makes a family's text name either, by
D_INTERNAL_MATH_WORK (exact_arithmetic.h)."""

import re

# what stays long double's in a text in double: the functions in 256 bits,
# which take their arguments as long doubles, exactly, but for the one that
# gives such a number as a pair; and the two tables of
# digits, each a whole number that double has too
KEPT = re.compile(r"_big_(?!(?:to_)?pair_)|_(?:two_over_pi|ln2_turns)_digit_ldbl\b")

# a number with long double's suffix
LITERAL = re.compile(r"(?<![\w.])((?:\d+\.\d*|\.\d+|\d+)(?:[eE][+-]?\d+)?)L\b")


def _names(m):
    """a name's family in double, but where it stays long double's"""
    name = m.group(0)
    return name if KEPT.search(name) else (name[:-5] + "_dbl")


# each replacement in a kernel, the first to fit a place taken there: a type,
# a name's family, the format's limits and a literal's suffix
RULES = (
    (re.compile(r"\blong doubles\b"), "doubles"),
    (re.compile(r"\blong double\b"), "double"),
    (re.compile(r"\b\w+_ldbl\b"), _names),
    (re.compile(r"\bD_MATH_LDBL_"), "D_MATH_DBL_"),
    (re.compile(r"\b(D_INTERNAL_\w+)_LDBL\b"), r"\1_DBL"),
    (re.compile(r"\bLDBL_"), "DBL_"),
    (LITERAL, r"\1"),
)


def _line(line, rules):
    """the line by rules, and its columns: new[i] is where the character at
    column i went"""
    spans = []                       # (from, to, the text put there)
    said = line.find("//")
    if (said >= 0) and (rules is BY_KERNEL):
        # a comment's words, of the type and not its name
        for rx, what in IN_WORDS:
            for m in rx.finditer(line, said):
                spans.append((m.start(), m.end(), what))
    for rx, what in rules:
        for m in rx.finditer(line):
            if any((m.start() < b) and (a < m.end()) for a, b, _ in spans):
                continue
            text = what(m) if callable(what) else m.expand(what)
            if text != m.group(0):
                spans.append((m.start(), m.end(), text))
    spans.sort()
    out, new, at = [], [], 0
    length = 0
    for a, b, text in spans:
        out.append(line[at:a])
        new += range(length, length + (a - at))
        length += a - at
        # a name's last characters go, so that its first keep their place
        new += [length + min(i, len(text)) for i in range(b - a)]
        out.append(text)
        length += len(text)
        at = b
    out.append(line[at:])
    new += range(length, length + (len(line) - at) + 1)
    return "".join(out), new


# a declaration: its indentation, its type, the spaces and what it declares
DECLARED = re.compile(
    r"^( +)((?:(?:const|static|volatile|unsigned|struct) )*"
    r"(?:long double|double|float|int|bool|char|long|unsigned|size_t|dj_\w+|"
    r"D_INTERNAL_MATH_WORK\(\w+\))\*?)"
    r"( +)(\*?[A-Za-z_]\w*.*)$")


def _respaced(made, lines):
    """made, with the names of declarations that stood in one column in one
    column again: those of a paragraph, its longest type first"""
    start = 0
    for end in range(len(lines) + 1):
        if (end < len(lines)) and lines[end].strip():
            continue
        columns = {}
        for i in range(start, end):
            m = DECLARED.match(lines[i])
            if m:
                columns.setdefault((m.group(1), m.start(4)), []).append(i)
        for rows in columns.values():
            if len(rows) < 2 and len(DECLARED.match(lines[rows[0]])
                                     .group(3)) == 1:
                continue
            types = [DECLARED.match(made[i][0]) for i in rows]
            wide = max(m.end(2) for m in types) + 1
            for i, m in zip(rows, types):
                new, went = made[i]
                by = wide - m.start(4)
                at = m.start(4)
                made[i] = (new[:m.end(2)] + " " * (wide - m.end(2)) +
                           new[at:],
                           [c if c < at else c + by for c in went])
        start = end + 1
    return made


def _kernels(m):
    """a kernel's name, or a kernel's struct's, as D_INTERNAL_MATH_WORK
    gives it, but where it stays long double's"""
    name = m.group(0)
    return name if KEPT.search(name) else (
        "D_INTERNAL_MATH_WORK(%s)" % name[:-5])


# each replacement in float's or double's own text: the type its kernels
# compute in, their names, that type's limits and a literal's suffix
BY_KERNEL = (
    (re.compile(r"\blong double\b"), "dj_internal_math_work"),
    (re.compile(r"\b\w+_ldbl\b"), _kernels),
    (re.compile(r"\bLDBL_"), "D_INTERNAL_MATH_WORK_"),
    (LITERAL, r"\1"),
)


# the same in a comment's words
IN_WORDS = (
    (re.compile(r"(?<!whatever )(?<!whatever the target's )\b(?:a )?"
                r"long double\b"), "the working type"),
    (re.compile(r"\blong doubles\b"), "the working type's numbers"),
    (re.compile(r"\bLDBL_"), "D_INTERNAL_MATH_WORK_"),
)


def _made(text, rules):
    """text by rules: each line, and the lines under it that are aligned with
    what moved"""
    lines = text.split("\n")
    made = _respaced([_line(l, rules) for l in lines], lines)
    out = []
    for i, (new, _) in enumerate(made):
        old = lines[i]
        lead = len(old) - len(old.lstrip(" "))
        if (lead == 0) or not old.strip():
            out.append(new.rstrip())
            continue
        # the nearest line above that has text before this column, with no
        # empty line between: this one stands under a character of it
        j = i - 1
        while (j >= 0) and lines[j].strip():
            above = lines[j]
            at = len(above) - len(above.lstrip(" "))
            if (at < lead) and (len(above) > lead):
                lead = made[j][1][lead] + (
                    len(out[j]) - len(out[j].lstrip(" ")) - at)
                break
            if at < lead:
                break
            j -= 1
        out.append(" " * lead + new.lstrip(" "))
    return "\n".join(out)


# a declaration with its value: its indentation, type, name and value
VALUED = re.compile(
    r"^( +)((?:(?:const|static|volatile|unsigned|struct|enum) )*"
    r"(?:long double|double|float|int|bool|char|long|unsigned|size_t|dj_\w+|"
    r"@T@|D_INTERNAL_MATH_WORK\(\w+\))\*?)"
    r"( +)(\*?[A-Za-z_]\w*(?:\[[^\]]*\])*)( *)=(?: (.*))?$")


def _runs(lines):
    """each run of declarations with values, one after another at one
    indentation: (the lines each takes, its match)"""
    run, i = [], 0
    while i < len(lines):
        m = VALUED.match(lines[i])
        if not m:
            if run:
                yield run
            run, i = [], i + 1
            continue
        if run and (run[-1][2].group(1) != m.group(1)):
            yield run
            run = []
        end = i + 1
        while (end < len(lines)) and not lines[end - 1].rstrip().endswith(";"):
            end += 1
        run.append((i, end, m))
        i = end
    if run:
        yield run


def _in_columns(text):
    """text, each run of declarations with one of them padded in columns
    again: names under names and values under values, where that keeps every
    line within 80"""
    lines = text.split("\n")
    for run in list(_runs(lines)):
        if (len(run) < 2) or not any(
                (len(m.group(3)) > 1) or (len(m.group(5)) > 1)
                for _, _, m in run):
            continue
        names = max(m.end(2) for _, _, m in run) + 1
        signs = names + max(len(m.group(4)) for _, _, m in run) + 1
        new = {}
        for i, end, m in run:
            value = m.group(6) or ""
            at = (len(lines[i]) - len(value)) if value else 81
            by = (signs + 2) - at
            new[i] = (((m.group(1) + m.group(2)).ljust(names) +
                       m.group(4)).ljust(signs) + "= " + value).rstrip()
            for j in range(i + 1, end):
                lead = len(lines[j]) - len(lines[j].lstrip(" "))
                # what stood under the value moves with it
                new[j] = (" " * (lead + by) + lines[j].lstrip(" ")
                          if lead >= at else lines[j])
        if all(len(l) <= 80 for l in new.values()):
            for i, l in new.items():
                lines[i] = l
    return "\n".join(lines)


def in_double(text):
    """the text of a kernel, or of several, in double"""
    # a comment's "long double" that its lines part
    text = re.sub(r"(?m) long\n( *// )(?=doubles?\b)", r"\n\1", text)
    return _in_columns(_made(text, RULES))


def by_kernel(text):
    """float's or double's own text, its kernels those of the type that the
    target evaluates double in"""
    return _in_columns(_made(text, BY_KERNEL))


# what calls nothing of a kernel in double: a target that evaluates double
# wider, whose working type is long double
NARROW = "#if !D_MATH_DBL_EVAL_WIDE"


def where_narrow(text):
    """a text in double, left out where the target evaluates double wider and
    calls none of it: each of its sections after what its heading says, or, of
    a text without headings, all of it"""
    head = re.compile(r"(?m)^// \d+\.\d+    \S.*\n//-+\n(?://.*\n)*")
    found = list(head.finditer(text))
    if not found:
        return "\n%s\n\n%s\n\n#endif  // !D_MATH_DBL_EVAL_WIDE\n" % (
            NARROW, text.strip("\n"))
    out = [text[:found[0].start()]]
    for m, end in zip(found, [n.start() for n in found[1:]] + [len(text)]):
        out += [m.group(0), "\n", NARROW, "\n\n",
                text[m.end():end].strip("\n"),
                "\n\n#endif  // !D_MATH_DBL_EVAL_WIDE\n"]
        if end < len(text):
            out.append("\n\n")
    return "".join(out)


def in_sections(text, numbers):
    """kernels of a header's section 1 in double, each of its parts, 1.n,
    as 1.numbers[n]: their headings, and what their comments say of one
    another"""
    def moved(m):
        return m.group(1) + "1.%d" % numbers.get(int(m.group(2)),
                                                 int(m.group(2)))
    text = re.sub(r"(?m)^(// )1\.(\d+)(    \S.*)$",
                  lambda m: moved(m) + m.group(3) + ", in double",
                  in_double(text))
    return re.sub(r"\b(sections? |1\.\d+ (?:to|and|or) )1\.(\d+)", moved, text)


def kernels_in_double(kernels, count):
    """a header's section 1 after its introduction, its count parts, in
    double, numbered after them"""
    return "\n\n" + where_narrow(in_sections(
        kernels[kernels.index("// 1.1    "):].lstrip(),
        {n: n + count for n in range(1, count + 1)}))


def helpers_by_kernel(text, section):
    """a family's text, its first part, section.1's helpers, by the working
    type's kernels, and the rest as it is"""
    at = text.index("// %s.1    " % section)
    end = text.index("// %s.2    " % section)
    return text[:at] + by_kernel(text[at:end]) + text[end:]


def wide_by_kernel(template):
    """a template's blocks for where its family is evaluated wider, in the
    working type (common.py's marks)"""
    return re.sub(r"(?ms)^(#if @WIDE@\n)(.*?)(?=^#(?:else|endif)  // @WIDE@$)",
                  r"\1@WORK{@\n\2@}WORK@\n", template)
