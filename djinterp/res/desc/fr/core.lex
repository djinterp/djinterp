# desc's core French lexicon (DS120): the words every module reads with in
# French, as core.lex is English's. Its closed classes are whole - every
# determiner, pronoun, preposition, conjunction, auxiliary and particle the
# core grammar reads - and its open classes are the words English's core
# lexicon has, each the French word for it. A word's sense is the English
# lemma it means (pile sense=stack), which is what the intermediate form
# says, so that a receiver reads French as it reads English; a word whose
# lemma is English's own needs none. One entry a line:
#     category lemma [flags] [features] [key=value]...
# (desc_lexicon.h has the categories, the flags and the keys.) A noun's
# gender is its feature, m or f; a form the rules give is not listed, one
# they do not give is (faire je=fais). An adjective said before the noun
# ("un grand nombre": bon, grand, petit, nouveau, premier...) is one the
# grammar's PRE names; any other is said after it. Its glosses are to come,
# from the review Sheet's French batch (DS122).

@domain core

# ==== closed classes ==========================================================

# ---- determiners: the grammar's DET and DETS read them as words, each in the
# gender and number of the noun it goes with; a determiner's form before a
# vowel is either gender's (l', cet)
det le f=la plural=les fplural=les el=l' function sense=the
det un f=une function sense=a
det ce f=cette plural=ces fplural=ces el=cet function sense=this
det chaque function sense=every
det tout f=toute plural=tous fplural=toutes function sense=all
det quelque plural=quelques fplural=quelques function sense=some
det aucun f=aucune function sense=no
det plusieurs plural=plusieurs fplural=plusieurs function sense=several
det autre plural=autres fplural=autres function sense=other
det mon f=ma plural=mes fplural=mes el=mon function sense=my
det ton f=ta plural=tes fplural=tes el=ton function sense=your
det son f=sa plural=ses fplural=ses el=son function sense=its
det notre plural=nos fplural=nos function sense=our
det votre plural=vos fplural=vos function sense=your
det leur plural=leurs fplural=leurs function sense=their
det quel f=quelle plural=quels fplural=quelles function sense=which
det assez function sense=enough
det beaucoup function sense=many
# chacun, read before "de" as beaucoup is (DS155 A), in the gender of what it
# is of: "chacune des piles"
det chacun f=chacune plural=chacun fplural=chacune function sense=each
det peu function sense=few

# ---- pronouns: each its person and number, and its forms: its subject's in
# each gender, its object's, its stressed form (moi), its forms before a
# vowel (j', m', l'), its reflexive, the subject's own of a verb said with
# it (me, se: DS170 A), and its form of one given to (lui, leur: DS168 A).
# "vous" is listed before "tu", so that
# you is written polite, and tu where a style is familiar (DS123 B); "on" is
# we, read and never written; and "il" and "elle" are read as it, and
# written for English's he and she too, by a line of each (say; DS191 A).
# One that says a person, as a noun may, says person: what is at one is chez
# it, "chez moi", "chez l'utilisateur" (DS221 A).
# One a question puts after its verb and a hyphen says clitic ("empile-t-il",
# DS189 A), which "quelqu'un" and "cela" do not
pronoun je 1.sg clitic person acc=me disj=moi el=j' accel=m' refl=me reflel=m' dat=me datel=m' sense=I
pronoun vous 2.pl clitic person acc=vous disj=vous refl=vous dat=vous sense=you
pronoun tu 2.sg familiar clitic person acc=te disj=toi accel=t' refl=te reflel=t' dat=te datel=t' sense=you
pronoun il 3.sg clitic f=elle acc=le facc=la disj=lui fdisj=elle accel=l' refl=se frefl=se reflel=s' dat=lui sense=it
pronoun nous 1.pl clitic person acc=nous disj=nous refl=nous dat=nous sense=we
pronoun on 3.sg clitic person disj=soi refl=se reflel=s' sense=we
pronoun ils 3.pl clitic person f=elles acc=les facc=les disj=eux fdisj=elles refl=se frefl=se reflel=s' dat=leur sense=they
pronoun il 3.sg clitic person acc=le disj=lui accel=l' refl=se reflel=s' dat=lui sense=he say
pronoun elle 3.sg.f clitic person f=elle acc=la facc=la disj=elle fdisj=elle accel=l' refl=se frefl=se reflel=s' dat=lui sense=she say
pronoun ceci 3.sg sense=this
pronoun cela 3.sg sense=that
pronoun ça 3.sg sense=that
pronoun "quelque chose" 3.sg sense=something
pronoun "quelque chose" 3.sg sense=anything say
pronoun quelqu'un 3.sg person sense=someone
pronoun quelqu'un 3.sg person sense=anyone say
pronoun "tout le monde" 3.sg person sense=everyone
pronoun tout 3.sg sense=everything say

# ---- question words
wh que el=qu' sense=what
wh quoi sense=what
wh qui sense=who
wh où sense=where
wh quand sense=when
wh pourquoi sense=why
wh comment sense=how
wh combien sense=how-many
wh lequel f=laquelle sense=which

# ---- prepositions: each the English one it means; "de" and "à" the ones
# French joins with "le" and "les" (du, au, des, aux)
prep à sense=to
prep de el=d' sense=from
prep sur sense=on
prep sous sense=under
prep dans sense=in
prep en sense=in
prep avec sense=with
prep sans sense=without
prep pour sense=for
prep par sense=by
prep entre sense=between
prep parmi sense=among
prep vers sense=toward
prep chez sense=at
prep contre sense=against
prep avant sense=before
prep après sense=after
prep pendant sense=during
prep depuis sense=since
prep jusque el=jusqu' sense=until
prep devant sense=before
prep derrière sense=behind
prep près sense=near
prep loin sense=far
prep hors sense=out
prep sauf sense=except
prep comme sense=as
prep selon sense=like
prep autour sense=around

# ---- conjunctions
conj et sense=and
conj ou sense=or
conj mais sense=but
conj ni sense=nor
conj si sense=if
conj quand sense=when
conj lorsque el=lorsqu' sense=when
conj puisque el=puisqu' sense=since
conj que el=qu' sense=that
conj sinon sense=unless
conj "pendant que" sense=while
conj "bien que" sense=although
conj "à moins que" sense=unless
conj "avant que" sense=before
conj "après que" sense=after
conj alors sense=then
conj puis sense=then
conj ensuite sense=after
conj donc sense=so

