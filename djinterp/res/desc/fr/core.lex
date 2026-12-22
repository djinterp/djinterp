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
det peu function sense=few

# ---- pronouns: each its person and number, and its forms: its subject's in
# each gender, its object's, its stressed form (moi) and its
# forms before a vowel (j', m', l'). "vous" is listed before "tu", so that
# you is written polite; "on" is we, read and never written
pronoun je 1.sg acc=me disj=moi el=j' accel=m' sense=I
pronoun vous 2.pl acc=vous disj=vous sense=you
pronoun tu 2.sg acc=te disj=toi accel=t' sense=you
pronoun il 3.sg f=elle acc=le facc=la disj=lui fdisj=elle accel=l' sense=it
pronoun nous 1.pl acc=nous disj=nous sense=we
pronoun on 3.sg disj=soi sense=we
pronoun ils 3.pl f=elles acc=les facc=les disj=eux fdisj=elles sense=they
pronoun ceci 3.sg sense=this
pronoun cela 3.sg sense=that
pronoun ça 3.sg sense=that
pronoun "quelque chose" 3.sg sense=something
pronoun rien 3.sg sense=nothing
pronoun quelqu'un 3.sg sense=someone
pronoun personne 3.sg sense="no one"
pronoun "tout le monde" 3.sg sense=everyone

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
# it is, as English's do
op plus sense=plus
op moins sense=minus
op fois sense=times
op "multiplié par" sense="multiplied by"
op "divisé par" sense="divided by"
op modulo sense=modulo
op + sense=+
op - sense=-
op * sense=*
op / sense=/
op ^ sense=^

# ---- auxiliaries: être and avoir, each every form; "faire" is a verb
aux être je=suis tu=es il=est nous=sommes vous=êtes ils=sont ije=étais itu=étais iil=était inous=étions ivous=étiez iils=étaient fje=serai imptu=sois impnous=soyons impvous=soyez participle=été participlef=été participles=été participlefs=été ger=étant sense=be
aux avoir je=ai tu=as il=a nous=avons vous=avez ils=ont fje=aurai imptu=aie impnous=ayons impvous=ayez participle=eu ger=ayant sense=have

# ---- modals: pouvoir (can, and could in its conditional) and devoir (must,
# and should), verbs that the grammar's MOD reads before an infinitive
verb pouvoir state je=peux tu=peux il=peut nous=pouvons vous=pouvez ils=peuvent fje=pourrai participle=pu ger=pouvant sense=can
verb devoir state je=dois tu=dois il=doit nous=devons vous=devez ils=doivent fje=devrai participle=dû participlef=due participles=dus participlefs=dues sense=must

# ---- fillers: words a sentence can lose and mean the same
filler juste sense=just

# ---- things

noun personne f sense=person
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
noun enfant m sense=child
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
noun ami m sense=friend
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
noun homme m sense=man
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
noun femme f sense=woman
noun travail m sense=work
noun monde m sense=world
noun an m sense=year

# ---- doings: a verb of the third group, or one whose stem changes,
# lists its present, its future's je, its participle and what else the
# rules cannot make

