# The C sheet's English words (tools/dawk/dss_desc.c) that English's own lexicon
# has not: what C's things are called, and a sheet's. A word it has means here
# what it means anywhere, function, parameter, header and line among them. What
# each is in the tree a sheet matches is in res/sheets/c_style.words.
@domain dawk.c-style

# what C has
noun macro
noun struct
noun union
noun enum
noun typedef
noun declaration
noun conditional
noun if-statement
noun return
noun brace
noun chain
noun label
noun include
noun define
noun ifdef
noun ifndef
noun endif
noun assertion
noun extern
adj C
adj void
adj function-like
adj file-local
adj reserved
verb nest frame="obj? in>in"

# what djinterp's files have
noun framework
noun alias
noun stand-in
noun dispatch
noun contract
noun stranger
noun delimiter
noun "table of contents" plural="tables of contents"
noun numeral
adj roman
adj fourth
adj corresponding
adj guarded
adj grouped
adj misnamed
adj excused

# whose they are, and a function by its name
name djinterp
name re_std
name main