# ---- particles: words the grammar reads by themselves
particle ne el=n' sense=not
particle pas sense=not
particle jamais sense=never
particle oui sense=yes
particle non sense=no
particle si sense=yes
particle très sense=very
particle toujours sense=always
particle souvent sense=often
particle parfois sense=sometimes
particle rarement sense=rarely
particle seulement sense=only
particle merci sense=thanks
particle bonjour sense=hello
particle salut sense=hi
particle "au revoir" sense=goodbye
particle ok sense=ok
particle bien sense=well
particle plus sense=more
particle moins sense=less
particle voici sense=here
particle parce function
particle plaît function
particle y function
particle accord function
prep "à travers" sense=through
particle voilà sense=there

# ---- the words of a sum (desc_calc.c): each names in its sense the operator
# it is, as English's do; and the nouns that say a part of it grouped, "2 plus
# le produit de 3 et 4" (DS198 A)
op plus sense=+
op moins sense=-
op fois sense=*
op "multiplié par" sense=*
op "divisé par" sense=/
op modulo sense=%
op puissance sense=^
op "la somme de" sense=sum
op "la différence entre" sense=difference
op "le produit de" sense=product
op "le quotient de" sense=quotient
op "l'opposé de" sense=negation
op "la quantité" sense=quantity
op et sense=and
op + sense=+
op - sense=-
op * sense=*
op / sense=/
op ^ sense=^

# ---- auxiliaries: être and avoir, each every form; "faire" is a verb
aux être je=suis tu=es il=est nous=sommes vous=êtes ils=sont ije=étais itu=étais iil=était inous=étions ivous=étiez iils=étaient fje=serai imptu=sois impnous=soyons impvous=soyez participle=été participlef=été participles=été participlefs=été ger=étant sje=sois stu=sois sil=soit snous=soyons svous=soyez sils=soient sense=be
aux avoir je=ai tu=as il=a nous=avons vous=avez ils=ont fje=aurai imptu=aie impnous=ayons impvous=ayez participle=eu ger=ayant sje=aie stu=aies sil=ait snous=ayons svous=ayez sils=aient sense=have

# ---- modals: pouvoir (can, and could in its conditional) and devoir (must,
# and should), verbs that the grammar's MOD reads before an infinitive
verb pouvoir state je=peux tu=peux il=peut nous=pouvons vous=pouvez ils=peuvent fje=pourrai participle=pu ger=pouvant sje=puisse snous=puissions sense=can frame="obj?"
verb devoir state je=dois tu=dois il=doit nous=devons vous=devez ils=doivent fje=devrai participle=dû participlef=due participles=dus participlefs=dues sense=must frame="obj? to>to"

# ---- fillers: words a sentence can lose and mean the same
filler juste sense=just

# ---- things

noun personne f person sense=person
noun corps m invariant sense=body
noun chose f sense=thing
noun sorte f sense=kind
noun partie f sense=part
noun mot m sense=word
noun temps m invariant sense=time
noun moment m
noun endroit m sense=place
noun côté m sense=side
noun façon f sense=way
noun action f
noun quantité f sense=amount
noun réponse f sense=answer
noun zone f sense=area
noun essai m sense=attempt
noun base f
noun début m sense=beginning
noun sang m sense=blood
noun fond m sense=bottom
noun boîte f sense=box
noun cas m invariant sense=case
noun cause f
noun centre m sense=center
noun chance f
noun changement m sense=change
noun enfant m person sense=child
noun choix m sense=choice
noun couleur f sense=color
noun condition f
noun contrôle m sense=control
noun copie f sense=copy
noun coût m sense=cost
noun jour m sense=day
noun décision f sense=decision
noun profondeur f sense=depth
noun détail m sense=detail
noun différence f sense=difference
noun direction f
noun distance f
noun bord m sense=edge
noun effet m sense=effect
noun fin f sense=end
noun exemple m sense=example
noun fait m sense=fact
noun sentiment m sense=feeling
noun forme f sense=form
noun ami m person sense=friend
noun avant m sense=front
noun but m sense=goal
noun groupe m sense=group
noun moitié f sense=half
noun main f sense=hand
noun hauteur f aspirate sense=height
noun aide f sense=help
noun histoire f sense=history
noun heure f sense=hour
noun idée f sense=idea
noun information f
noun souci m sense=issue
noun emploi m sense=job
noun connaissance f sense=knowledge
noun niveau m sense=level
noun vie f sense=life
noun lumière f sense=light
noun limite f sense=limit
noun liste f sense=list
noun homme m person sense=man
noun sens m invariant sense=meaning
noun mesure f sense=measure
noun milieu m sense=middle
noun esprit m sense=mind
noun minute f
noun faute f sense=mistake
noun mois m invariant sense=month
noun nom m sense=name
noun besoin m sense=need
noun nuit f sense=night
noun note f
noun nombre m sense=number
noun objet m sense=object
noun ordre m sense=order
noun propriétaire m sense=owner
noun page f
noun paire f sense=pair
noun chemin m sense=path
noun motif m sense=pattern
noun période f sense=period
noun image f sense=picture
noun morceau m sense=piece
noun plan m
noun point m
noun position f
noun puissance f sense=power
noun problème m sense=problem
noun objectif m sense=purpose
noun question f
noun taux m invariant sense=rate
noun raison f sense=reason
noun relation f
noun rapport m sense=report
noun reste m sense=rest
noun résultat m sense=result
noun rôle m sense=role
noun salle f sense=room
noun règle f sense=rule
noun sécurité f sense=safety
noun signification f sense=sense
noun figure f sense=shape
noun signe m sense=sign
noun taille f sense=size
noun situation f
noun ciel m plural=cieux sense=sky
noun son m sense=sound
noun espace m sense=space
noun départ m sense=start
noun étape f sense=step
noun sujet m sense=subject
noun succès m invariant sense=success
noun équipe f sense=team
noun pensée f sense=thought
noun total m
noun vérité f sense=truth
noun tour m sense=turn
noun usage m sense=use
noun vue f sense=view
noun semaine f sense=week
noun ensemble m sense=whole
noun femme f person sense=woman
noun travail m sense=work
noun monde m sense=world
noun an m sense=year

# ---- doings: a verb of the third group, or one whose stem changes,
# lists its present, its future's je, its participle and what else the
# rules cannot make, but an -é?er, -oyer or -uyer verb's, which they make
# (gère, renvoie; DS176 A), but for a future of its own (renverrai); one
# said with its subject's own pronoun says se=yes, "vous vous rappelez", or
# se=intr where only without an object, "vous vous préparez", "vous
# préparez la pile" (DS170 A); and one whose object, with an infinitive, is
# one given to says obj=to, "vous lui permettez d'empiler 5", where aider's
# is its object, "vous l'aidez à empiler 5" (DS168 A)

