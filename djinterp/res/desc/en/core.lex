# desc's core English lexicon: the words every module reads with. Its
# closed classes are whole - every determiner, pronoun, preposition,
# conjunction, auxiliary and modal the core grammar reads - and its open
# classes are a core to start from: the words every language has a word for
# (the universal core, after the semantic primes of Wierzbicka and Goddard's
# Natural Semantic Metalanguage), the common words most sentences need (the
# common core), and the words djinterp's own modules talk about (djinterp).
# A module's own words are in its own lexicon, which hides a core word with
# its lemma and category. One entry a line:
#     category lemma [flags] [key=value]...
# (desc_lexicon.h has the categories, the flags and the keys.) A form the
# rules give is not listed; one they do not give is (hold past=held). A gloss
# is the one meaning the word has here: a word with two meanings in English
# has the one its gloss says. A verb's line - its frames, the phrases it
# refuses and its gloss - is the one its row of the review Sheet settled, in
# the word form's batch run, once the row was checked (DS28 A, DS46 B,
# DS71 B). A "+" after a phrase's role, "to>to+", lets what it marks be said
# first, as an object, "give me the box" (DS97 A): on give, tell, show, send,
# bring, offer, pass, teach and throw, for DS97's sweep to check, and on pay,
# read and write (DS109 C). A pronoun said so is written so. "for>for+" lets
# a receiver said first be the one a thing is for, "get me a number", (for
# (pronoun I)) (DS117 A): on get, find, make, build, fetch, pick, choose,
# save and keep, and get, added with it.
# These marks are made by hand, and --replace keeps them (DS116 B).
# A frame "obj to" with to=bare is an object and an infinitive said bare
# after it, "make it stop" (DS207 A): on make, let, help, see, hear and
# watch; "obj comp" an object and an adjective after it, "keep the stack
# empty": on keep, make, leave and find. The word form asks both; a row of
# the review Sheet, answered before it did, leaves a verb those it has.

@domain core

# ==== closed classes ==========================================================

# ---- determiners: the grammar's DET and DETS read them as words; here, so
# that each is known and never a new noun
det a function
det an function
det the function
det this function
det that function
det these function
det those function
det every function
det each function
det all function
det some function
det any function
det no function
det many function
det much function
det few function
det several function
det both function
det either function
det neither function
det another function
det my function
det your function
det his function
det its function
det our function
det their function
det enough function

# ---- pronouns: each its person and number, and its object's form (I, me).
# "you" is plural in agreement, one or many ("you are")
pronoun I 1.sg acc=me function
pronoun you 2.pl acc=you function
pronoun he 3.sg acc=him function
pronoun she 3.sg acc=her function
pronoun it 3.sg acc=it function
pronoun we 1.pl acc=us function
pronoun they 3.pl acc=them function
pronoun this 3.sg acc=this function
pronoun that 3.sg acc=that function
pronoun these 3.pl acc=these function
pronoun those 3.pl acc=those function
pronoun something 3.sg acc=something function
pronoun nothing 3.sg acc=nothing function
pronoun everything 3.sg acc=everything function
pronoun anything 3.sg acc=anything function
pronoun someone 3.sg acc=someone function
pronoun "no one" 3.sg acc="no one" function
pronoun nobody 3.sg acc=nobody function
pronoun everyone 3.sg acc=everyone function
pronoun anyone 3.sg acc=anyone function

# ---- question words
wh what function
wh which function
wh who function
wh where function
wh whose function
wh when function
wh why function
wh how function

# ---- prepositions. "of" is not one here but a particle: no verb takes it,
# so a phrase with it always goes with its noun ("the top of the stack")
prep about function
prep above function
prep across function
prep after function
prep against function
prep along function
prep among function
prep around function
prep as function
prep at function
prep before function
prep behind function
prep below function
prep beside function
prep between function
prep beyond function
prep by function
prep down function
prep during function
prep except function
prep for function
prep from function
prep in function
prep inside function
prep into function
prep like function
prep near function
prep off function
prep on function
prep onto function
prep out function
prep outside function
prep over function
prep past function
prep since function
prep through function
prep to function
prep toward function
prep under function
prep until function
prep up function
prep with function
prep within function
prep without function

# ---- conjunctions: those that join words or clauses, and those that put a
# clause under another (if, because)
conj and function
conj or function
conj but function
conj nor function
conj either function
conj if function
conj unless function
conj when function
conj while function
conj because function
conj although function
conj until function
conj before function
conj after function
conj since function
conj then function
conj than function
conj whether function

# ---- particles: words the grammar reads by themselves; "of" (above), how
# often a thing is done (always), how much (very; most, less, least and
# fewer, as "more" below, in a comparison: DS62 and DS63), and "cannot",
# which is can and not
particle not function
particle of function
particle there function
particle yes function
particle cannot function
particle very function
particle always function
particle never function
particle let function
particle right function
particle well function
particle often function
particle sometimes function
particle usually function
particle rarely function
particle ever function
particle got function
particle only function
particle thank function
particle thanks function
particle hello function
particle hi function
particle goodbye function
particle farewell function
particle okay function
particle ok function
particle alright function
particle non function
particle nonempty function
particle none function
particle most function
particle less function
particle least function
particle fewer function

# ---- the words of a sum (desc_calc.c): each names in its sense the operator
# it says, and the first for an operator is the one the writer says. One that
# stands between two numbers (2 plus 3); "minus" before a number is its sign,
# and before anything else says it negative; "the sum of" and its kind say
# their numbers as a list, the last after "and" (the sum of 3, 4 and 5), and
# "the negative of" its one; "the quantity" opens a group a comma closes (the
# quantity 2 plus 3, to the power of 2). The marks of written math read as
# their words (2 + 3). Which operator binds first is desc's, the same in
# every language
op plus sense=+ function
op minus sense=- function
op times sense=* function
op "multiplied by" sense=* function
op "divided by" sense=/ function
op modulo sense=% function
op "to the power of" sense=^ function
op "raised to the power of" sense=^ function
op negative sense=neg function
op "the sum of" sense=sum function
op "the difference between" sense=difference function
op "the product of" sense=product function
op "the quotient of" sense=quotient function
op "the negative of" sense=negation function
op "the quantity" sense=quantity function
op and sense=and function
op + sense=+ function
op - sense=- function
op * sense=* function
op / sense=/ function
op ^ sense=^ function

# ---- auxiliaries: be, do, have, each its own forms ("I am", "you are",
# "they were"), which the features a slot wants choose among
aux be s=is past=was participle=been ing=being am=am are=are were=were function
aux do s=does past=did participle=done ing=doing function
aux have s=has past=had participle=had ing=having function

