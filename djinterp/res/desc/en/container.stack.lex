# min_stack's English words (container/stack/min_stack_desc.c): what a stack
# is called and what can be done to one. The stack reads meanings, not these
# words; a word's sense, where it has one, is what it means there. Each verb's
# frame is what the stack's receiver takes with it (DS28 A): push an object
# onto the stack, "on", "to" and "into" read as "onto" (L59 B; DS112 A); pop
# one from or off it; clear, describe and show it, describe it to whoever
# asks; what it holds; call or name it something.
# Where the receiver asks back for what is left out ("push what?"), the frame
# lets it be left out (obj?). An element is an item here (DS88 A). "show me
# the top" says to whom first, as "+" lets (DS97 A); "show me what the stack
# holds" a question under it, which the session hands on (DS110 C).
@domain container.stack

noun stack
noun number
noun item
noun element sense=item
noun top
verb push frame="obj? onto>onto on>onto to>onto into>onto"
verb pop frame="obj? from>from off>off"
verb clear frame=obj?
verb describe frame="obj? to>to"
verb show participle=shown frame="obj? to>to+" frame="obj that"
verb hold past=held frame=obj
verb call frame="obj? as?"
verb name frame="obj? as?"
adj empty
# Other words for what the stack does (DS98 A): in the stack's domain each is
# the stack's own verb, its forms and frames as core gives them, so that the
# reading is the same and only the sense differs.
verb add sense=push frame="that? into>into onto>onto to>to in>into on>onto" frame="obj as? into>into onto>onto to>to in>into on>onto" refuses="until since for"
verb put sense=push past=put frame="obj across>across against>against along>along down>down into>into onto>onto over>over through>through to>to in>into on>onto" refuses="until since for"
verb place sense=push frame="obj across>across against>against along>along into>into onto>onto over>over in>into on>onto" refuses="until since for"
verb insert sense=push frame="obj into>into in>into" refuses="until since for"
verb remove sense=pop frame="obj from>from" refuses="until since for"
verb take sense=pop past=took participle=taken frame="obj as? across>across along>along down>down from>from into>into off>off onto>onto out>out over>over past>past through>through to>to toward>toward up>up in>into on>onto" refuses="until since for"
verb delete sense=pop frame="obj from>from" refuses="until since for"
verb empty sense=clear frame="obj? into>into onto>onto in>into on>onto" refuses="until since for"
# and more such words (DS112 A): list, print and display it, as show, to
# whom said first as "+" lets (DS109 C); reset it, as clear; drop the top,
# as pop
verb list sense=show frame="obj? as? to>to+" refuses="until since for"
verb print sense=show frame="obj? into>into onto>onto to>to+ in>into on>onto" refuses="until since for"
verb display sense=show frame="obj? as? to>to+" refuses="until since for"
verb reset sense=clear double past=reset frame="obj? to>to" refuses="until since for"
verb drop sense=pop frame="obj? down>down from>from off>off" refuses="until since for"
# undo, said alone too (DS118 A): what the last sentence did, undone; core's
# undo needs its object
verb undo past=undid participle=undone frame=obj? refuses="until since for"