verb penser state sense=think frame="that? about>about like>like"
verb savoir state je=sais tu=sais il=sait nous=savons vous=savez ils=savent fje=saurai participle=su imptu=sache impnous=sachons impvous=sachez ger=sachant sje=sache snous=sachions sense=know frame="that? from>from" frame="to? from>from" frame="obj as? from>from" refuses="in on under behind near between among around with without"
verb vouloir state je=veux tu=veux il=veut nous=voulons vous=voulez ils=veulent fje=voudrai participle=voulu imptu=veuille impnous=veuillons impvous=veuillez sje=veuille sense=want frame="obj to? from>from" frame="obj? to from>from"
verb sentir je=sens tu=sens il=sent nous=sentons vous=sentez ils=sentent participle=senti sense=feel frame="obj? against>against through>through" frame="that? against>against through>through"
verb voir je=vois tu=vois il=voit nous=voyons vous=voyez ils=voient fje=verrai participle=vu sense=see frame="that? from>from" frame="obj as? from>from" frame="obj to" to=bare
verb entendre sense=hear frame="obj? from>from" frame="that? from>from" frame="obj to" to=bare
verb dire je=dis tu=dis il=dit nous=disons vous=dites ils=disent participle=dit sense=say frame="obj about>about" frame="that about>about" frame="to about>about" refuses="until since for" to=de
# dire is tell too, a second line of its lemma, of one told, its object
# one given to (obj=to): what one is told to do, "dites-lui d'arrêter", or
# that something is so, "vous lui dites que la pile est vide", or a thing
# told to one, "vous m'avez dit la réponse", each with the one told, which
# say's frames take none of; raconter is a story's (DS181 A)
verb dire je=dis tu=dis il=dit nous=disons vous=dites ils=disent participle=dit sense=tell frame="obj to about>about" frame="obj that about>about" frame="obj to>to! about>about" refuses="until since for" to=de obj=to
verb faire je=fais tu=fais il=fait nous=faisons vous=faites ils=font fje=ferai participle=fait sje=fasse snous=fassions sense=do frame="obj about>about to>to"
# what one makes another do or be, and what one lets it (DS207 A): faire
# before an infinitive, its doer after it by the grammar's own lines ("faites
# arrêter le programme", "faites empiler 5 au programme"); rendre before an
# adjective, "rendez la pile vide"; laisser, let, before an infinitive said
# after its object (to=bare: "laissez le programme empiler 5"), and leave,
# after quitter, below, which takes no adjective: "laissez la pile vide"
verb faire je=fais tu=fais il=fait nous=faisons vous=faites ils=font fje=ferai participle=fait sje=fasse snous=fassions sense=make frame="obj to" refuses="until since for" to=bare
verb rendre sense=make frame="obj comp" refuses="until since for"
verb laisser sense=let frame="obj to" refuses="until since for" to=bare
verb arriver unaccusative sense=happen frame=to>to refuses="until since for"
verb déplacer sense=move frame="obj? across>across along>along beyond>beyond down>down from>from into>into off>off onto>onto out>out over>over past>past through>through to>to toward>toward up>up in>into on>onto"
verb vivre je=vis tu=vis il=vit nous=vivons vous=vivez ils=vivent participle=vécu sense=live frame="beyond>beyond like>like off>off through>through"
verb mourir unaccusative je=meurs tu=meurs il=meurt nous=mourons vous=mourez ils=meurent fje=mourrai participle=mort sense=die frame=from>from refuses="until since for"
verb toucher sense=touch frame="obj against>against to>to" refuses=since
verb avoir state je=ai tu=as il=a nous=avons vous=avez ils=ont fje=aurai imptu=aie impnous=ayons impvous=ayez participle=eu ger=ayant sje=aie stu=aies sil=ait snous=ayons svous=ayez sils=aient sense=have frame=obj frame=to to=à
verb posséder state sense=possess frame=obj
verb absorber sense=absorb frame="obj from>from into>into through>through in>into"
verb accepter sense=accept frame="obj as? from>from" frame="that from>from" refuses="until since for"
verb ajouter sense=add frame="that? into>into onto>onto to>to in>into on>onto" frame="obj as? into>into onto>onto to>to in>into on>onto" refuses="until since for"
verb convenir je=conviens tu=conviens il=convient nous=convenons vous=convenez ils=conviennent fje=conviendrai participle=convenu sense=agree frame="that? about>about to>to" frame="to? about>about to>to" refuses="until since for" to=de
verb permettre je=permets tu=permets il=permet nous=permettons vous=permettez ils=permettent participle=permis participles=permis sense=allow frame="obj to? into>into through>through in>into" frame="that into>into through>through in>into" to=de obj=to
verb autoriser sense=allow frame="obj to?" to=à
verb répondre sense=answer frame=obj? frame=that? refuses="until since for"
verb apparaître unaccusative je=apparais tu=apparais il=apparaît nous=apparaissons vous=apparaissez ils=apparaissent fje=apparaîtrai participle=apparu sense=appear frame="from>from to>to" frame="as? from>from to>to" refuses="until since for"
verb arranger sense=arrange frame="obj along>along by>by into>into" frame="that along>along into>into" frame="along>along into>into" refuses="until since for"
verb appliquer sense=apply frame="obj? onto>onto to>to on>onto" refuses="until since for"
verb demander sense=ask frame="that? about>about" frame="obj? to? about>about" refuses="until since for" to=de obj=to
verb supposer sense=assume frame=obj frame=that
verb devenir unaccusative je=deviens tu=deviens il=devient nous=devenons vous=devenez ils=deviennent fje=deviendrai participle=devenu sense=become frame=obj refuses="until since for"
verb commencer sense=begin frame=obj? frame=to? frame=ing refuses="until since for" to=à
verb commencer say sense=start frame=to? frame=ing refuses="until since for" to=à
verb croire state je=crois tu=crois il=croit nous=croyons vous=croyez ils=croient participle=cru sense=believe frame="obj? about>about" frame="that? about>about" refuses="in on under behind near between among around with without"
verb casser sense=break frame="obj? into>into off>off in>into" refuses="until since for"
verb apporter sense=bring frame="obj across>across along>along down>down from>from into>into onto>onto out>out over>over past>past through>through to>to toward>toward up>up in>into on>onto" refuses="until since for"
verb construire je=construis tu=construis il=construit nous=construisons vous=construisez ils=construisent participle=construit sense=build frame="obj? for>for from>from into>into in>into"
verb porter sense=carry frame="obj across>across along>along down>down from>from into>into onto>onto out>out over>over past>past through>through to>to toward>toward up>up in>into on>onto"
verb causer sense=cause frame=obj refuses="until since for"
verb changer sense=change frame="obj? from>from into>into to>to" refuses="until since for"
verb vérifier sense=check frame="obj? against>against" frame="that? against>against"
verb choisir sense=choose frame="to? from>from over>over" frame="obj as? for>for from>from over>over" refuses="until since for" to=de
verb fermer sense=close frame=obj? refuses="until since for"
verb collationner sense=collate frame="obj from>from into>into"
verb venir unaccusative je=viens tu=viens il=vient nous=venons vous=venez ils=viennent fje=viendrai participle=venu sense=come frame="to? across>across along>along beyond>beyond down>down from>from into>into off>off onto>onto out>out over>over past>past through>through to>to toward>toward up>up in>into" refuses="until since for"
verb combiner sense=combine frame="obj? into>into" refuses="until since for"
verb comparer sense=compare frame="obj? against>against to>to"
verb compléter sense=complete frame=obj? refuses="until since for"
verb considérer sense=consider frame="obj as?" frame=that
verb contenir state je=contiens tu=contiens il=contient nous=contenons vous=contenez ils=contiennent fje=contiendrai participle=contenu sense=contain frame=obj refuses="at on under behind near between among around with without"
verb continuer sense=continue frame="obj? along>along beyond>beyond into>into past>past through>through" frame="to? along>along beyond>beyond into>into past>past through>through" frame=ing to=à
verb continuer say sense=keep frame=ing to=à
verb maîtriser sense=control frame="obj from>from"
verb copier sense=copy frame="obj from>from into>into onto>onto over>over to>to in>into on>onto" refuses="until since for"
verb compter sense=count frame="obj? as? against>against toward>toward"
verb créer sense=create frame="obj from>from" refuses="until since for"
verb couper sense=cut frame="obj? from>from into>into off>off in>into" refuses="until since for"
verb décider sense=decide frame=obj? frame=that? frame=to? refuses="until since for" to=de
verb délimiter sense=delineate frame=obj refuses="until since for"
verb décrire je=décris tu=décris il=décrit nous=décrivons vous=décrivez ils=décrivent participle=décrit sense=describe frame="obj as? to>to"
verb diviser sense=divide frame="obj? from>from into>into in>into" refuses="until since for"
verb dessiner sense=draw frame="obj? across>across along>along down>down from>from into>into onto>onto through>through to>to toward>toward up>up"
verb lâcher sense=drop frame="obj? down>down from>from into>into off>off onto>onto over>over through>through to>to in>into on>onto" refuses="until since for"
verb terminer sense=end frame=obj? refuses="until since for"
verb entrer unaccusative sense=enter frame="obj? into>into in>into" frame="obj as? into>into in>into" refuses="until since for"
verb expliquer sense=explain frame="obj? to>to" frame="that? to>to"
verb échouer sense=fail frame=obj? frame=to? refuses="until since for" to=à
verb tomber unaccusative sense=fall frame="against>against down>down from>from into>into off>off onto>onto out>out over>over past>past through>through to>to toward>toward in>into on>onto" refuses="until since for"
verb remplir sense=fill frame=obj?
verb trouver sense=find frame="obj for>for" frame=that frame="obj comp" refuses="until since for"
verb finir sense=finish frame=obj? frame=ing refuses="until since for" to=de
verb réparer sense=fix frame="obj onto>onto to>to on>onto" refuses="until since for"
verb suivre je=suis tu=suis il=suit nous=suivons vous=suivez ils=suivent participle=suivi sense=follow frame="obj? across>across along>along down>down into>into through>through to>to toward>toward up>up"
verb oublier sense=forget frame=obj? frame=that? frame=to? refuses="until since for" to=de
verb donner sense=give frame="obj as? to>to" refuses="until since for"
verb aller unaccusative je=vais tu=vas il=va nous=allons vous=allez ils=vont fje=irai imptu=va sje=aille sense=go frame="to? across>across along>along beyond>beyond down>down from>from into>into off>off onto>onto out>out over>over past>past through>through to>to toward>toward up>up in>into on>onto" frame="as? across>across along>along beyond>beyond down>down from>from into>into off>off onto>onto out>out over>over past>past through>through to>to toward>toward up>up in>into on>onto"
verb grandir sense=grow frame="obj? from>from into>into"
verb détester state sense=hate frame=obj frame=that frame=to frame=ing refuses="in on under behind near between among around with without"
verb aider sense=help frame="obj? to?" to=à
verb cacher sense=hide frame="obj? from>from" refuses="until since for"
verb tenir state je=tiens tu=tiens il=tient nous=tenons vous=tenez ils=tiennent fje=tiendrai participle=tenu sense=hold frame="obj? against>against over>over to>to"
verb espérer state sense=hope frame=that? frame=to? refuses="in on under behind near between among around with without"
verb ignorer sense=ignore frame=obj
verb inclure state je=inclus tu=inclus il=inclut nous=incluons vous=incluez ils=incluent participle=inclus participles=inclus participlef=incluse participlefs=incluses sense=include frame="obj as?"
verb augmenter sense=increase frame="obj? from>from to>to"
verb garder sense=keep frame="obj? for>for from>from off>off" frame="obj as? from>from off>off" frame="obj comp"
verb apprendre je=apprends tu=apprends il=apprend nous=apprenons vous=apprenez ils=apprennent participle=appris participles=appris sense=learn frame="obj? from>from" frame="that? from>from" frame="to? from>from" to=à
verb quitter sense=leave frame="obj? off>off to>to" frame="obj as? off>off to>to" refuses=since
verb laisser sense=leave frame=obj? frame="obj comp" refuses=since
verb aimer state sense=like frame=obj frame=that frame=to frame=ing refuses="in on under behind near between among around with without"
verb apprécier sense=enjoy frame=obj frame=ing refuses=between to=de
verb limiter sense=limit frame="obj to>to" refuses=since
verb écouter sense=listen frame=to>to
verb regarder sense=look frame="across>across along>along beyond>beyond down>down from>from into>into like>like out>out over>over past>past through>through to>to toward>toward up>up at>to"
verb adorer state sense=love frame=obj frame=that frame=to frame=ing refuses="in on under behind near between among around with without"
verb perdre sense=lose frame="obj? from>from to>to" refuses="until since for"
verb fabriquer sense=make frame="obj for>for from>from into>into" refuses="until since for"
verb signifier state sense=mean frame="obj as? to>to" frame="that to>to" frame="obj? to>to" refuses="in on under behind near between among around with without"
verb mesurer sense=measure frame="obj? against>against from>from to>to"
verb rencontrer sense=meet frame=obj? refuses="until since for"
verb manquer sense=miss frame=obj?
verb nécessiter state sense=need frame="obj from>from" frame="to from>from" to=de
verb noter sense=note frame=obj frame=that refuses="until since for"
verb remarquer sense=notice frame=obj? frame=that? refuses="until since for"
verb offrir je=offre tu=offres il=offre nous=offrons vous=offrez ils=offrent participle=offert imptu=offre sense=offer frame="obj as? to>to" frame="to to>to" refuses="until since for" to=de
verb ouvrir je=ouvre tu=ouvres il=ouvre nous=ouvrons vous=ouvrez ils=ouvrent participle=ouvert imptu=ouvre sense=open frame="obj? to>to" refuses="until since for"
verb commander sense=order frame="that? from>from" frame="obj to? from>from" refuses="until since for" to=de obj=to
verb détenir state sense=own frame=obj refuses="in on under behind near between among around with without"
verb passer unaccusative sense=pass frame="obj? as? across>across along>along down>down from>from over>over past>past through>through to>to up>up" refuses="until since for"
verb payer sense=pay frame="obj? from>from into>into to>to" refuses="until since for"
verb prendre je=prends tu=prends il=prend nous=prenons vous=prenez ils=prennent participle=pris participles=pris sense=pick frame="obj? for>for from>from off>off over>over" frame="obj as? from>from off>off over>over" refuses="until since for"
verb placer sense=place frame="obj across>across against>against along>along into>into onto>onto over>over in>into on>onto" refuses="until since for"
verb prévoir je=prévois tu=prévois il=prévoit nous=prévoyons vous=prévoyez ils=prévoient fje=prévoirai participle=prévu sense=plan frame=obj? frame=to? to=de
verb indiquer sense=point frame="obj? down>down to>to toward>toward up>up at>to" refuses="until since for"
verb préférer state sense=prefer frame="obj to>to" frame="to to>to" frame=ing refuses="in on under behind near between among around with without"
verb préparer sense=prepare frame="obj? to?" to=à se=intr
verb empêcher sense=prevent frame=obj refuses="until since for"
verb produire je=produis tu=produis il=produit nous=produisons vous=produisez ils=produisent participle=produit sense=produce frame="obj from>from" refuses="until since for"
verb protéger sense=protect frame="obj against>against from>from"
verb fournir sense=provide frame="obj as? to>to" refuses="until since for"
verb tirer sense=pull frame="obj? across>across along>along down>down from>from into>into off>off onto>onto out>out over>over past>past through>through to>to toward>toward up>up in>into on>onto"
verb mettre je=mets tu=mets il=met nous=mettons vous=mettez ils=mettent participle=mis participles=mis sense=put frame="obj across>across against>against along>along down>down into>into onto>onto over>over through>through to>to in>into on>onto" refuses="until since for"
verb poser sense=put frame="obj across>across against>against along>along down>down into>into onto>onto over>over through>through to>to in>into on>onto" refuses="until since for"
verb atteindre je=atteins tu=atteins il=atteint nous=atteignons vous=atteignez ils=atteignent participle=atteint sense=reach frame=obj? refuses="until since for"
verb lire je=lis tu=lis il=lit nous=lisons vous=lisez ils=lisent participle=lu sense=read frame="that? from>from into>into to>to" frame="obj as? from>from into>into to>to"
verb obtenir je=obtiens tu=obtiens il=obtient nous=obtenons vous=obtenez ils=obtiennent fje=obtiendrai participle=obtenu sje=obtienne snous=obtenions svous=obteniez sils=obtiennent sense=get frame="obj for>for from>from" refuses="until since"
verb recevoir je=reçois tu=reçois il=reçoit nous=recevons vous=recevez ils=reçoivent fje=recevrai participle=reçu sense=receive frame="obj from>from" refuses="until since for"
verb enregistrer sense=record frame="that? from>from into>into onto>onto to>to in>into on>onto" frame="obj as? from>from into>into onto>onto to>to in>into on>onto"
verb réduire je=réduis tu=réduis il=réduit nous=réduisons vous=réduisez ils=réduisent participle=réduit sense=reduce frame="obj? from>from to>to" refuses="until since for"
verb renvoyer fje=renverrai sense=refer frame="obj? to>to" refuses="until since for"
verb rester unaccusative state sense=remain frame=as?
verb rappeler je=rappelle tu=rappelles il=rappelle ils=rappellent fje=rappellerai imptu=rappelle sense=remember frame="that? from>from" frame="to? from>from" frame="obj as? from>from" refuses="in on under behind near between among around with without" to=de se=yes
verb enlever je=enlève tu=enlèves il=enlève ils=enlèvent fje=enlèverai imptu=enlève sense=remove frame="obj from>from" refuses="until since for"
verb répéter sense=repeat frame="obj? to>to" frame="that? to>to"
verb remplacer sense=replace frame=obj refuses="until since for"
verb signaler sense=report frame="that? to>to" frame="obj as? to>to" refuses="until since for"
verb exiger sense=require frame="obj from>from" frame="that from>from" refuses="in on under behind near between among around with without"
verb rendre sense=return frame="obj? from>from to>to" frame="obj as? from>from to>to" refuses="until since for"
verb courir je=cours tu=cours il=court nous=courons vous=courez ils=courent fje=courrai participle=couru sense=run frame="obj? as? across>across along>along down>down from>from into>into off>off over>over past>past through>through to>to toward>toward up>up"
verb sauvegarder sense=save frame="obj? for>for from>from into>into onto>onto to>to in>into on>onto" frame="obj as? from>from into>into onto>onto to>to in>into on>onto" refuses=since
verb paraître state je=parais tu=parais il=paraît nous=paraissons vous=paraissez ils=paraissent fje=paraîtrai participle=paru sense=seem frame="to like>like" frame=like>like! refuses="in on under behind near between among around with without"
verb envoyer fje=enverrai sense=send frame="obj as? across>across along>along down>down from>from into>into onto>onto out>out over>over through>through to>to toward>toward up>up in>into on>onto" refuses="until since for"
verb servir je=sers tu=sers il=sert nous=servons vous=servez ils=servent participle=servi sense=serve frame="obj? as? from>from to>to"
verb régler sense=set frame="obj into>into onto>onto to>to in>into on>onto" frame="obj as? into>into onto>onto to>to in>into on>onto" refuses="until since for"
verb montrer sense=show frame="obj? that? to>to" frame="obj as? to>to" refuses="until since for"
verb parler sense=speak frame="obj? to>to from>about"
verb dépenser sense=spend frame="obj? from>from"
verb figurer sense=stand frame="obj? against>against" frame="as? against>against"
verb démarrer sense=start frame="obj? from>from" frame=from>from refuses="until since for"
verb demeurer state sense=stay frame="beyond>beyond off>off past>past" frame="as? beyond>beyond off>off past>past"
verb arrêter sense=stop frame=obj? frame=to refuses="until since for" to=pour se=intr
verb arrêter sense=stop frame=ing refuses="until since for" to=de
verb subdiviser sense=subdivide frame="obj? into>into in>into" refuses="until since for"
verb suggérer sense=suggest frame="obj as? to>to" frame="that to>to" refuses="until since for"
verb soutenir sense=support frame=obj
verb présumer sense=suppose frame=obj frame=that refuses="in on under behind near between among around with without"
verb emporter sense=take frame="obj as? across>across along>along down>down from>from into>into off>off onto>onto out>out over>over past>past through>through to>to toward>toward up>up in>into on>onto" refuses="until since for"
verb discuter sense=talk frame="about>about like>like through>through to>to"
verb enseigner sense=teach frame="obj? that? about>about to>to" frame="obj to? about>about to>to" to=à obj=to
verb raconter sense=tell frame="obj? about>about from>from to>to" frame="obj that? about>about from>from to>to" frame="obj about>about from>from to>to" refuses="until since for"
verb tester sense=test frame="obj? against>against" frame="that? against>against"
verb jeter je=jette tu=jettes il=jette ils=jettent fje=jetterai imptu=jette sense=throw frame="obj? across>across along>along down>down from>from into>into off>off onto>onto out>out over>over past>past through>through to>to toward>toward up>up at>to in>into on>onto" refuses="until since for"
verb essayer sense=try frame=obj? frame=to? frame=ing to=de
verb tourner sense=turn frame="obj? from>from into>into to>to toward>toward" refuses="until since for"
verb comprendre je=comprends tu=comprends il=comprend nous=comprenons vous=comprenez ils=comprennent participle=compris participles=compris sense=understand frame=that? frame="obj as?" refuses="in on under behind near between among around with without"
verb utiliser sense=use frame=obj frame="obj as?"
verb attendre sense=wait frame=to? to=de
verb observer sense=watch frame="obj? from>from" frame="obj to" to=bare
verb gagner sense=win frame="obj? from>from" refuses="until since for"
verb souhaiter state sense=wish frame=that? frame=obj? frame=to refuses="in on under behind near between among around with without"
verb demander sense=wonder frame=that? refuses=between se=yes
verb interroger sense=wonder frame=on>about refuses=between se=yes
verb travailler sense=work frame="obj? down>down like>like past>past through>through toward>toward up>up" frame="as? down>down like>like past>past through>through toward>toward up>up"
verb écrire je=écris tu=écris il=écrit nous=écrivons vous=écrivez ils=écrivent participle=écrit sense=write frame="that? from>from into>into onto>onto over>over to>to in>into on>onto" frame="obj as? from>from into>into onto>onto over>over to>to in>into on>onto"

