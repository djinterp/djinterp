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

// dj_layout_ops
//   struct: negative -- a function pointer whose type is a typedef's name
//   is no function's declaration.
struct dj_layout_ops
{
    size_t (*count)(void*  _self,
                    size_t _at);
};

// dj_layout_fn
//   function: negative -- a function-pointer type returning an enum hides
//   none.
typedef enum dj_layout_error (*dj_layout_fn)(void* _self);
