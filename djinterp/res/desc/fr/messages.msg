# the engine's own sentences, in French, by the names desc_language.h
# gives them (D_DESC_MESSAGE_UNKNOWN_WORD is unknown-word), every one of
# them. %s is a word or a name, %lu a count. A value is the rest of its line;
# a quoted one ("...") keeps its spaces. A mark that French spaces (; : ? !)
# has its narrow no-break space before it, as the writer puts one.
#   A sentence that speaks to the one told has a line for each address
# after its plain one, vous's (DS140 B): "say-which.familiar" for tu,
# "say-which.infinitive" as instructions are written. "Vouliez-vous dire"
# asks, and an instruction does not, so it has no infinitive line.

unknown-word = Je ne connais pas le mot « %s ».
stopped      = Je n'ai pas pu lire au-delà de « %s »
ended        = La phrase s'est arrêtée trop tôt
expected     = " : j'attendais "
or           = " ou "
did-you-mean = "Vouliez-vous dire : "
did-you-mean.familiar = "Voulais-tu dire : "
question     = " ?"
ambiguous    = Cela se lit de %lu façons qui ne veulent pas dire la même chose ; dites-le autrement.
not-for      = Rien ici n'est pour la %s.
no-receiver  = Il n'y a personne à qui le transmettre.
could-not    = Le destinataire n'a pas pu le faire.
failed       = Le destinataire s'est arrêté sur une erreur.
noun         = un nom
name         = un nom propre
pronoun      = un pronom
verb         = un verbe
aux          = un auxiliaire
adj          = un adjectif
adv          = un adverbe
det          = un déterminant
prep         = une préposition
conj         = une conjonction
wh           = un mot interrogatif
filler       = un mot de remplissage
unit         = une unité
particle     = une particule
modal        = un modal
number       = un nombre
text         = un texte
word         = « %s »
read-as      = (j'ai lu : %s)
frame-not    = "« %s » ne prend pas "
frame-needs  = "« %s » demande "
frame-takes  = " ; il prend "
frame-obj    = un complément d'objet
frame-that   = "une proposition avec « que »"
frame-to     = "un verbe à l'infinitif"
frame-as     = "un nom avec « comme »"
about-ones   = Cela pourrait concerner %s ; dites lequel.
about-ones.familiar = Cela pourrait concerner %s ; dis lequel.
about-ones.infinitive = Cela pourrait concerner %s ; dire lequel.
say-which    = Je le fais à un seul à la fois ; dites lequel.
say-which.familiar = Je le fais à un seul à la fois ; dis lequel.
say-which.infinitive = Je le fais à un seul à la fois ; dire lequel.
frame-two    = deux compléments
frame-comp   = un adjectif
frame-ing    = "un verbe à l'infinitif"
