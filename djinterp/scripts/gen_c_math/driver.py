"""gen_c_math.driver - the outputs and the script's main (S439).

One module of scripts/gen_c_math_float.py, which runs them all; see it."""

from .common import (CORE, ROOT, align_params, final_names, no_contract, os)
from .fold import (fold_text)
from .one_name import (one_name)
from .float_order import (float_order, interval_float)
from .elementary import (elementary)
from .exponential import (exponential)
from .circular import (circular, reduction_options)
from .big_float import (big_float)
from .big_functions import (big_functions)
from .exact_sum import (exact_sum)
from .stumpff import (stumpff)
from .tangent import (tangent)
from .hyperbolic import (hyperbolic)
from .power import (power)
from .remainder import (remainder)
from .nearest_integer import (nearest_integer)
from .scalar import (scalar)
from .vector import (vector)
from .matrix import (matrix)
from .quaternion import (quaternion)
from .coord import (coord)
from .isect import (isect)
from .plane import (plane)
from .decomp import (decomp)
from .complex import (complex_number)
from .complex_matrix import (complex_matrix)
from .dd import (dd)
from .self_test import (self_test)
from .split import (SPLITS, split_header)
from .layout import (UMBRELLAS, includes, path_of, umbrella)
from .common import (banner)
import importlib.util

# the guides' empty lines (decision 101), by CI's own rule: every header is
# written as scripts/ci/blank_lines.py would leave it, so that script and
# --check agree
_SPEC = importlib.util.spec_from_file_location(
    "blank_lines", os.path.join(ROOT, "scripts", "ci", "blank_lines.py"))
blank_lines = importlib.util.module_from_spec(_SPEC)
_SPEC.loader.exec_module(blank_lines)
# the guides' boolean operators (ruled 2026.12.15), by CI's own rule too:
# every header is written as scripts/ci/bool_operators.py would leave it
_SPEC = importlib.util.spec_from_file_location(
    "bool_operators", os.path.join(ROOT, "scripts", "ci",
                                   "bool_operators.py"))
bool_operators = importlib.util.module_from_spec(_SPEC)
_SPEC.loader.exec_module(bool_operators)

# the umbrellas' date (decision 169), and that of one revised since
UMBRELLA_DATE = "2026.12.05"
UMBRELLA_REVISED = {"precision.h": "2026.12.31"}


OUTPUTS = {
    "dd.h": dd,
    "self_test.h": self_test,
    "float_order.h": float_order,
    "interval_float.h": interval_float,
    "elementary.h": elementary,
    "exponential.h": exponential,
    "big_float.h": big_float,
    "big_functions.h": big_functions,
    "exact_sum.h": exact_sum,
    "circular.h": circular,
    "reduction_options.h": reduction_options,
    "stumpff.h": stumpff,
    "tangent.h": tangent,
    "hyperbolic.h": hyperbolic,
    "power.h": power,
    "remainder.h": remainder,
    "nearest_integer.h": nearest_integer,
    "scalar.h": scalar,
    "vector.h": vector,
    "matrix.h": matrix,
    "quaternion.h": quaternion,
    "coord.h": coord,
    "isect.h": isect,
    "plane.h": plane,
    "decomp.h": decomp,
    "complex_number.h": complex_number,
    "complex_matrix.h": complex_matrix,
}


# headers with no arithmetic, which take no no-fusing pragma: an options
# file, which declares a struct alone (2026.12.20's rule)
NO_ARITHMETIC = {"reduction_options.h"}


def outputs():
    """{file: text}: every header the script writes, the largest in parts."""
    # every name in its final form in text built outside instantiate too
    # (S534); then each function one name (S536), across the headers, since
    # the templates' two bodies of a function may be in two; then the
    # parameter lists aligned, each header split where it is one of the
    # largest, and every line folded within 80 columns (S543, S552)
    texts = one_name({name: (final_names(make()) if name in NO_ARITHMETIC
                             else no_contract(final_names(make())))
                      for name, make in OUTPUTS.items()})
    files = {}
    for name in OUTPUTS:
        text = align_params(texts[name])
        if name in SPLITS:
            files.update(split_header(name, text, SPLITS[name]))
        else:
            files[name] = text
    # each include as a path from the header's own folder (decisions 163,
    # 165); then the umbrellas
    files = dict((name, includes(name, text)) for name, text in files.items())
    for name in UMBRELLAS:
        files[name] = umbrella(
            name, lambda n, lines, sections: banner(
                n, lines, created_on=UMBRELLA_DATE,
                revised_on=UMBRELLA_REVISED.get(n, UMBRELLA_DATE),
                sections=sections))
    return dict((name, blank_lines.fix(
                    bool_operators.align(fold_text(text))[0])[0])
                for name, text in files.items())


def main(argv):
    check = "--check" in argv
    status = 0
    for name, text in outputs().items():
        rel = path_of(name)
        path = os.path.join(ROOT, rel)
        if check:
            try:
                with open(path) as f:
                    current = f.read()
            except FileNotFoundError:
                current = None
            if current != text:
                print("differs: " + rel)
                status = 1
        else:
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "w") as f:
                f.write(text)
            print("wrote " + rel)
    return status