# ---- modals: each its own lemma, "could" as well as "can"
modal can function
modal could function
modal may function
modal might function
modal must function
modal shall function
modal should function
modal would function
# "will" before a verb is the future, (tense future), not a modal (L26 B):
# the grammar reads it as itself
particle will function

# ---- fillers: words a sentence can lose and mean the same
filler please
filler just
filler kindly

# ==== the universal core ======================================================
# The words every language has one for, as English says them: the semantic
# primes of Natural Semantic Metalanguage (Wierzbicka, Goddard), the smallest
# vocabulary every other meaning can be said in. I, you, someone, something,
# this, other, one, two, some, all, much, many, few, not, can, because, if,
# like and as are among them, and above with their classes; these are the
# rest.

noun person plural=people gloss="someone; a man, a woman or a child"
noun body gloss="the whole form of a person or thing"
noun thing gloss="anything that can be named or talked about"
noun kind gloss="a group of things that are the same in some way"
noun part gloss="one of the pieces a whole is made of"
noun word gloss="a unit of language with a meaning"
noun time gloss="when something happens; how long it takes"
noun moment gloss="a very short time"
noun place gloss="where something is"
noun side gloss="a part at an edge of something, as its front or its back"
noun way gloss="how something is done"
adj good comparative=better superlative=best gloss="as it should be; of a high standard"
adj bad comparative=worse superlative=worst gloss="not as it should be; of a low standard"
adj big gloss="of more than usual size"
adj small gloss="of less than usual size"
adj true ungraded gloss="as things are"
adj same ungraded gloss="not different; one and not two"
# "other" is an adjective, before any other (DS152 A): "the other stack",
# "other stacks", (adj other)
adj other ungraded gloss="not this one but another; the rest"
adj own ungraded gloss="no one else's"
adj long gloss="of much length or time"
adj short gloss="not long; of small length or time"
adj far comparative=farther superlative=farthest gloss="at a great distance"
adj near gloss="at a small distance"
verb think past=thought frame="that? about>about like>like" gloss="have in mind; believe"
verb know past=knew participle=known frame="that? from>from" frame="to? from>from" frame="obj as? from>from" refuses="in on near inside outside behind beside under above below between among around within with without by" gloss="have in mind as true"
verb want frame="obj to? from>from" frame="obj? to from>from" refuses="within by" gloss="wish to have or to do"
verb feel past=felt frame="obj? against>against through>through" frame="that? against>against through>through" gloss="sense; have a feeling of"
verb see past=saw participle=seen frame="that? from>from" frame="obj as? from>from" frame="obj to" to=bare gloss="sense light and color from things; notice"
verb hear past=heard frame="obj? from>from" frame="that? from>from" frame="obj to" to=bare gloss="sense sound; listen to"
verb say past=said frame="obj about>about to>to" frame="that about>about to>to" frame="to about>about to>to" refuses="until since for" gloss="tell in words"
verb do s=does past=did participle=done ing=doing frame="obj about>about to>to" gloss="carry out an action"
verb happen frame="to? to>to" refuses="until since for" gloss="take place"
verb move frame="obj? across>across along>along beyond>beyond down>down from>from into>into off>off onto>onto out>out over>over past>past through>through to>to toward>toward up>up in>into on>onto" gloss="go, or make go, from one place to another"
verb live frame="beyond>beyond like>like off>off through>through" refuses=within gloss="have life; have a place to stay"
verb die frame=from>from refuses="until since for" gloss="stop living"
verb touch frame="obj against>against to>to" refuses=since gloss="be on or against something, with nothing between"
verb have s=has past=had frame=obj frame=to refuses="within by" gloss="own, hold or contain"
adv now gloss="at this time"
adv here gloss="in or to this place"
particle maybe function
particle more function

# ==== the common core =========================================================
# The words most sentences about anything need: things, doings and qualities
# general enough to come up in any module's talk.

# ---- things
noun action gloss="something done"
noun amount gloss="how much there is"
noun answer gloss="what is said or written back to a question or a message"
noun area gloss="a part of a space or a subject"
noun attempt gloss="a try at doing something"
noun base gloss="what something rests or is built on"
noun beginning gloss="the first part; where something starts"
noun blood mass gloss="what runs through a living body"
noun bottom gloss="the lowest part"
noun box gloss="a container with sides"
noun case gloss="an example of something"
noun cause gloss="what makes something happen"
noun center gloss="the middle point or part"
noun chance gloss="something that may happen; a good time to do something"
noun change gloss="a difference made"
noun child plural=children gloss="a person in the early years of life; a node below another"
noun choice gloss="what is chosen; a chance to choose"
noun color gloss="red, green, blue and the like"
noun condition gloss="what must be true; a state"
noun control gloss="the power to direct"
noun copy gloss="a thing made the same as another"
noun cost gloss="what one must give or spend to have or do something"
noun day gloss="twenty-four hours; the time of light between two nights"
noun decision gloss="a choice made"
noun depth gloss="how deep something is; how many layers"
noun detail gloss="a small part or fact"
noun difference gloss="how things are not the same"
noun direction gloss="the way something goes or points"
noun distance gloss="how far one place is from another"
noun edge gloss="where something ends"
noun effect gloss="what a cause makes happen"
noun end gloss="the last part; where something stops"
noun example gloss="one thing that shows what other things of its kind are like"
noun fact gloss="something that is true"
noun feeling gloss="what is felt"
noun form gloss="the shape or kind of something"
noun friend gloss="a person one likes and feels safe with"
noun front gloss="the side that comes first, not the back"
noun goal gloss="what one wants to reach"
noun group gloss="things or people together"
noun half plural=halves gloss="one of two equal parts"
noun hand gloss="the part of the body one holds things with"
noun height gloss="how tall or high something is"
noun help mass gloss="what makes something easier"
noun history gloss="what happened before"
noun hour gloss="sixty minutes"
noun idea gloss="a thought; a plan in the mind"
noun information mass gloss="facts told or learned"
noun issue gloss="a problem to handle"
noun job gloss="a piece of work"
noun knowledge mass gloss="what is known"
noun level gloss="how high something is; a step of something that goes up"
noun life plural=lives gloss="the state of living"
noun light gloss="what makes things seen"
noun limit gloss="an amount or a point that may not be passed"
noun list gloss="things one after another"
noun man plural=men gloss="a grown person, one spoken of as he"
noun meaning gloss="what something says or stands for"
noun measure gloss="an amount found by measuring"
noun middle gloss="the part between the ends"
noun mind gloss="what thinks, knows and feels"
noun minute gloss="one of the sixty parts of an hour"
noun mistake gloss="something done wrong"
noun month gloss="one of twelve parts of a year"
noun name gloss="the word one uses for someone or something"
noun need gloss="something wanted and necessary"
noun night gloss="the time of a day when there is no light"
noun note gloss="a short piece of writing"
noun number gloss="a count or a measure; a value like 5"
noun object gloss="a thing; a value with its own data"
noun one gloss="a thing of a kind just named"
noun order gloss="the way things follow each other"
noun owner gloss="who or what owns something"
noun page gloss="one side of what a document is printed on; a screen of text"
noun pair gloss="two things together"
noun path gloss="a way from one place to another"
noun pattern gloss="a form that repeats or is matched"
noun period gloss="a length of time"
noun picture gloss="an image"
noun piece gloss="a part of something"
noun plan gloss="what one means to do and how"
noun point gloss="a place or moment; an idea"
noun position gloss="where something is"
noun power mass gloss="being able to do or make things happen"
noun problem gloss="something wrong that one must handle"
noun purpose gloss="why something is done"
noun question gloss="what is asked"
noun rate gloss="how fast or how often"
noun reason gloss="why something is as it is; a cause"
noun relation gloss="how things are connected"
noun report gloss="what one says or writes to tell what happened"
noun rest gloss="what is left"
noun result gloss="what comes of something"
noun role gloss="the part something has, or the work it does"
noun room gloss="space; a part of a building"
noun rule gloss="what says what must or may be done"
noun safety mass gloss="being safe"
noun sense gloss="a meaning; a way of feeling"
noun shape gloss="the form something has at its edges"
noun sign gloss="something that shows another thing"
noun size gloss="how big something is"
noun situation gloss="how things are at a time"
noun sky gloss="the space above the world, as one sees it from below"
noun sound gloss="what is heard"
noun space mass gloss="room to put things in"
noun start gloss="the beginning"
noun step gloss="one action of several"
noun subject gloss="what something is about"
noun success gloss="a goal reached"
noun team gloss="a group working together"
noun thought gloss="something thought"
noun total gloss="the whole amount"
noun truth gloss="what is true"
noun turn gloss="a time to do something, one person after another"
noun use gloss="using something; a purpose"
noun view gloss="what is seen; a way of seeing"
noun week gloss="seven days"
noun whole gloss="all of something"
noun woman plural=women gloss="a grown person, one spoken of as she"
noun work mass gloss="what is done to make or reach something"
noun world gloss="everything there is"
noun year gloss="twelve months"

