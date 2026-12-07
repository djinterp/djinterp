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
# has the one its gloss says.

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
det other function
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
pronoun everyone 3.sg acc=everyone function
pronoun anyone 3.sg acc=anyone function

# ---- question words
wh what function
wh which function
wh who function
wh where function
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
# often a thing is done (always), how much (very), and "cannot", which is
# can and not
particle not function
particle of function
particle there function
particle yes function
particle cannot function
particle very function
particle always function
particle never function
particle often function
particle sometimes function
particle usually function
particle rarely function
particle only function
particle thank function
particle thanks function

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
modal will function
modal would function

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

noun person plural=people gloss="a human being"
noun body gloss="the whole physical form of a person or thing"
noun thing gloss="anything that can be named or talked about"
noun kind gloss="a group of things alike in some way"
noun part gloss="one of the pieces a whole is made of"
noun word gloss="a unit of language with a meaning"
noun time gloss="when something happens; how long it takes"
noun moment gloss="a very short time"
noun place gloss="where something is"
noun side gloss="one of the parts to the left, right, front or back"
noun way gloss="how something is done"
adj good gloss="as it should be; of high quality"
adj bad gloss="not as it should be; of low quality"
adj big gloss="of more than usual size"
adj small gloss="of less than usual size"
adj true gloss="as things are"
adj same gloss="not different; one and not two"
adj long gloss="of much length or time"
adj short gloss="of little length or time"
adj far gloss="at a great distance"
adj near gloss="at a small distance"
verb think past=thought gloss="have in mind; believe"
verb know past=knew participle=known gloss="have in mind as true"
verb want gloss="wish to have or to do"
verb feel past=felt gloss="sense or experience"
verb see past=saw participle=seen gloss="sense with the eyes; notice"
verb hear past=heard gloss="sense with the ears"
verb say past=said gloss="tell in words"
verb do s=does past=did participle=done ing=doing gloss="carry out an action"
verb happen gloss="take place"
verb move gloss="go, or make go, from one place to another"
verb live gloss="be alive; have a place to stay"
verb die gloss="stop living"
verb touch gloss="be in contact with"
verb have s=has past=had gloss="own, hold or contain"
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
noun answer gloss="what is said or given in reply"
noun area gloss="a part of a space or a subject"
noun attempt gloss="a try at doing something"
noun base gloss="what something rests or is built on"
noun beginning gloss="the first part; where something starts"
noun bottom gloss="the lowest part"
noun box gloss="a container with sides"
noun case gloss="an instance of something"
noun cause gloss="what makes something happen"
noun center gloss="the middle point or part"
noun chance gloss="a possibility; an opportunity"
noun change gloss="a difference made"
noun child plural=children gloss="a young person; a node below another"
noun choice gloss="what is chosen; a chance to choose"
noun color gloss="red, green, blue and the like"
noun condition gloss="what must be so; a state"
noun control gloss="the power to direct"
noun copy gloss="a thing made the same as another"
noun cost gloss="what something takes to get or do"
noun day gloss="twenty-four hours; the time from morning to night"
noun decision gloss="a choice made"
noun detail gloss="a small part or fact"
noun difference gloss="how things are not the same"
noun direction gloss="the way something goes or faces"
noun distance gloss="how far one place is from another"
noun edge gloss="where something ends"
noun effect gloss="what a cause makes happen"
noun end gloss="the last part; where something stops"
noun example gloss="one thing that shows what others are like"
noun fact gloss="something that is true"
noun feeling gloss="what is felt"
noun form gloss="the shape or kind of something"
noun friend gloss="a person one likes and trusts"
noun front gloss="the side that faces forward"
noun goal gloss="what one wants to reach"
noun group gloss="things or people together"
noun half plural=halves gloss="one of two equal parts"
noun hand gloss="the part of the arm one holds with"
noun help mass gloss="what makes something easier"
noun history gloss="what happened before"
noun hour gloss="sixty minutes"
noun idea gloss="a thought; a plan in the mind"
noun information mass gloss="facts told or learned"
noun issue gloss="a problem to deal with"
noun job gloss="a piece of work"
noun knowledge mass gloss="what is known"
noun level gloss="a height or a degree"
noun life plural=lives gloss="the state of being alive"
noun light gloss="what makes things seen"
noun limit gloss="the most or least allowed"
noun list gloss="things one after another"
noun man plural=men gloss="an adult male person"
noun meaning gloss="what something says or stands for"
noun measure gloss="an amount found by measuring"
noun middle gloss="the part between the ends"
noun mind gloss="what thinks, knows and feels"
noun minute gloss="sixty seconds"
noun mistake gloss="something done wrong"
noun month gloss="one of twelve parts of a year"
noun name gloss="what something is called"
noun need gloss="something wanted and necessary"
noun night gloss="the dark part of a day"
noun note gloss="a short piece of writing"
noun number gloss="a count or a measure; a value like 5"
noun object gloss="a thing; a value with its own data"
noun order gloss="the way things follow each other"
noun owner gloss="who or what something belongs to"
noun page gloss="one side of a sheet; a screen of text"
noun pair gloss="two things together"
noun path gloss="a way from one place to another"
noun pattern gloss="a form that repeats or is matched"
noun period gloss="a length of time"
noun picture gloss="an image"
noun piece gloss="a part of something"
noun plan gloss="what one means to do and how"
noun point gloss="a place or moment; an idea"
noun position gloss="where something is"
noun power mass gloss="the ability to do or act"
noun problem gloss="something wrong to be dealt with"
noun purpose gloss="why something is done"
noun question gloss="what is asked"
noun rate gloss="how fast or how often"
noun reason gloss="why something is so"
noun relation gloss="how things are connected"
noun report gloss="an account of what happened"
noun rest gloss="what is left"
noun result gloss="what comes of something"
noun role gloss="the part something plays"
noun room gloss="space; a part of a building"
noun rule gloss="what says what must or may be done"
noun safety mass gloss="being safe"
noun sense gloss="a meaning; a way of feeling"
noun shape gloss="the outline of something"
noun sign gloss="something that shows something else"
noun size gloss="how big something is"
noun situation gloss="how things are at a time"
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
noun turn gloss="a time to act, one after another"
noun use gloss="the act of using; a purpose"
noun view gloss="what is seen; a way of seeing"
noun week gloss="seven days"
noun whole gloss="all of something"
noun woman plural=women gloss="an adult female person"
noun work mass gloss="what is done to make or reach something"
noun world gloss="everything there is"
noun year gloss="twelve months"

