/* params.hpp: parameter layout, read as C++ */

struct d_layout
{
    d_layout(int _a, int _b)
    {}

    int sum(int _a,
            int _b);
    int below(
        int _a,
        int _b
    );
    int crooked(int _a,
                  int _b);
    void clear();

private:
    D_DELETED_FN(d_layout(const d_layout&))
    D_DELETED_FN(d_layout& operator=(const d_layout&))

    int twice(
        int _a
    ) const
    {
        return _a + _a;
    }
};