# ---- doings
verb absorb frame="obj from>from into>into through>through in>into" gloss="take in and keep as a part"
verb accept frame="obj as? from>from" frame="that from>from" refuses="until since for" gloss="take what is offered; agree to"
verb add frame="that? into>into onto>onto to>to in>into on>onto" frame="obj as? into>into onto>onto to>to in>into on>onto" refuses="until since for" gloss="put with other things; join to"
verb agree frame="that? about>about to>to" frame="to? about>about to>to" refuses="until since for" gloss="think the same way; say yes"
verb allow frame="obj to? into>into through>through in>into" frame="that into>into through>through in>into" gloss="say yes to; make possible"
verb answer frame=obj? frame=that? refuses="until since for" gloss="say or write something back"
verb appear frame="to? from>from to>to" frame="as? from>from to>to" refuses="until since for" gloss="come into view"
verb arrange frame="obj along>along into>into" frame="that along>along into>into" frame="to along>along into>into" refuses="until since for" gloss="put in order or in place"
verb apply frame="obj? onto>onto to>to on>onto" refuses="until since for" gloss="put to use; put on"
verb ask frame="that? about>about" frame="obj? to? about>about" refuses="until since for" gloss="put a question; request"
verb assume frame=obj frame=that gloss="take as true without knowing that it is"
verb become past=became participle=become frame=obj refuses="until since for" gloss="come to be"
verb begin double past=began participle=begun frame=obj? frame=to? frame=ing refuses="until since for" gloss=start
verb believe frame="obj? about>about" frame="that? about>about" refuses="in on near inside outside behind beside under above below between among around within with without by" gloss="take as true"
verb break past=broke participle=broken frame="obj? into>into off>off in>into" refuses="until since for" gloss="make stop working; make into pieces"
verb bring past=brought frame="obj across>across along>along down>down from>from into>into onto>onto out>out over>over past>past through>through to>to+ toward>toward up>up in>into on>onto" refuses="until since for" gloss="carry to here"
verb build past=built frame="obj? for>for+ from>from into>into in>into" gloss="make by putting parts together"
verb carry frame="obj across>across along>along down>down from>from into>into onto>onto out>out over>over past>past through>through to>to toward>toward up>up in>into on>onto" gloss="hold while moving"
verb cause frame="obj to?" refuses="until since for" gloss="make happen"
verb change frame="obj? from>from into>into to>to" refuses="until since for" gloss="make or become different"
verb check frame="obj? against>against" frame="that? against>against" gloss="find out whether something is correct"
verb choose past=chose participle=chosen frame="to? from>from over>over" frame="obj as? for>for+ from>from over>over" refuses="until since for" gloss="take one of several"
verb close frame=obj? refuses="until since for" gloss="make not open; end"
verb collate frame="obj from>from into>into" gloss="bring together and put in order"
verb come past=came participle=come frame="to? across>across along>along beyond>beyond down>down from>from into>into off>off onto>onto out>out over>over past>past through>through to>to toward>toward up>up in>into" refuses="until since for" gloss="move toward here"
verb combine frame="obj? into>into" refuses="until since for" gloss="put together into one"
verb compare frame="obj? against>against to>to" gloss="find how things are the same or different"
verb complete frame=obj? refuses="until since for" gloss=finish
verb consider frame="obj as?" frame=that gloss="think about"
verb contain frame=obj refuses="at on near outside behind beside under above below between among around within with without by" gloss="have inside"
verb continue frame="obj? along>along beyond>beyond into>into past>past through>through" frame="to? along>along beyond>beyond into>into past>past through>through" frame=ing gloss="go on; not stop"
verb control double frame="obj from>from" gloss="direct how something works"
verb copy frame="obj from>from into>into onto>onto over>over to>to in>into on>onto" refuses="until since for" gloss="make the same as"
verb count frame="obj? as? against>against toward>toward" gloss="find how many"
verb create frame="obj from>from" refuses="until since for" gloss="make something new"
verb cut past=cut frame="obj? from>from into>into off>off in>into" refuses="until since for" gloss="separate with an edge; remove"
verb decide frame=obj? frame=that? frame=to? refuses="until since for" gloss="make a choice"
verb delineate frame=obj refuses="until since for" gloss="show the edges or limits of"
verb describe frame="obj as? to>to" gloss="say what something is like"
verb divide frame="obj? from>from into>into in>into" refuses="until since for" gloss="make into parts; find how many times one number goes into another"
verb draw past=drew participle=drawn frame="obj? across>across along>along down>down from>from into>into onto>onto through>through to>to toward>toward up>up" gloss="make a picture of"
verb drop frame="obj? down>down from>from into>into off>off onto>onto over>over through>through to>to in>into on>onto" refuses="until since for" gloss="allow to fall; leave out"
verb end frame=obj? refuses="until since for" gloss="stop; come to a last point"
verb enjoy frame=obj frame=ing refuses="between within by" gloss="like to do or to have"
verb enter frame="obj? into>into in>into" frame="obj as? into>into in>into" refuses="until since for" gloss="go into; put in"
verb explain frame="obj? to>to" frame="that? to>to" gloss="make clear"
verb fail frame=obj? frame=to? refuses="until since for" gloss="not do what was tried; not work"
verb fall past=fell participle=fallen frame="against>against down>down from>from into>into off>off onto>onto out>out over>over past>past through>through to>to toward>toward in>into on>onto" refuses="until since for" gloss="go down"
verb fill frame=obj? gloss="make full"
verb find past=found frame="obj for>for+" frame=that frame="obj comp" refuses="until since for" gloss="come to know or have by looking"
verb finish frame=obj? frame=ing refuses="until since for" gloss="come or bring to an end"
verb fix frame="obj onto>onto to>to on>onto" refuses="until since for" gloss="make work again; make fast"
verb follow frame="obj? across>across along>along down>down into>into through>through to>to toward>toward up>up" gloss="come after"
verb forget double past=forgot participle=forgotten frame=obj? frame=that? frame=to? refuses="until since for" gloss="not keep in mind"
verb get double past=got participle=gotten frame="obj for>for+ from>from" refuses="until since" gloss="come to have"
verb give past=gave participle=given frame="obj as? to>to+" refuses="until since for" gloss="hand over"
verb go past=went participle=gone frame="to? across>across along>along beyond>beyond down>down from>from into>into off>off onto>onto out>out over>over past>past through>through to>to toward>toward up>up in>into on>onto" frame="as? across>across along>along beyond>beyond down>down from>from into>into off>off onto>onto out>out over>over past>past through>through to>to toward>toward up>up in>into on>onto" gloss="move from here"
verb grow past=grew participle=grown frame="obj? from>from into>into" gloss="become larger"
verb hate frame="obj to?" frame=that frame="obj? to" frame=ing refuses="in on near inside outside behind beside under above below between among around within with without by" gloss="find very bad"
verb help frame="obj? to?" to=bare gloss="do part of the work for; support"
verb hide past=hid participle=hidden frame="obj? from>from" refuses="until since for" gloss="put out of view"
verb hold past=held frame="obj? against>against over>over to>to" refuses="within by" gloss="have and keep"
verb hope frame=that? frame=to? refuses="in on near inside outside behind beside under above below between among around within with without by" gloss="want, and think it will happen"
verb ignore frame=obj gloss="take no note of; not listen to"
verb include frame="obj as?" gloss="have as a part"
verb increase frame="obj? from>from to>to" gloss="make or become more"
verb keep past=kept frame="obj? for>for+ from>from off>off" frame="obj as? from>from off>off" frame="obj comp" frame=ing refuses="within by" gloss="go on having"
verb learn frame="obj? from>from" frame="that? from>from" frame="to? from>from" gloss="come to know"
verb leave past=left frame="obj? off>off to>to" frame="obj as? off>off to>to" frame="obj comp" refuses=since gloss="go away from; allow to stay"
verb let double past=let participle=let frame="obj to" to=bare refuses="until since for" gloss="allow; not stop"
verb like frame="obj to?" frame=that frame="obj? to" frame=ing refuses="in on near inside outside behind beside under above below between among around within with without by" gloss="find good"
verb limit frame="obj to>to" refuses=since gloss="keep within a limit"
verb listen frame=to>to gloss="try to hear"
verb look frame="across>across along>along beyond>beyond down>down from>from into>into like>like out>out over>over past>past through>through to>to toward>toward up>up at>to" gloss="turn to see; try to see"
verb love frame="obj to?" frame=that frame="obj? to" frame=ing refuses="in on near inside outside behind beside under above below between among around within with without by" gloss="find very good"
verb lose past=lost frame="obj? from>from to>to" refuses="until since for" gloss="stop having; not find"
verb make past=made frame="obj for>for+ from>from into>into" frame="obj to" frame="obj comp" to=bare refuses="until since for" gloss="bring into being"
verb mean past=meant frame="obj as? to>to" frame="that to>to" frame="obj? to to>to" refuses="in on near inside outside behind beside under above below between among around within with without by" gloss="have as a meaning"
verb measure frame="obj? against>against from>from to>to" gloss="find the size or amount of"
verb meet past=met frame=obj? refuses="until since for" gloss="come together with"
verb miss frame=obj? gloss="not meet, find or have"
verb need frame="obj to? from>from" frame="obj? to from>from" refuses="within by" gloss="must have"
verb note frame=obj frame=that refuses="until since for" gloss="take notice of; write down"
verb notice frame=obj? frame=that? refuses="until since for" gloss="see; come to know of"
verb offer frame="obj as? to>to+" frame="to to>to" refuses="until since for" gloss="hold out to be taken"
verb open frame="obj? to>to" refuses="until since for" gloss="make open"
verb order frame="that? from>from" frame="obj to? from>from" refuses="until since for" gloss="put in order; tell to do"
verb own frame=obj refuses="in on near inside outside behind beside under above below between among around within with without by" gloss="have as one's own"
verb pass frame="obj? as? across>across along>along down>down from>from over>over past>past through>through to>to+ up>up" refuses="until since for" gloss="go past; hand over"
verb pay past=paid frame="obj? to? from>from into>into to>to+" refuses="until since for" gloss="give what something costs, to have it"
verb pick frame="obj? for>for+ from>from off>off over>over" frame="obj as? from>from off>off over>over" refuses="until since for" gloss="choose; take up"
verb place frame="obj across>across against>against along>along into>into onto>onto over>over in>into on>onto" refuses="until since for" gloss="put in a place"
verb plan frame=obj? frame=to? gloss="decide how to do"
verb point frame="obj? down>down to>to toward>toward up>up at>to" refuses="until since for" gloss="show the way to"
verb prefer double frame="obj to? to>to" frame="obj? to to>to" frame=ing refuses="in on near inside outside behind beside under above below between among around within with without by" gloss="like better"
verb prepare frame="obj? to?" gloss="make ready"
verb prevent frame=obj refuses="until since for" gloss="stop from happening"
verb produce frame="obj from>from" refuses="until since for" gloss="make; bring out"
verb protect frame="obj against>against from>from" gloss="keep safe"
verb provide frame="obj as? to>to" refuses="until since for" gloss="give what is needed"
verb pull frame="obj? across>across along>along down>down from>from into>into off>off onto>onto out>out over>over past>past through>through to>to toward>toward up>up in>into on>onto" gloss="move something toward one, holding it"
verb put past=put frame="obj across>across against>against along>along down>down into>into onto>onto over>over through>through to>to in>into on>onto" refuses="until since for" gloss=place
verb reach frame=obj? refuses="until since for" gloss="come to"
verb read past=read frame="that? from>from into>into to>to" frame="obj as? from>from into>into to>to+" gloss="take in the meaning of writing"
verb receive frame="obj from>from" refuses="until since for" gloss="take what is sent or given"
verb record frame="that? from>from into>into onto>onto to>to in>into on>onto" frame="obj as? from>from into>into onto>onto to>to in>into on>onto" gloss="keep in writing or data"
verb reduce frame="obj? from>from to>to" refuses="until since for" gloss="make less"
verb refer double frame="obj? to>to" refuses="until since for" gloss="point to; speak of"
verb remain frame=as? refuses="within by" gloss="stay; be left"
verb remember frame="that? from>from" frame="to? from>from" frame="obj as? from>from" refuses="in on near inside outside behind beside under above below between among around within with without by" gloss="keep in mind"
verb remove frame="obj from>from" refuses="until since for" gloss="take away"
verb repeat frame="obj? to>to" frame="that? to>to" gloss="do or say again"
verb replace frame=obj refuses="until since for" gloss="put another in the place of"
verb report frame="that? to>to" frame="obj as? to>to" refuses="until since for" gloss="tell what happened"
verb require frame="obj to? from>from" frame="that from>from" refuses="in on near inside outside behind beside under above below between among around within with without by" gloss=need
verb return frame="obj? from>from to>to" frame="obj as? from>from to>to" refuses="until since for" gloss="come or give back"
verb run past=ran participle=run frame="obj? as? across>across along>along down>down from>from into>into off>off over>over past>past through>through to>to toward>toward up>up" gloss="go fast; carry out a program"
verb save frame="obj? for>for+ from>from into>into onto>onto to>to in>into on>onto" frame="obj as? from>from into>into onto>onto to>to in>into on>onto" refuses=since gloss="keep; store for later"
verb seem frame="to like>like" frame=like>like! refuses="in on near inside outside behind beside under above below between among around within with without by" gloss="appear to be"
verb send past=sent frame="obj as? across>across along>along down>down from>from into>into onto>onto out>out over>over through>through to>to+ toward>toward up>up in>into on>onto" refuses="until since for" gloss="make go to another"
verb serve frame="obj? as? from>from to>to" gloss="work for; give what is asked"
verb set past=set frame="obj to? into>into onto>onto to>to in>into on>onto" frame="obj as? into>into onto>onto to>to in>into on>onto" refuses="until since for" gloss="put; give a value to"
verb show participle=shown frame="obj? that? to>to+" frame="obj as? to>to+" refuses="until since for" gloss="allow to be seen; display"
verb speak past=spoke participle=spoken frame="obj? about>about to>to" gloss="say words"
verb spend past=spent frame="obj? from>from" gloss="use up"
verb stand past=stood frame="obj? against>against" frame="as? against>against" refuses="within by" gloss="be up, with the top above the base; stay"
verb start frame="obj? from>from" frame="to? from>from" frame=ing refuses="until since for" gloss=begin
verb stay frame="to? beyond>beyond off>off past>past" frame="as? beyond>beyond off>off past>past" refuses="within by" gloss=remain
verb stop frame=obj? frame=to? frame=ing refuses="until since for" gloss="end; not go on"
verb subdivide frame="obj? into>into in>into" refuses="until since for" gloss="divide a part into smaller parts"
verb suggest frame="obj as? to>to" frame="that to>to" refuses="until since for" gloss="offer as an idea"
verb support frame=obj gloss="hold up; help"
verb suppose frame=obj frame=that refuses="in on near inside outside behind beside under above below between among around within with without by" gloss="think that something may be true; take as true for now"
verb take past=took participle=taken frame="obj as? across>across along>along down>down from>from into>into off>off onto>onto out>out over>over past>past through>through to>to toward>toward up>up in>into on>onto" refuses="until since for" gloss="come to hold; carry away"
verb talk frame="about>about like>like through>through to>to" gloss="speak with someone"
verb teach past=taught frame="obj? that? about>about to>to+" frame="obj to? about>about to>to+" gloss="help to learn"
verb tell past=told frame="obj? about>about from>from to>to+" frame="obj that? about>about from>from to>to+" frame="obj to? about>about from>from to>to+" refuses="until since for" gloss="say to someone"
verb test frame="obj? against>against" frame="that? against>against" gloss="try to find whether something works"
verb throw past=threw participle=thrown frame="obj? across>across along>along down>down from>from into>into off>off onto>onto out>out over>over past>past through>through to>to+ toward>toward up>up at>to in>into on>onto" refuses="until since for" gloss="send away from one with the hand, fast; signal an error"
verb try frame=obj? frame=to? frame=ing gloss=attempt
verb turn frame="obj? from>from into>into to>to toward>toward" refuses="until since for" gloss="change direction or state"
verb understand past=understood frame=that? frame="obj as?" refuses="in on near inside outside behind beside under above below between among around within with without by" gloss="know the meaning of"
verb use frame="obj to?" frame="obj as?" gloss="put to a purpose"
verb wait frame=to? gloss="stay until something happens"
verb watch frame="obj? from>from" frame="obj to" to=bare gloss="look at for a time"
verb win past=won frame="obj? from>from" refuses="until since for" gloss="be first; come to have by trying"
verb wish frame=that? frame="obj? to?" refuses="in on near inside outside behind beside under above below between among around within with without by" gloss="want something that may not happen"
verb wonder frame="that? about>about" refuses="between within by" gloss="want to know"
verb work frame="obj? down>down like>like past>past through>through toward>toward up>up" frame="as? down>down like>like past>past through>through toward>toward up>up" gloss="do work; do what it should"
verb write past=wrote participle=written frame="that? from>from into>into onto>onto over>over to>to in>into on>onto" frame="obj as? from>from into>into onto>onto over>over to>to+ in>into on>onto" gloss="put words or data down"