verb penser state sense=think
verb savoir state je=sais tu=sais il=sait nous=savons vous=savez ils=savent fje=saurai participle=su imptu=sache impnous=sachons impvous=sachez ger=sachant sense=know
verb vouloir state je=veux tu=veux il=veut nous=voulons vous=voulez ils=veulent fje=voudrai participle=voulu imptu=veuille impnous=veuillons impvous=veuillez sense=want
verb sentir je=sens tu=sens il=sent nous=sentons vous=sentez ils=sentent participle=senti sense=feel
verb voir je=vois tu=vois il=voit nous=voyons vous=voyez ils=voient fje=verrai participle=vu sense=see
verb entendre sense=hear
verb dire je=dis tu=dis il=dit nous=disons vous=dites ils=disent participle=dit sense=say
verb faire je=fais tu=fais il=fait nous=faisons vous=faites ils=font fje=ferai participle=fait sense=do
verb arriver sense=happen
verb déplacer sense=move
verb vivre je=vis tu=vis il=vit nous=vivons vous=vivez ils=vivent participle=vécu sense=live
verb mourir je=meurs tu=meurs il=meurt nous=mourons vous=mourez ils=meurent fje=mourrai participle=mort sense=die
verb toucher sense=touch
verb avoir state je=ai tu=as il=a nous=avons vous=avez ils=ont fje=aurai imptu=aie impnous=ayons impvous=ayez participle=eu ger=ayant sense=have
verb posséder state je=possède tu=possèdes il=possède ils=possèdent imptu=possède sense=possess
verb absorber sense=absorb
verb accepter sense=accept
verb ajouter sense=add
verb convenir sense=agree
verb permettre je=permets tu=permets il=permet nous=permettons vous=permettez ils=permettent participle=permis participles=permis sense=allow
verb répondre sense=answer
verb apparaître je=apparais tu=apparais il=apparaît nous=apparaissons vous=apparaissez ils=apparaissent fje=apparaîtrai participle=apparu sense=appear
verb arranger sense=arrange
verb appliquer sense=apply
verb demander sense=ask
verb supposer sense=assume
verb devenir je=deviens tu=deviens il=devient nous=devenons vous=devenez ils=deviennent fje=deviendrai participle=devenu sense=become
verb commencer sense=begin
verb croire state je=crois tu=crois il=croit nous=croyons vous=croyez ils=croient participle=cru sense=believe
verb casser sense=break
verb apporter sense=bring
verb construire je=construis tu=construis il=construit nous=construisons vous=construisez ils=construisent participle=construit sense=build
verb porter sense=carry
verb causer sense=cause
verb changer sense=change
verb vérifier sense=check
verb choisir sense=choose
verb fermer sense=close
verb collationner sense=collate
verb venir je=viens tu=viens il=vient nous=venons vous=venez ils=viennent fje=viendrai participle=venu sense=come
verb combiner sense=combine
verb comparer sense=compare
verb compléter je=complète tu=complètes il=complète ils=complètent imptu=complète sense=complete
verb considérer je=considère tu=considères il=considère ils=considèrent imptu=considère sense=consider
verb contenir state je=contiens tu=contiens il=contient nous=contenons vous=contenez ils=contiennent fje=contiendrai participle=contenu sense=contain
verb continuer sense=continue
verb maîtriser sense=control
verb copier sense=copy
verb compter sense=count
verb créer sense=create
verb couper sense=cut
verb décider sense=decide
verb délimiter sense=delineate
verb décrire je=décris tu=décris il=décrit nous=décrivons vous=décrivez ils=décrivent participle=décrit sense=describe
verb diviser sense=divide
verb dessiner sense=draw
verb lâcher sense=drop
verb terminer sense=end
verb entrer sense=enter
verb expliquer sense=explain
verb échouer sense=fail
verb tomber sense=fall
verb remplir sense=fill
verb trouver sense=find
verb finir sense=finish
verb réparer sense=fix
verb suivre je=suis tu=suis il=suit nous=suivons vous=suivez ils=suivent participle=suivi sense=follow
verb oublier sense=forget
verb donner sense=give
verb aller je=vais tu=vas il=va nous=allons vous=allez ils=vont fje=irai imptu=va sense=go
verb grandir sense=grow
verb aider sense=help
verb cacher sense=hide
verb tenir state je=tiens tu=tiens il=tient nous=tenons vous=tenez ils=tiennent fje=tiendrai participle=tenu sense=hold
verb espérer state je=espère tu=espères il=espère ils=espèrent imptu=espère sense=hope
verb ignorer sense=ignore
verb inclure state je=inclus tu=inclus il=inclut nous=incluons vous=incluez ils=incluent participle=inclus participles=inclus participlef=incluse participlefs=incluses sense=include
verb augmenter sense=increase
verb garder sense=keep
verb apprendre je=apprends tu=apprends il=apprend nous=apprenons vous=apprenez ils=apprennent participle=appris participles=appris sense=learn
verb quitter sense=leave
verb aimer state sense=like
verb limiter sense=limit
verb écouter sense=listen
verb regarder sense=look
verb perdre sense=lose
verb fabriquer sense=make
verb signifier state sense=mean
verb mesurer sense=measure
verb rencontrer sense=meet
verb manquer sense=miss
verb nécessiter state sense=need
verb noter sense=note
verb remarquer sense=notice
verb offrir je=offre tu=offres il=offre nous=offrons vous=offrez ils=offrent participle=offert imptu=offre sense=offer
verb ouvrir je=ouvre tu=ouvres il=ouvre nous=ouvrons vous=ouvrez ils=ouvrent participle=ouvert imptu=ouvre sense=open
verb commander sense=order
verb détenir state sense=own
verb passer sense=pass
verb payer sense=pay
verb prendre je=prends tu=prends il=prend nous=prenons vous=prenez ils=prennent participle=pris participles=pris sense=pick
verb placer sense=place
verb prévoir sense=plan
verb indiquer sense=point
verb préférer state je=préfère tu=préfères il=préfère ils=préfèrent imptu=préfère sense=prefer
verb préparer sense=prepare
verb empêcher sense=prevent
verb produire je=produis tu=produis il=produit nous=produisons vous=produisez ils=produisent participle=produit sense=produce
verb protéger je=protège tu=protèges il=protège ils=protègent imptu=protège sense=protect
verb fournir sense=provide
verb tirer sense=pull
verb mettre je=mets tu=mets il=met nous=mettons vous=mettez ils=mettent participle=mis participles=mis sense=put
verb atteindre je=atteins tu=atteins il=atteint nous=atteignons vous=atteignez ils=atteignent participle=atteint sense=reach
verb lire je=lis tu=lis il=lit nous=lisons vous=lisez ils=lisent participle=lu sense=read
verb recevoir je=reçois tu=reçois il=reçoit nous=recevons vous=recevez ils=reçoivent fje=recevrai participle=reçu sense=receive
verb enregistrer sense=record
verb réduire je=réduis tu=réduis il=réduit nous=réduisons vous=réduisez ils=réduisent participle=réduit sense=reduce
verb renvoyer sense=refer
verb rester state sense=remain
verb rappeler je=rappelle tu=rappelles il=rappelle ils=rappellent fje=rappellerai imptu=rappelle sense=remember
verb enlever je=enlève tu=enlèves il=enlève ils=enlèvent fje=enlèverai imptu=enlève sense=remove
verb répéter je=répète tu=répètes il=répète ils=répètent imptu=répète sense=repeat
verb remplacer sense=replace
verb signaler sense=report
verb exiger sense=require
verb rendre sense=return
verb courir je=cours tu=cours il=court nous=courons vous=courez ils=courent fje=courrai participle=couru sense=run
verb sauvegarder sense=save
verb paraître state je=parais tu=parais il=paraît nous=paraissons vous=paraissez ils=paraissent fje=paraîtrai participle=paru sense=seem
verb envoyer je=envoie tu=envoies il=envoie ils=envoient fje=enverrai imptu=envoie sense=send
verb servir je=sers tu=sers il=sert nous=servons vous=servez ils=servent participle=servi sense=serve
verb régler je=règle tu=règles il=règle ils=règlent imptu=règle sense=set
verb montrer sense=show
verb parler sense=speak
verb dépenser sense=spend
verb figurer sense=stand
verb démarrer sense=start
verb demeurer state sense=stay
verb arrêter sense=stop
verb subdiviser sense=subdivide
verb suggérer sense=suggest
verb soutenir sense=support
verb présumer sense=suppose
verb emporter sense=take
verb discuter sense=talk
verb enseigner sense=teach
verb raconter sense=tell
verb tester sense=test
verb jeter je=jette tu=jettes il=jette ils=jettent fje=jetterai imptu=jette sense=throw
verb essayer sense=try
verb tourner sense=turn
verb comprendre je=comprends tu=comprends il=comprend nous=comprenons vous=comprenez ils=comprennent participle=compris participles=compris sense=understand
verb utiliser sense=use
verb attendre sense=wait
verb observer sense=watch
verb gagner sense=win
verb souhaiter state sense=wish
verb travailler sense=work
verb écrire je=écris tu=écris il=écrit nous=écrivons vous=écrivez ils=écrivent participle=écrit sense=write