# ---- qualities

adj bon sense=good
adj mauvais sense=bad
adj grand sense=big
adj petit sense=small
adj vrai sense=true
adj même sense=same
adj autre sense=other
adj propre sense=own
adj long f=longue
adj court sense=short
adj lointain sense=far
adj proche sense=near
adj capable sense=able
adj actif sense=active
adj disponible sense=available
adj basique sense=basic
adj noir sense=black
adj bleu sense=blue
adj certain
adj clair sense=clear
adj commun sense=common
adj complet f=complète sense=complete
adj correct
adj courant sense=current
adj profond sense=deep
adj différent sense=different
adj difficile sense=difficult
adj direct
adj précoce sense=early
adj facile sense=easy
adj égal sense=equal
adj supérieur sense=greater
adj inférieur sense=lesser
adj exact
adj faux f=fausse sense=false
adj rapide sense=fast
adj final
adj fin sense=fine
adj premier sense=first
adj libre sense=free
adj plein sense=full
adj général sense=general
adj énorme sense=great
adj vert sense=green
adj heureux sense=happy
adj dur sense=hard
adj lourd sense=heavy
adj haut aspirate sense=high
adj important
adj large
adj dernier sense=last
adj tardif sense=late
adj local
adj bas f=basse sense=low
adj principal sense=main
adj nécessaire sense=necessary
adj nouveau f=nouvelle plural=nouveaux fplural=nouvelles el=nouvel sense=new
adj prochain sense=next
adj normal
adj vieux f=vieille plural=vieux fplural=vieilles el=vieil sense=old
adj ouvert sense=open
adj possible
adj précédent sense=previous
adj privé sense=private
adj public f=publique
adj prompt sense=quick
adj prêt sense=ready
adj réel f=réelle sense=real
adj récent sense=recent
adj rouge sense=red
adj sûr sense=safe
adj second
adj séparé sense=separate
adj semblable sense=similar
adj simple
adj seul sense=single
adj lent sense=slow
adj désolé sense=sorry
adj spécial sense=special
adj fort sense=strong
adj assuré sense=sure
adj élevé sense=tall
adj troisième sense=third
adj deuxième sense=second
adj inconnu sense=unknown
adj utile sense=useful
adj habituel f=habituelle sense=usual
adj valable sense=valid
adj blanc f=blanche sense=white
adj entier f=entière sense=whole
adj erroné sense=wrong
adj jaune sense=yellow
adj binaire sense=binary
adj occupé sense=busy
adj dynamique sense=dynamic
adj vide sense=empty
adj externe sense=external
adj global
adj interne sense=internal
adj invalide sense=invalid
adj numérique sense=numeric
adj facultatif sense=optional
adj récursif sense=recursive
adj distant sense=remote
adj statique sense=static
adj temporaire sense=temporary
adj unique
adj visible

