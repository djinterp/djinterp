# min_stack's English words (container/stack/min_stack_desc.c): what a stack
# is called and what can be done to one. The stack reads meanings, not these
# words; a word's sense, where it has one, is what it means there. Each verb's
# frame is what the stack's receiver takes with it (DS28 A): push an object
# onto the stack, "on" and "to" read as "onto" (L59 B); pop one from or off
# it; clear, describe and show it; what it holds; call or name it something.
# Where the receiver asks back for what is left out ("push what?"), the frame
# lets it be left out (obj?). An element is an item here (DS88 A).
@domain container.stack

noun stack
noun number
noun item
noun element sense=item
noun top
verb push frame="obj? onto>onto on>onto to>onto"
verb pop frame="obj? from>from off>off"
verb clear frame=obj?
verb describe frame=obj?
verb show participle=shown frame=obj?
verb hold past=held frame=obj
verb call frame="obj? as?"
verb name frame="obj? as?"
adj empty