# ---- qualities: an adjective's comparative and superlative are the rules'
# (bigger, larger, easier; more careful) but where its entry lists them
# (good, simple) or is flagged ungraded (same: neither) or more (real: "more
# real", not "realer"; DS61 A)
adj able gloss="having what is needed to do"
adj active gloss="working; in use"
adj available gloss="able to be had or used"
adj basic gloss="at the base; simple"
adj black gloss="of the color of night; with no light"
adj blue gloss="of the color of a clear sky"
adj certain gloss="sure; known"
adj clear gloss="easy to see or understand; empty of things"
adj common gloss="found or done often; had by more than one"
adj complete gloss="having all its parts"
adj correct gloss="true; without mistakes"
adj current gloss="of now; in use now"
adj deep gloss="going far down; of many layers"
adj different gloss="not the same"
adj difficult gloss="not easy"
adj direct gloss="with no turn on the way; without a step between"
adj early gloss="before the usual time"
adj easy gloss="not hard to do"
adj equal gloss="the same in amount or value"
adj exact gloss="just as it is; with no error"
adj false ungraded gloss="not true"
adj fast gloss="quick"
adj final ungraded gloss="last"
adj fine gloss="good enough"
adj first ungraded gloss="before every other"
adj free gloss="not used; with no cost"
adj full gloss="holding all it can"
adj general gloss="for all, or most"
adj great gloss="large; very good"
adj green gloss="of the color between yellow and blue"
adj happy gloss="feeling good"
adj hard gloss="not easy; strong, and not easy to change in shape"
adj heavy gloss="hard to carry or move"
adj high gloss="far above; great in amount"
adj important gloss="of great value or effect"
adj large gloss="big"
adj last ungraded gloss="after every other"
adj late gloss="after the usual time"
adj local gloss="of a place, or a part, near"
adj low gloss="near the bottom; small in amount"
adj main ungraded gloss="most important"
adj necessary gloss="needed"
adj new gloss="not there before"
adj next ungraded gloss="coming after"
adj normal gloss="as usual"
adj old gloss="there for a long time"
adj open gloss="not closed"
adj possible gloss="able to be or happen"
adj previous ungraded gloss="coming before"
adj private gloss="for one, not for all"
adj public gloss="for all"
adj quick gloss="fast; taking not much time"
adj ready gloss="prepared"
adj real more gloss="true; not only thought of"
adj recent gloss="of a time not long before now"
adj red gloss="of the color of blood"
adj safe gloss="where nothing bad can happen to one; not bad for anyone"
adj second ungraded gloss="after the first"
adj separate gloss="not together; not joined"
adj similar gloss="the same in many ways"
adj simple comparative=simpler superlative=simplest gloss="easy; with few parts"
adj single ungraded gloss="one only"
adj slow gloss="taking much time"
adj sorry gloss="feeling bad about a thing done"
adj special gloss="not usual; for one purpose"
adj strong gloss="having power"
adj sure gloss="certain"
adj tall gloss="of more than usual height"
adj third ungraded gloss="after the second"
adj unknown ungraded gloss="not known"
adj useful gloss="of use"
adj usual gloss="normal; as it often is"
adj valid ungraded gloss="as the rules allow"
adj white gloss="of the color of the light of day"
adj whole ungraded gloss="all; complete"
adj wrong more gloss="not correct; not true"
adj yellow gloss="of the color between red and green"