# ---- circumstances, said after the verb and what it takes ("empilez 5
# maintenant")

adv maintenant sense=now
adv ici sense=here
adv "de nouveau" sense=again
adv "d'abord" sense=first
adv "en dernier" sense=last
adv ensuite sense=next
adv aussi sense=also
adv déjà sense=already
adv "en arrière" sense=back
adv soigneusement sense=carefully
adv correctement sense=correctly
adv directement sense=directly
adv partout sense=everywhere
adv immédiatement sense=immediately
adv plutôt sense=instead
adv "plus tard" sense=later
adv "une fois" sense=once
adv dehors sense=out
adv vite sense=quickly
adv lentement sense=slowly
adv "quelque part" sense=somewhere
adv bientôt sense=soon
adv aujourd'hui sense=today
adv ensemble sense=together
adv demain sense=tomorrow
adv trop sense=too
adv encore sense=yet
adv "deux fois" sense=twice
adv hier sense=yesterday
adv automatiquement sense=automatically

@domain djinterp

# ---- things

noun adresse f sense=address
noun argument m
noun tableau m sense=array
noun bit m
noun bloc m sense=block
noun tampon m sense=buffer
noun octet m sense=byte
noun cache m
noun caractère m sense=character
noun classe f sense=class
noun client m
noun code m
noun colonne f sense=column
noun commande f sense=command
noun commentaire m sense=comment
noun compilateur m sense=compiler
noun connexion f sense=connection
noun constante f sense=constant
noun conteneur m sense=container
noun contexte m sense=context
noun données f plural-only sense=data
noun "base de données" f sense=database
noun date f
noun défaut m sense=default
noun définition f sense=definition
noun dépendance f sense=dependency
noun répertoire m sense=directory
noun document m
noun élément m sense=element
noun entrée f sense=entry
noun environnement m sense=environment
noun erreur f sense=error
noun événement m sense=event
noun exception f
noun expression f
noun extension f
noun champ m sense=field
noun fichier m sense=file
noun drapeau m sense=flag
noun dossier m sense=folder
noun format m
noun fonction f sense=function
noun grammaire f sense=grammar
noun graphe m sense=graph
noun descripteur m sense=handle
noun hachage m sense=hash
noun entête m sense=header
noun tas m invariant sense=heap
noun hôte m sense=host
noun identifiant m sense=identifier
noun illustration f sense=image
noun index m invariant
noun saisie f sense=input
noun entier m sense=integer
noun interface f
noun article m sense=item
noun itérateur m sense=iterator
noun clé f sense=key
noun langue f sense=language
noun couche f sense=layer
noun longueur f sense=length
noun lexique m sense=lexicon
noun bibliothèque f sense=library
noun ligne f sense=line
noun lien m sense=link
noun verrou m sense=lock
noun journal m sense=log
noun boucle f sense=loop
noun carte f sense=map
noun correspondance f sense=match
noun mémoire f sense=memory
noun message m
noun méthode f sense=method
noun mode m
noun module m
noun réseau m sense=network
noun nœud m sense=node
noun décalage m sense=offset
noun opération f sense=operation
noun opérateur m sense=operator
noun option f
noun sortie f sense=output
noun paquet m sense=package
noun paramètre m sense=parameter
noun parent m
noun analyseur m sense=parser
noun plateforme f sense=platform
noun pointeur m sense=pointer
noun port m
noun processus m invariant sense=process
noun programme m sense=program
noun projet m sense=project
noun propriété f sense=property
noun protocole m sense=protocol
noun file f sense=queue
noun intervalle m sense=range
noun enregistrement m sense=record
noun référence f sense=reference
noun publication f sense=release
noun requête f sense=request
noun ressource f sense=resource
noun retour m sense=response
noun racine f sense=root
noun rangée f sense=row
noun portée f sense=scope
noun écran m sense=screen
noun script m
noun section f
noun phrase f sense=sentence
noun serveur m sense=server
noun service m
noun session f
noun réglage m sense=setting
noun signal m
noun emplacement m sense=slot
noun prise f sense=socket
noun source f
noun pile f sense=stack
noun norme f sense=standard
noun état m sense=state
noun instruction f sense=statement
noun stockage m sense=storage
noun flux m invariant sense=stream
noun chaîne f sense=string
noun structure f
noun style m
noun suite f
noun symbole m sense=symbol
noun syntaxe f sense=syntax
noun système m sense=system
noun table f
noun étiquette f sense=tag
noun cible f sense=target
noun tâche f sense=task
noun modèle m sense=template
noun terme m sense=term
noun test m
noun texte m sense=text
noun fil m sense=thread
noun minuteur m sense=timer
noun jeton m sense=token
noun outil m sense=tool
noun sommet m sense=top
noun haut m aspirate sense=top
noun arbre m sense=tree
noun type m
noun unité f sense=unit
noun utilisateur m person sense=user
noun valeur f sense=value
noun variable f
noun vecteur m sense=vector
noun version f
noun avertissement m sense=warning
noun fenêtre f sense=window

