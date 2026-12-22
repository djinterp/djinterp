# the stack's French words (DS120): what min_stack's receiver reads beyond
# desc's core lexicon, as English's container.stack.lex is. Each word's sense
# is the English the receiver reads (empiler sense=push); a verb's frames
# name its phrases by the English roles they mean ("on>onto": a phrase with
# "sur" goes onto), since the frames go by the intermediate form (DS126).

@domain container.stack

noun pile f sense=stack
noun nombre m sense=number
noun élément m sense=item
noun sommet m sense=top
verb empiler sense=push frame="obj? on>onto to>onto in>onto"
verb dépiler sense=pop frame="obj? from>from"
verb vider sense=clear frame=obj?
verb décrire je=décris tu=décris il=décrit nous=décrivons vous=décrivez ils=décrivent participle=décrit sense=describe frame="obj? to>to"
verb montrer sense=show frame="obj? to>to"
verb contenir state je=contiens tu=contiens il=contient nous=contenons vous=contenez ils=contiennent fje=contiendrai participle=contenu sense=hold frame=obj
verb appeler je=appelle tu=appelles il=appelle ils=appellent fje=appellerai imptu=appelle sense=call frame="obj? as?"
verb nommer sense=name frame="obj? as?"
verb laisser sense=leave frame=obj?
adj vide sense=empty
verb ajouter sense=push frame="obj on>onto to>onto in>into" refuses="until since for"
verb pousser sense=push frame="obj? on>onto to>onto in>onto" refuses="until since for"
verb mettre je=mets tu=mets il=met nous=mettons vous=mettez ils=mettent participle=mis participles=mis sense=push frame="obj on>onto in>into" refuses="until since for"
verb placer sense=push frame="obj on>onto in>into" refuses="until since for"
verb insérer je=insère tu=insères il=insère ils=insèrent imptu=insère sense=push frame="obj in>into" refuses="until since for"
verb retirer sense=pop frame="obj from>from" refuses="until since for"
verb enlever je=enlève tu=enlèves il=enlève ils=enlèvent fje=enlèverai imptu=enlève sense=pop frame="obj from>from" refuses="until since for"
verb supprimer sense=pop frame="obj from>from" refuses="until since for"
verb réinitialiser sense=clear frame=obj? refuses="until since for"
verb afficher sense=show frame="obj? to>to" refuses="until since for"
verb lister sense=show frame=obj? refuses="until since for"
verb imprimer sense=show frame="obj? to>to" refuses="until since for"