# ---- doings
verb absorb gloss="take in and make part of itself"
verb accept gloss="take what is offered; agree to"
verb add gloss="put with others; join to"
verb agree gloss="have the same opinion; say yes"
verb allow gloss="let happen; permit"
verb answer gloss="give a reply"
verb appear gloss="come into view"
verb arrange gloss="put in order or in place"
verb apply gloss="put to use; put on"
verb ask gloss="put a question; request"
verb assume gloss="take as true without proof"
verb become past=became participle=become gloss="come to be"
verb begin past=began participle=begun double gloss="start"
verb believe gloss="take as true"
verb break past=broke participle=broken gloss="make stop working; make into pieces"
verb bring past=brought gloss="carry to here"
verb build past=built gloss="make by putting parts together"
verb carry gloss="hold while moving"
verb cause gloss="make happen"
verb change gloss="make or become different"
verb check gloss="find out whether something is right"
verb choose past=chose participle=chosen gloss="take one of several"
verb close gloss="shut; end"
verb collate gloss="gather together and put in order"
verb come past=came participle=come gloss="move toward here"
verb combine gloss="put together into one"
verb compare gloss="find how things are alike or different"
verb complete gloss="finish"
verb consider gloss="think about"
verb contain gloss="have inside"
verb continue gloss="go on; not stop"
verb control double gloss="direct how something works"
verb copy gloss="make the same as"
verb count gloss="find how many"
verb create gloss="make something new"
verb cut past=cut gloss="separate with an edge; remove"
verb decide gloss="make a choice"
verb delineate gloss="mark out the edges or limits of"
verb describe gloss="say what something is like"
verb divide gloss="make into parts; find how many times one number goes into another"
verb draw past=drew participle=drawn gloss="make a picture of"
verb drop gloss="let fall; leave out"
verb end gloss="stop; come to a last point"
verb enter gloss="go into; put in"
verb explain gloss="make clear"
verb fail gloss="not succeed"
verb fall past=fell participle=fallen gloss="go down"
verb fill gloss="make full"
verb find past=found gloss="come upon by looking"
verb finish gloss="come or bring to an end"
verb fix gloss="make work again; make fast"
verb follow gloss="come after"
verb forget past=forgot participle=forgotten double gloss="not keep in mind"
verb give past=gave participle=given gloss="hand over"
verb go past=went participle=gone gloss="move from here"
verb grow past=grew participle=grown gloss="become larger"
verb help gloss="make easier for"
verb hide past=hid participle=hidden gloss="put out of view"
verb hold past=held gloss="have and keep"
verb hope gloss="want and expect"
verb ignore gloss="pay no attention to"
verb include gloss="have as a part"
verb increase gloss="make or become more"
verb keep past=kept gloss="go on having"
verb learn gloss="come to know"
verb leave past=left gloss="go away from; let stay"
verb like gloss="find good"
verb limit gloss="keep within a limit"
verb listen gloss="try to hear"
verb look gloss="turn the eyes to see"
verb lose past=lost gloss="no longer have"
verb make past=made gloss="bring into being"
verb mean past=meant gloss="have as a meaning"
verb measure gloss="find the size or amount of"
verb meet past=met gloss="come together with"
verb miss gloss="not hit, find or have"
verb need gloss="must have"
verb note gloss="take notice of; write down"
verb notice gloss="see; become aware of"
verb offer gloss="hold out to be taken"
verb open gloss="make open"
verb order gloss="put in order; tell to do"
verb own gloss="have as one's own"
verb pass gloss="go past; hand over"
verb pay past=paid gloss="give money for"
verb pick gloss="choose; take up"
verb place gloss="put in a place"
verb plan gloss="decide how to do"
verb point gloss="show the way to"
verb prefer double gloss="like better"
verb prepare gloss="make ready"
verb prevent gloss="stop from happening"
verb produce gloss="make; bring out"
verb protect gloss="keep safe"
verb provide gloss="give what is needed"
verb pull gloss="move toward oneself"
verb put past=put gloss="place"
verb reach gloss="get to"
verb read past=read gloss="take in the meaning of writing"
verb receive gloss="get what is sent or given"
verb record gloss="keep in writing or data"
verb reduce gloss="make less"
verb refer double gloss="point to; mention"
verb remain gloss="stay; be left"
verb remember gloss="keep in mind"
verb remove gloss="take away"
verb repeat gloss="do or say again"
verb replace gloss="put another in the place of"
verb report gloss="tell what happened"
verb require gloss="need"
verb return gloss="come or give back"
verb run past=ran participle=run gloss="go fast; carry out a program"
verb save gloss="keep; store for later"
verb seem gloss="appear to be"
verb send past=sent gloss="make go to another"
verb serve gloss="work for; give what is asked"
verb set past=set gloss="put; give a value to"
verb show participle=shown gloss="let be seen"
verb speak past=spoke participle=spoken gloss="say words"
verb spend past=spent gloss="use up"
verb stand past=stood gloss="be upright; stay"
verb start gloss="begin"
verb stay gloss="remain"
verb stop gloss="end; not go on"
verb subdivide gloss="divide a part into smaller parts"
verb suggest gloss="put forward for thought"
verb support gloss="hold up; help"
verb suppose gloss="think likely; take as true for now"
verb take past=took participle=taken gloss="get hold of; carry away"
verb talk gloss="speak with someone"
verb teach past=taught gloss="help to learn"
verb tell past=told gloss="say to someone"
verb test gloss="try to find whether something works"
verb throw past=threw participle=thrown gloss="send through the air; raise an error"
verb try gloss="attempt"
verb turn gloss="change direction or state"
verb understand past=understood gloss="know the meaning of"
verb use gloss="put to a purpose"
verb wait gloss="stay until something happens"
verb watch gloss="look at for a time"
verb win past=won gloss="be first; get by effort"
verb wish gloss="want something not likely"
verb work gloss="do work; act as it should"
verb write past=wrote participle=written gloss="put words or data down"