# ---- circumstances, said after the verb and what it takes ("push 5 now")
adv again gloss="one more time"
adv first gloss="before the rest; at the start"
adv last gloss="after the rest"
adv next gloss="after this one; then"
adv also gloss="as well; with the rest"
adv already gloss="before now"
adv still gloss="now, as before"
adv away gloss="to another place"
adv back gloss="to where it was"
adv carefully gloss="with thought, to make no mistakes"
adv correctly gloss="in a correct way"
adv directly gloss="with nothing between"
adv everywhere gloss="in every place"
adv immediately gloss="now, without waiting"
adv instead gloss="in place of that"
adv later gloss="at a time after this"
adv once gloss="one time"
adv quickly gloss="in not much time; fast"
adv slowly gloss="taking much time"
adv somewhere gloss="in some place"
adv soon gloss="in a short time"
adv today gloss="on this day"
adv together gloss="with each other"
adv tomorrow gloss="on the day after today"
adv too gloss="more than needed; with the rest"
adv yet gloss="before now; until now"
adv twice gloss="two times"
adv yesterday gloss="on the day before today"

# ==== djinterp ================================================================
# The words djinterp's modules talk about: data, its containers, files and
# text, programs and their parts. A module that needs a word in a narrower
# sense has its own entry, which hides this one.

