gen_desc.py --selftest lays out these three languages - their language.def
files hold only what the layout reads: their tags and their dimensions - and
checks the result against the feature word made by hand for English, French
and Latin (byte 0 shared by all three; byte 1's low nibble French's and
Latin's; its high nibble French's elision or Latin's case).