# ---- qualities
adj able gloss="having what is needed to do"
adj active gloss="working; in use"
adj available gloss="able to be had or used"
adj basic gloss="at the base; simple"
adj black gloss="of the darkest color"
adj blue gloss="of the color of a clear sky"
adj certain gloss="sure; known"
adj clear gloss="easy to see or understand; empty of things"
adj common gloss="found or done often; shared"
adj complete gloss="having all its parts"
adj correct gloss="right; without mistakes"
adj current gloss="of now; in use now"
adj different gloss="not the same"
adj difficult gloss="not easy"
adj direct gloss="straight; without a step between"
adj early gloss="before the usual time"
adj easy gloss="not hard to do"
adj equal gloss="the same in amount or value"
adj exact gloss="just as it is; with no error"
adj false gloss="not true"
adj fast gloss="quick"
adj final gloss="last"
adj fine gloss="good enough"
adj first gloss="before every other"
adj free gloss="not used; costing nothing"
adj full gloss="holding all it can"
adj general gloss="for all, or most"
adj great gloss="large; very good"
adj green gloss="of the color of grass"
adj happy gloss="feeling good"
adj hard gloss="not easy; not soft"
adj heavy gloss="of great weight"
adj high gloss="far above; great in amount"
adj important gloss="mattering much"
adj large gloss="big"
adj last gloss="after every other"
adj late gloss="after the usual time"
adj local gloss="of a place, or a part, near"
adj low gloss="near the bottom; small in amount"
adj main gloss="most important"
adj necessary gloss="needed"
adj new gloss="not there before"
adj next gloss="coming after"
adj normal gloss="as usual"
adj old gloss="there for a long time"
adj open gloss="not closed"
adj possible gloss="able to be or happen"
adj previous gloss="coming before"
adj private gloss="for one, not for all"
adj public gloss="for all"
adj quick gloss="taking little time"
adj ready gloss="prepared"
adj real gloss="true; not imagined"
adj recent gloss="of a time not long ago"
adj red gloss="of the color of blood"
adj safe gloss="not in danger; not causing harm"
adj separate gloss="apart; not joined"
adj similar gloss="almost the same"
adj simple gloss="easy; with few parts"
adj single gloss="one only"
adj slow gloss="taking much time"
adj special gloss="not usual; for one purpose"
adj strong gloss="having power"
adj sure gloss="certain"
adj unknown gloss="not known"
adj useful gloss="of use"
adj usual gloss="as most often"
adj valid gloss="acceptable by the rules"
adj white gloss="of the color of snow"
adj whole gloss="all; complete"
adj wrong gloss="not right; not correct"
adj yellow gloss="of the color of a lemon"