@domain djinterp

# ---- things
noun address gloss="where data or a host is found"
noun argument gloss="a value given to a function or command"
noun array gloss="values in a row, found by index"
noun bit gloss="a binary value, 0 or 1"
noun block gloss="a piece of memory or code taken as one"
noun buffer gloss="memory that holds data for a time"
noun byte gloss="eight bits"
noun cache gloss="a store of data kept for quick use"
noun character gloss="one sign in a text: a, 5 or +"
noun class gloss="a kind of object, and what its objects have"
noun client gloss="a program that asks a server"
noun code mass gloss="a program's text"
noun column gloss="the values one under another in a table"
noun command gloss="an order to a program"
noun comment gloss="a note in code that is not run"
noun compiler gloss="a program that makes code into a program"
noun connection gloss="a link along which data goes"
noun constant gloss="a value that does not change"
noun container gloss="a thing that holds values"
noun context gloss="what is around something and gives it meaning"
noun data mass gloss="values kept or sent"
noun database gloss="data kept to be searched"
noun date gloss="a day, by its month and year"
noun default gloss="what is used when nothing is said"
noun definition gloss="what says what something is"
noun dependency gloss="what something needs to work"
noun directory gloss="a place in which files are kept"
noun document gloss="a piece of writing kept as one"
noun element gloss="one of the values of a container"
noun entry gloss="one item of a list or table"
noun environment gloss="what a program runs in"
noun error gloss="something wrong that stops what was being done"
noun event gloss="something that happens and can be answered"
noun exception gloss="an error thrown for code above to handle"
noun expression gloss="code that has a value"
noun extension gloss="what is added to make something do more"
noun field gloss="one named part of a record"
noun file gloss="named data kept in storage"
noun flag gloss="a value that is on or off"
noun folder gloss="a directory"
noun format gloss="how data is arranged"
noun function gloss="code that one runs by name and that gives a result"
noun grammar gloss="the rules of how a language's words go together"
noun graph gloss="nodes and the edges between them"
noun handle gloss="what refers to a thing held in another place"
noun hash gloss="a short value made from data to find it by"
noun header gloss="the first part of a file, or what declares code"
noun heap gloss="memory given out as asked"
noun host gloss="a system on a network"
noun identifier gloss="a name in code"
noun image gloss="a picture as data"
noun index gloss="a number that says where an item is"
noun input gloss="what goes into a program"
noun integer gloss="a whole number"
noun interface gloss="what something allows other things to see and use"
noun item gloss="one thing of several"
noun iterator gloss="what goes through a container's items one at a time"
noun key gloss="what a value is found by"
noun language gloss="words and the rules for putting them together"
noun layer gloss="one level of several, each on another"
noun length gloss="how long something is; how many items"
noun lexicon gloss="the words of a language and what they are"
noun library gloss="code made to be used by programs"
noun line gloss="a row of text"
noun link gloss="what connects one thing to another"
noun lock gloss="what allows one user at a time to use something"
noun log gloss="a record of events"
noun loop gloss="code that is done again and again"
noun map gloss="what finds a value by its key"
noun match gloss="a thing found to follow a pattern"
noun memory mass gloss="where a system keeps data while it works"
noun message gloss="words or data sent"
noun method gloss="a way of doing; a function of a class"
noun mode gloss="a way something works, one of several"
noun module gloss="one part of a program, made to be used without the rest"
noun network gloss="systems connected together"
noun node gloss="one point of a list, tree or graph"
noun offset gloss="how far from a start"
noun operation gloss="something done to data"
noun operator gloss="a sign for an operation, like +"
noun option gloss="a choice that can be set"
noun output gloss="what comes out of a program"
noun package gloss="files put together to be given as one"
noun parameter gloss="a named value a function takes"
noun parent gloss="a node above another"
noun parser gloss="code that reads text by a grammar"
noun platform gloss="the system a program runs on"
noun pointer gloss="a value that is an address"
noun port gloss="a way into a host, known by its number"
noun process gloss="a running program; steps in order"
noun program gloss="code that a system runs"
noun project gloss="work toward a goal; files built together"
noun property gloss="something a thing has"
noun protocol gloss="the rules two sides talk by"
noun queue gloss="items taken out in the order put in"
noun range gloss="the values from one to another"
noun record gloss="data kept about one thing"
noun reference gloss="what points to a thing"
noun release gloss="a version given out"
noun request gloss="what is asked for"
noun resource gloss="something a program uses"
noun response gloss="an answer to a request"
noun root gloss="the node that every other is under"
noun row gloss="the values side by side in a table"
noun scope gloss="where a name has its meaning"
noun screen gloss="what a system shows things on"
noun script gloss="a short program"
noun section gloss="a part of a text or file"
noun sentence gloss="words that say a whole thought"
noun server gloss="a program that answers clients"
noun service gloss="work done for someone; a program that serves"
noun session gloss="a time of work, with what it keeps"
noun setting gloss="an option and its value"
noun signal gloss="a sign sent to a process"
noun slot gloss="a place for one value"
noun socket gloss="one end of a connection"
noun source gloss="where something comes from; code as written"
noun stack gloss="items taken out in the reverse of the order put in"
noun standard gloss="an agreed way things must be"
noun state gloss="how things are at a time"
noun statement gloss="a sentence that says something is true; a step of code"
noun storage mass gloss="where data is kept"
noun stream gloss="data that comes one piece after another"
noun string gloss="text as a value"
noun structure gloss="how parts are put together"
noun style gloss="a way of writing or doing"
noun suite gloss="tests run together"
noun symbol gloss="a sign or name that stands for something"
noun syntax mass gloss="the rules of a language's form"
noun system gloss="parts that work together"
noun table gloss="data in rows and columns"
noun tag gloss="a short name put on something"
noun target gloss="what something is pointed at; what a build makes"
noun task gloss="a piece of work to do"
noun template gloss="a form to make other things from"
noun term gloss="a word with a fixed meaning; a part of a meaning"
noun test gloss="a check that something works"
noun text mass gloss="written words"
noun thread gloss="one line of a program's work"
noun timer gloss="what says when a time has passed"
noun token gloss="one piece of text, as a parser takes it"
noun tool gloss="something used to do work"
noun top gloss="the highest part"
noun tree gloss="nodes each under one other, from a root"
noun type gloss="a kind of value"
noun unit gloss="one of a kind taken as one; a measure"
noun user gloss="a person who uses something"
noun value gloss="what something is, as data"
noun variable gloss="a named value that can change"
noun vector gloss="values in a row that can grow"
noun version gloss="one form of something as it changes"
noun warning gloss="a message about something that may be wrong"
noun window gloss="a part of a screen that shows things of its own"