# ---- qualities

adj bon sense=good
adj mauvais sense=bad
adj grand sense=big
adj petit sense=small
adj vrai sense=true
adj même sense=same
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
adj spécial sense=special
adj fort sense=strong
adj assuré sense=sure
adj élevé sense=tall
adj troisième sense=third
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
noun arbre m sense=tree
noun type m
noun unité f sense=unit
noun utilisateur m sense=user
noun valeur f sense=value
noun variable f
noun vecteur m sense=vector
noun version f
noun avertissement m sense=warning
noun fenêtre f sense=window

# ---- doings

verb allouer sense=allocate
verb adjoindre sense=append
verb assigner sense=assign
verb lier sense=bind
verb calculer sense=calculate
verb annuler sense=cancel
verb vider sense=clear
verb compiler sense=compile
verb chiffrer sense=compute
verb configurer sense=configure
verb connecter sense=connect
verb convertir sense=convert
verb déboguer sense=debug
verb déclarer sense=declare
verb décoder sense=decode
verb définir sense=define
verb supprimer sense=delete
verb détecter sense=detect
verb désactiver sense=disable
verb afficher sense=display
verb éditer sense=edit
verb vidanger sense=empty
verb activer sense=enable
verb encoder sense=encode
verb évaluer sense=evaluate
verb exécuter sense=execute
verb sortir je=sors tu=sors il=sort nous=sortons vous=sortez ils=sortent participle=sorti sense=exit
verb exporter sense=export
verb étendre sense=extend
verb extraire sense=extract
verb récupérer je=récupère tu=récupères il=récupère ils=récupèrent imptu=récupère sense=fetch
verb filtrer sense=filter
verb purger sense=flush
verb replier sense=fold
verb formater sense=format
verb libérer je=libère tu=libères il=libère ils=libèrent imptu=libère sense=free
verb générer je=génère tu=génères il=génère ils=génèrent imptu=génère sense=generate
verb gérer sense=handle
verb hacher sense=hash
verb importer sense=import
verb initialiser sense=initialize
verb insérer je=insère tu=insères il=insère ils=insèrent imptu=insère sense=insert
verb installer sense=install
verb itérer je=itère tu=itères il=itère ils=itèrent imptu=itère sense=iterate
verb tuer sense=kill
verb joindre je=joins tu=joins il=joint nous=joignons vous=joignez ils=joignent participle=joint sense=join
verb relier sense=link
verb lister sense=list
verb charger sense=load
verb verrouiller sense=lock
verb journaliser sense=log
verb correspondre state sense=match
verb fusionner sense=merge
verb modifier sense=modify
verb nommer sense=name
verb analyser sense=parse
verb consulter sense=peek
verb dépiler sense=pop
verb préfixer sense=prepend
verb imprimer sense=print
verb traiter sense=process
verb empiler sense=push
verb interroger sense=query
verb rafraîchir sense=refresh
verb relâcher sense=release
verb recharger sense=reload
verb renommer sense=rename
verb réinitialiser sense=reset
verb redimensionner sense=resize
verb résoudre je=résous tu=résous il=résout nous=résolvons vous=résolvez ils=résolvent participle=résolu sense=resolve
verb redémarrer sense=restart
verb restaurer sense=restore
verb réessayer sense=retry
verb inverser sense=reverse
verb réécrire je=réécris tu=réécris il=réécrit nous=réécrivons vous=réécrivez ils=réécrivent participle=réécrit sense=rewrite
verb parcourir sense=scan
verb chercher sense=search
verb sélectionner sense=select
verb décaler sense=shift
verb sauter sense=skip
verb trier sense=sort
verb scinder sense=split
verb stocker sense=store
verb soumettre je=soumets tu=soumets il=soumet nous=soumettons vous=soumettez ils=soumettent participle=soumis participles=soumis sense=submit
verb échanger sense=swap
verb tracer sense=trace
verb transformer sense=transform
verb traduire je=traduis tu=traduis il=traduit nous=traduisons vous=traduisez ils=traduisent participle=traduit sense=translate
verb rogner sense=trim
verb tronquer sense=truncate
verb défaire je=défais tu=défais il=défait nous=défaisons vous=défaites ils=défont fje=déferai participle=défait sense=undo
verb déverrouiller sense=unlock
verb actualiser sense=update
verb valider sense=validate
verb contrôler sense=verify
verb envelopper sense=wrap