# ---- circumstances, said after the verb and what it takes ("push 5 now")
adv again gloss="one more time"
adv already gloss="before now"
adv away gloss="to another place"
adv back gloss="to where it was"
adv carefully gloss="with care"
adv correctly gloss="in the right way"
adv directly gloss="with nothing between"
adv everywhere gloss="in every place"
adv immediately gloss="now, without waiting"
adv instead gloss="in place of that"
adv later gloss="at a time after this"
adv once gloss="one time"
adv quickly gloss="in little time"
adv slowly gloss="taking much time"
adv somewhere gloss="in some place"
adv soon gloss="in a short time"
adv today gloss="on this day"
adv together gloss="with each other"
adv tomorrow gloss="on the day after today"
adv too gloss="as well"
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
noun bit gloss="a binary digit, 0 or 1"
noun block gloss="a piece of memory or code taken as one"
noun buffer gloss="memory that holds data for a time"
noun byte gloss="eight bits"
noun cache gloss="a store of data kept for quick use"
noun character gloss="a letter, digit or other mark of text"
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
noun exception gloss="an error raised for code above to handle"
noun expression gloss="code that has a value"
noun extension gloss="what is added to make something do more"
noun field gloss="one named part of a record"
noun file gloss="named data kept on a disk"
noun flag gloss="a value that is on or off"
noun folder gloss="a directory"
noun format gloss="how data is laid out"
noun function gloss="code that is called and gives a result"
noun grammar gloss="the rules of how a language's words go together"
noun graph gloss="nodes and the edges between them"
noun handle gloss="what refers to a thing held elsewhere"
noun hash gloss="a short value made from data to find it by"
noun header gloss="the first part of a file, or what declares code"
noun heap gloss="memory given out as asked"
noun host gloss="a computer on a network"
noun identifier gloss="a name in code"
noun image gloss="a picture as data"
noun index gloss="a number that says where an item is"
noun input gloss="what goes into a program"
noun integer gloss="a whole number"
noun interface gloss="what something lets others see and use"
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
noun lock gloss="what lets one user at a time use something"
noun log gloss="a record of events"
noun loop gloss="code that is done again and again"
noun map gloss="what finds a value by its key"
noun match gloss="a thing found to fit a pattern"
noun memory mass gloss="where a computer keeps data while it works"
noun message gloss="words or data sent"
noun method gloss="a way of doing; a function of a class"
noun mode gloss="a way something works, one of several"
noun module gloss="one part of a program, made to be used alone"
noun network gloss="computers connected together"
noun node gloss="one point of a list, tree or graph"
noun offset gloss="how far from a start"
noun operation gloss="something done to data"
noun operator gloss="a mark for an operation, like +"
noun option gloss="a choice that can be set"
noun output gloss="what comes out of a program"
noun package gloss="files put together to be given as one"
noun parameter gloss="a named value a function takes"
noun parent gloss="a node above another"
noun parser gloss="code that reads text by a grammar"
noun platform gloss="the system a program runs on"
noun pointer gloss="a value that is an address"
noun port gloss="a numbered way into a host"
noun process gloss="a running program; steps in order"
noun program gloss="code that a computer runs"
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
noun screen gloss="what a computer shows things on"
noun script gloss="a short program"
noun section gloss="a part of a text or file"
noun sentence gloss="words that say a whole thought"
noun server gloss="a program that answers clients"
noun service gloss="work done for others; a program that serves"
noun session gloss="a time of work, with what it keeps"
noun setting gloss="an option and its value"
noun signal gloss="a sign sent to a process"
noun slot gloss="a place for one value"
noun socket gloss="one end of a connection"
noun source gloss="where something comes from; code as written"
noun stack gloss="items taken out in the reverse of the order put in"
noun standard gloss="an agreed way things must be"
noun state gloss="how things are at a time"
noun statement gloss="a sentence that says something is so; a step of code"
noun storage mass gloss="where data is kept"
noun stream gloss="data that comes one piece after another"
noun string gloss="text as a value"
noun structure gloss="how parts are put together"
noun style gloss="a way of writing or doing"
noun suite gloss="tests run together"
noun symbol gloss="a mark or name that stands for something"
noun syntax mass gloss="the rules of a language's form"
noun system gloss="parts that work together"
noun table gloss="data in rows and columns"
noun tag gloss="a short name put on something"
noun target gloss="what something is aimed at; what a build makes"
noun task gloss="a piece of work to do"
noun template gloss="a form to make others from"
noun term gloss="a word with a fixed meaning; a part of a meaning"
noun test gloss="a check that something works"
noun text mass gloss="written words"
noun thread gloss="one line of a program's work"
noun timer gloss="what says when a time has passed"
noun token gloss="one piece of text, as a reader takes it"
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
noun window gloss="a part of a screen with its own content"