# ---- doings
verb allocate frame="obj from>from to>to" refuses=since gloss="give out memory or another resource"
verb append frame="obj onto>onto to>to on>onto" refuses="until since for" gloss="add at the end"
verb assign frame="obj to? to>to" frame="obj as? to>to" refuses="until since for" gloss="give a value to"
verb bind past=bound frame="obj to>to" refuses=since gloss="join a name to a thing"
verb calculate frame="obj? from>from" frame="that? from>from" gloss="find by working with numbers"
verb cancel frame=obj? refuses="until since for" gloss="stop before it is done"
verb clear frame="obj? from>from off>off" refuses="until since for" gloss="make empty"
verb compile frame="obj? from>from into>into to>to" frame="obj as? from>from into>into to>to" gloss="make code into a program"
verb compute frame="obj? from>from" frame="that? from>from" gloss=calculate
verb configure frame="obj to?" frame="obj as?" refuses="until since for" gloss="set the options of"
verb connect frame="obj? to>to" refuses="until since for" gloss=join
verb convert frame="obj? from>from into>into to>to" refuses="until since for" gloss="change into another form"
verb debug double frame=obj? gloss="find and remove errors in"
verb declare frame="obj as?" frame=that refuses="until since for" gloss="say that there is a name, and what it is"
verb decode frame="obj? from>from into>into to>to" frame="obj as? from>from into>into to>to" gloss="read from a code"
verb define frame="obj as?" refuses="until since for" gloss="say what something is"
verb delete frame="obj from>from" refuses="until since for" gloss="remove for good"
verb detect frame=obj frame=that refuses="until since for" gloss="find that something is there"
verb disable frame=obj refuses=since gloss="make not work"
verb display frame="obj as? to>to" gloss="show on a screen"
verb edit frame=obj? gloss="change text or data"
verb empty frame="obj? into>into onto>onto in>into on>onto" refuses="until since for" gloss="take everything out of"
verb enable frame="obj to?" refuses=since gloss="make work"
verb encode frame="obj? into>into to>to" frame="obj as? into>into to>to" gloss="put into a code"
verb evaluate frame="obj? to>to" frame="obj as? to>to" gloss="find the value of"
verb execute frame=obj? frame="obj as?" gloss=run
verb exit frame=obj? refuses="until since for" gloss="leave; end a program"
verb export frame="obj? from>from into>into to>to" frame="obj as? from>from into>into to>to" refuses="until since for" gloss="send out for use in other places"
verb extend frame="obj? beyond>beyond past>past to>to" gloss="make longer or larger"
verb extract frame="obj from>from into>into in>into" refuses="until since for" gloss="take out"
verb fetch frame="obj for>for+ from>from into>into in>into" refuses="until since for" gloss="go and bring back"
verb filter frame="obj? from>from into>into through>through" gloss="keep only what matches"
verb flush frame="obj? from>from into>into to>to" refuses="until since for" gloss="write out what a buffer holds"
verb fold frame="obj? into>into over>over in>into" refuses="until since for" gloss="combine a list's items into one value, one at a time"
verb format double frame="obj as?" refuses="until since for" gloss="arrange in a format"
verb free frame="obj from>from" refuses="until since for" gloss="give back memory or a resource"
verb generate frame="obj? from>from" gloss="make, by rules"
verb handle frame="obj as?" gloss="do what is needed about"
verb hash frame="obj? into>into to>to" refuses="until since for" gloss="make a hash of"
verb import frame="obj? from>from into>into in>into" frame="obj as? from>from into>into in>into" refuses="until since for" gloss="bring in from another place"
verb initialize frame="obj? to>to" frame="obj to? to>to" frame="obj as? to>to" refuses="until since for" gloss="set to a first value"
verb insert frame="obj into>into in>into" refuses="until since for" gloss="put in among other things"
verb install frame="obj? from>from into>into onto>onto to>to in>into on>onto" frame="obj as? from>from into>into onto>onto to>to in>into on>onto" refuses="until since for" gloss="put in place to be used"
verb iterate frame="obj? over>over through>through" gloss="go through one by one"
verb kill frame=obj? refuses="until since for" gloss="end a process or thread at once"
verb join frame="obj? onto>onto to>to" refuses="until since for" gloss="put together; connect"
verb link frame="obj? into>into to>to" refuses="until since for" gloss=connect
verb list frame="obj as?" refuses="until since for" gloss="say or show one after another"
verb load frame="obj? from>from into>into onto>onto in>into on>onto" frame="obj as? from>from into>into onto>onto in>into on>onto" refuses="until since for" gloss="bring into memory"
verb lock frame=obj? refuses=since gloss="keep other users from using for a time"
verb log frame="obj as? into>into to>to" refuses="until since for" gloss="write in a log"
verb match frame="obj? against>against to>to" refuses="until since for" gloss="follow a pattern; be the same as"
verb merge frame="obj? into>into in>into" refuses="until since for" gloss="make one of two or more"
verb modify frame=obj refuses="until since for" gloss=change
verb name frame="obj as?" refuses="until since for" gloss="give a name to"
verb parse frame="obj? into>into" frame="obj as? into>into" gloss="read by a grammar"
verb peek frame="into>into over>over through>through at>to" refuses="until since for" gloss="look at the top without taking it"
verb pop frame="obj? from>from off>off" refuses="until since for" gloss="take off the top"
verb prepend frame="obj onto>onto to>to" refuses="until since for" gloss="add at the start"
verb print frame="obj? into>into onto>onto to>to in>into on>onto" frame="obj as? into>into onto>onto to>to in>into on>onto" gloss="write out"
verb process frame="obj as?" gloss="do the steps of work on"
verb push frame="obj? across>across along>along down>down from>from into>into off>off onto>onto out>out over>over past>past through>through to>to toward>toward up>up in>into on>onto" gloss="put on the top"
verb query frame="obj about>about" refuses="until since for" gloss="ask for data"
verb refresh frame=obj? refuses="until since for" gloss="make current again"
verb release frame="obj as? from>from into>into to>to" refuses="until since for" gloss="stop holding; give out a version"
verb reload frame="obj? from>from into>into onto>onto in>into on>onto" refuses="until since for" gloss="load again"
verb rename frame="obj to>to" refuses="until since for" gloss="give a new name to"
verb reset double past=reset frame="obj? to>to" frame="obj to? to>to" refuses="until since for" gloss="set back to the first state"
verb resize frame="obj? to>to" refuses="until since for" gloss="change the size of"
verb resolve frame="obj? into>into to>to" frame="that? into>into to>to" frame="to? into>into to>to" refuses="until since for" gloss="find what a name refers to; decide"
verb restart frame=obj? refuses="until since for" gloss="start again"
verb restore frame="obj from>from to>to" refuses="until since for" gloss="bring back as it was"
verb retry frame=obj? refuses="until since for" gloss="try again"
verb reverse frame=obj? refuses="until since for" gloss="put in the order from the end back to the start"
verb rewrite past=rewrote participle=rewritten frame="obj? into>into to>to" frame="obj as? into>into to>to" gloss="write again"
verb scan frame="obj? from>from" gloss="read through"
verb search frame=obj? gloss="look for"
verb select frame="obj as? from>from" refuses="until since for" gloss=choose
verb shift frame="obj? across>across along>along down>down from>from into>into onto>onto to>to up>up in>into on>onto" refuses="until since for" gloss="move along"
verb skip frame=obj? refuses="until since for" gloss="pass over"
verb sort frame="obj? into>into" gloss="put in order"
verb split past=split frame="obj? into>into in>into" refuses="until since for" gloss="make into parts"
verb store frame="obj as? into>into" gloss="keep for later"
verb submit double frame="obj? to>to" frame="obj as? to>to" refuses="until since for" gloss="give to be handled"
verb swap frame=obj? refuses="until since for" gloss="put each in the other's place"
verb trace frame="obj? from>from through>through to>to" gloss="follow step by step"
verb transform frame="obj? from>from into>into" refuses="until since for" gloss="change the form of"
verb translate frame="obj? from>from into>into to>to" gloss="say in another language"
verb trim frame="obj from>from off>off to>to" refuses="until since for" gloss="cut off the ends"
verb truncate frame="obj to>to" refuses="until since for" gloss="cut short"
verb undo past=undid participle=undone frame=obj refuses="until since for" gloss="make as before it was done"
verb unlock frame=obj? refuses="until since for" gloss="allow other users to use again"
verb update frame="obj? from>from to>to" refuses="until since for" gloss="make current"
verb validate frame="obj against>against" frame="that against>against" refuses="until since for" gloss="check that it is valid"
verb verify frame="obj against>against" frame="that against>against" refuses="until since for" gloss="check that it is true"
verb wrap frame=obj? refuses="until since for" gloss="put around; continue on the next line"

# ---- qualities
adj binary ungraded gloss="of two values; as bits"
adj busy gloss="in use; working"
adj dynamic gloss="changing as it runs"
adj empty gloss="holding nothing"
adj external ungraded gloss="outside"
adj global gloss="for all; everywhere in a program"
adj internal ungraded gloss="inside"
adj invalid ungraded gloss="not valid"
adj numeric ungraded gloss="of numbers"
adj optional ungraded gloss="that may be left out"
adj recursive ungraded gloss="that runs again inside its own run; that holds a thing of its own kind"
adj remote gloss="far; on another host"
adj static gloss="fixed; not changing as it runs"
adj temporary gloss="for a short time"
adj unique ungraded gloss="the only one of its kind"
adj visible gloss="able to be seen"

# ---- circumstances
adv automatically gloss="with no one doing it, without being told"
