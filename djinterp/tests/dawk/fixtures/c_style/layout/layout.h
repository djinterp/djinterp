/* layout.h: Function Declarations -- parameter layout */

// d_one_per_line
//   negative: each parameter on its own line, after the line the ( ends.
int
d_one_per_line(
    int _a,
    int _b
);

// d_none
//   negative: no parameters, (void) on the name's line.
int
d_none(void);

// d_aligned
//   positive: the first parameter on the ('s line.
int d_aligned(int _a,
              int _b);

// d_misaligned
//   positive twice: as above, and the second not under the first.
int d_misaligned(int _a,
                   int _b);