# ---- doings
verb allocate gloss="give out memory or another resource"
verb append gloss="add at the end"
verb assign gloss="give a value to"
verb bind past=bound gloss="tie a name to a thing"
verb calculate gloss="find by working with numbers"
verb cancel gloss="stop before it is done"
verb clear gloss="make empty"
verb compile gloss="make code into a program"
verb compute gloss="calculate"
verb configure gloss="set the options of"
verb connect gloss="join"
verb convert gloss="change into another form"
verb debug double gloss="find and remove errors in"
verb declare gloss="say that a name exists, and what it is"
verb decode gloss="read from a code"
verb define gloss="say what something is"
verb delete gloss="remove for good"
verb detect gloss="find that something is there"
verb disable gloss="make not work"
verb display gloss="show on a screen"
verb edit gloss="change text or data"
verb empty gloss="take everything out of"
verb enable gloss="make work"
verb encode gloss="put into a code"
verb evaluate gloss="find the value of"
verb execute gloss="run"
verb exit gloss="leave; end a program"
verb export gloss="send out for use elsewhere"
verb extend gloss="make longer or larger"
verb extract gloss="take out"
verb fetch gloss="go and get"
verb filter gloss="keep only what matches"
verb flush gloss="write out what a buffer holds"
verb fold gloss="combine a list's items into one value, one at a time"
verb format double gloss="lay out in a format"
verb free gloss="give back memory or a resource"
verb generate gloss="make, by rules"
verb handle gloss="deal with"
verb hash gloss="make a hash of"
verb import gloss="bring in from elsewhere"
verb initialize gloss="set to a first value"
verb insert gloss="put in among others"
verb install gloss="put in place to be used"
verb iterate gloss="go through one by one"
verb kill gloss="end a process or thread at once"
verb join gloss="put together; connect"
verb link gloss="connect"
verb list gloss="say or show one after another"
verb load gloss="bring into memory"
verb lock gloss="keep others from using for a time"
verb log gloss="write in a log"
verb match gloss="fit a pattern; be the same as"
verb merge gloss="make one of two or more"
verb modify gloss="change"
verb name gloss="give a name to"
verb parse gloss="read by a grammar"
verb peek gloss="look at the top without taking it"
verb pop gloss="take off the top"
verb prepend gloss="add at the start"
verb print gloss="write out"
verb process gloss="do the steps of work on"
verb push gloss="put on the top"
verb query gloss="ask for data"
verb refresh gloss="make current again"
verb release gloss="let go of; give out a version"
verb reload gloss="load again"
verb rename gloss="give a new name to"
verb reset past=reset double gloss="set back to the first state"
verb resize gloss="change the size of"
verb resolve gloss="find what a name refers to; settle"
verb restart gloss="start again"
verb restore gloss="bring back as it was"
verb retry gloss="try again"
verb reverse gloss="put in the opposite order"
verb rewrite past=rewrote participle=rewritten gloss="write again"
verb scan gloss="read through"
verb search gloss="look for"
verb select gloss="choose"
verb shift gloss="move along"
verb skip gloss="pass over"
verb sort gloss="put in order"
verb split past=split gloss="make into parts"
verb store gloss="keep for later"
verb submit double gloss="give to be dealt with"
verb swap gloss="put each in the other's place"
verb trace gloss="follow step by step"
verb transform gloss="change the form of"
verb translate gloss="say in another language"
verb trim gloss="cut off the ends"
verb truncate gloss="cut short"
verb undo past=undid participle=undone gloss="make as before it was done"
verb unlock gloss="let others use again"
verb update gloss="make current"
verb validate gloss="check that it is valid"
verb verify gloss="check that it is true"
verb wrap gloss="put around; continue on the next line"

# ---- qualities
adj binary gloss="of two values; as bits"
adj busy gloss="in use; working"
adj dynamic gloss="changing as it runs"
adj empty gloss="holding nothing"
adj external gloss="outside"
adj global gloss="for all; everywhere in a program"
adj internal gloss="inside"
adj invalid gloss="not valid"
adj numeric gloss="of numbers"
adj optional gloss="that may be left out"
adj recursive gloss="that calls or contains itself"
adj remote gloss="far; on another host"
adj static gloss="fixed; not changing as it runs"
adj temporary gloss="for a short time"
adj unique gloss="the only one of its kind"
adj visible gloss="able to be seen"

# ---- circumstances
adv automatically gloss="by itself, without being told"