# ---- doings

verb allouer sense=allocate frame="obj from>from to>to" refuses=since
verb adjoindre sense=append frame="obj onto>onto to>to on>onto" refuses="until since for"
verb assigner sense=assign frame="obj to>to" frame="obj as? to>to" refuses="until since for"
verb lier sense=bind frame="obj to>to" refuses=since
verb calculer sense=calculate frame="obj? from>from" frame="that? from>from"
verb annuler sense=cancel frame=obj? refuses="until since for"
verb vider sense=clear frame="obj? from>from off>off" refuses="until since for"
verb compiler sense=compile frame="obj? from>from into>into to>to" frame="obj as? from>from into>into to>to"
verb chiffrer sense=compute frame="obj? from>from" frame="that? from>from"
verb configurer sense=configure frame=obj frame="obj as?" refuses="until since for"
verb connecter sense=connect frame="obj? to>to" refuses="until since for"
verb convertir sense=convert frame="obj? from>from into>into to>to" refuses="until since for"
verb déboguer sense=debug frame=obj?
verb déclarer sense=declare frame="obj as?" frame=that refuses="until since for"
verb décoder sense=decode frame="obj? from>from into>into to>to" frame="obj as? from>from into>into to>to"
verb définir sense=define frame="obj as?" refuses="until since for"
verb supprimer sense=delete frame="obj from>from" refuses="until since for"
verb détecter sense=detect frame=obj frame=that refuses="until since for"
verb désactiver sense=disable frame=obj refuses=since
verb afficher sense=display frame="obj as? to>to"
verb éditer sense=edit frame=obj?
verb vidanger sense=empty frame="obj? into>into onto>onto in>into on>onto" refuses="until since for"
verb activer sense=enable frame=obj refuses=since
verb encoder sense=encode frame="obj? into>into to>to" frame="obj as? into>into to>to"
verb évaluer sense=evaluate frame="obj? to>to" frame="obj as? to>to"
verb exécuter sense=execute frame=obj? frame="obj as?"
verb sortir unaccusative je=sors tu=sors il=sort nous=sortons vous=sortez ils=sortent participle=sorti sense=exit frame=obj? refuses="until since for"
verb exporter sense=export frame="obj? from>from into>into to>to" frame="obj as? from>from into>into to>to" refuses="until since for"
verb étendre sense=extend frame="obj? beyond>beyond past>past to>to"
verb extraire sense=extract frame="obj from>from into>into in>into" refuses="until since for"
verb récupérer sense=fetch frame="obj for>for from>from into>into in>into" refuses="until since for"
verb filtrer sense=filter frame="obj? from>from into>into through>through"
verb purger sense=flush frame="obj? from>from into>into to>to" refuses="until since for"
verb replier sense=fold frame="obj? into>into over>over in>into" refuses="until since for"
verb formater sense=format frame="obj as?" refuses="until since for"
verb libérer sense=free frame="obj from>from" refuses="until since for"
verb générer sense=generate frame="obj? from>from"
verb gérer sense=handle frame="obj as?"
verb hacher sense=hash frame="obj? into>into to>to" refuses="until since for"
verb importer sense=import frame="obj? from>from into>into in>into" frame="obj as? from>from into>into in>into" refuses="until since for"
verb initialiser sense=initialize frame="obj? to>to" frame="obj to>to" frame="obj as? to>to" refuses="until since for"
verb insérer sense=insert frame="obj into>into in>into" refuses="until since for"
verb installer sense=install frame="obj? from>from into>into onto>onto to>to in>into on>onto" frame="obj as? from>from into>into onto>onto to>to in>into on>onto" refuses="until since for"
verb itérer sense=iterate frame="obj? over>over through>through"
verb tuer sense=kill frame=obj? refuses="until since for"
verb joindre je=joins tu=joins il=joint nous=joignons vous=joignez ils=joignent participle=joint sense=join frame="obj? onto>onto to>to" refuses="until since for"
verb relier sense=link frame="obj? into>into to>to" refuses="until since for"
verb lister sense=list frame="obj as?" refuses="until since for"
verb charger sense=load frame="obj? from>from into>into onto>onto in>into on>onto" frame="obj as? from>from into>into onto>onto in>into on>onto" refuses="until since for"
verb verrouiller sense=lock frame=obj? refuses=since
verb journaliser sense=log frame="obj as? into>into to>to" refuses="until since for"
verb correspondre state sense=match frame="obj? against>against to>to" refuses="until since for"
verb fusionner sense=merge frame="obj? into>into in>into" refuses="until since for"
verb modifier sense=modify frame=obj refuses="until since for"
verb nommer sense=name frame="obj as?" refuses="until since for"
verb analyser sense=parse frame="obj? into>into" frame="obj as? into>into"
verb consulter sense=peek frame="into>into over>over through>through at>to" refuses="until since for"
verb dépiler sense=pop frame="obj? from>from off>off" refuses="until since for"
verb préfixer sense=prepend frame="obj onto>onto to>to" refuses="until since for"
verb imprimer sense=print frame="obj? into>into onto>onto to>to in>into on>onto" frame="obj as? into>into onto>onto to>to in>into on>onto"
verb traiter sense=process frame="obj as?"
verb empiler sense=push frame="obj? across>across along>along down>down from>from into>into off>off onto>onto out>out over>over past>past through>through to>to toward>toward up>up in>into on>onto"
verb interroger sense=query frame="obj about>about" refuses="until since for"
verb rafraîchir sense=refresh frame=obj? refuses="until since for"
verb relâcher sense=release frame="obj as? from>from into>into to>to" refuses="until since for"
verb recharger sense=reload frame="obj? from>from into>into onto>onto in>into on>onto" refuses="until since for"
verb renommer sense=rename frame="obj to>to" refuses="until since for"
verb réinitialiser sense=reset frame="obj? to>to" frame="obj to>to" refuses="until since for"
verb redimensionner sense=resize frame="obj? to>to" refuses="until since for"
verb résoudre je=résous tu=résous il=résout nous=résolvons vous=résolvez ils=résolvent participle=résolu sense=resolve frame="obj? into>into to>to" frame="that? into>into to>to" frame="to? into>into to>to" refuses="until since for" to=de
verb redémarrer sense=restart frame=obj? refuses="until since for"
verb restaurer sense=restore frame="obj from>from to>to" refuses="until since for"
verb réessayer sense=retry frame=obj? refuses="until since for"
verb inverser sense=reverse frame=obj? refuses="until since for"
verb réécrire je=réécris tu=réécris il=réécrit nous=réécrivons vous=réécrivez ils=réécrivent participle=réécrit sense=rewrite frame="obj? into>into to>to" frame="obj as? into>into to>to"
verb parcourir sense=scan frame="obj? from>from"
verb chercher sense=search frame=obj?
verb sélectionner sense=select frame="obj as? from>from" refuses="until since for"
verb décaler sense=shift frame="obj? across>across along>along down>down from>from into>into onto>onto to>to up>up in>into on>onto" refuses="until since for"
verb sauter sense=skip frame=obj? refuses="until since for"
verb trier sense=sort frame="obj? into>into"
verb scinder sense=split frame="obj? into>into in>into" refuses="until since for"
verb stocker sense=store frame="obj as? into>into"
verb soumettre je=soumets tu=soumets il=soumet nous=soumettons vous=soumettez ils=soumettent participle=soumis participles=soumis sense=submit frame="obj? to>to" frame="obj as? to>to" refuses="until since for"
verb échanger sense=swap frame=obj? refuses="until since for"
verb tracer sense=trace frame="obj? from>from through>through to>to"
verb transformer sense=transform frame="obj? from>from into>into" refuses="until since for"
verb traduire je=traduis tu=traduis il=traduit nous=traduisons vous=traduisez ils=traduisent participle=traduit sense=translate frame="obj? from>from into>into to>to"
verb rogner sense=trim frame="obj from>from off>off to>to" refuses="until since for"
verb tronquer sense=truncate frame="obj to>to" refuses="until since for"
verb défaire je=défais tu=défais il=défait nous=défaisons vous=défaites ils=défont fje=déferai participle=défait sense=undo frame=obj refuses="until since for"
verb déverrouiller sense=unlock frame=obj? refuses="until since for"
verb actualiser sense=update frame="obj? from>from to>to" refuses="until since for"
verb valider sense=validate frame="obj against>against" frame="that against>against" refuses="until since for"
verb contrôler sense=verify frame="obj against>against" frame="that against>against" refuses="until since for"
verb envelopper sense=wrap frame=obj? refuses="until since for"
