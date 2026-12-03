#include <stdlib.h>
#include <assert.h>

#include "skiplist.h"
#include "rng.h"

typedef struct s_Noeud{
	//level est inferieur ou égal à MAX_LEVEL
	int level;
	//(void*) info; //Information contenu dans le noeud. Ici l'info n'est que la valeur int de la clé donc omis
	int key;
	//liste de pointeurs vers prochains. seulement level premiers sont definis 
	struct s_Noeud **succ;
	struct s_Noeud **pred;
} Noeud;

struct s_SkipList{
	int nblevels;
	Noeud* sentinel;
	RNG rand;
	unsigned int size;
};

SkipList* skiplist_create(int nblevels) {
	//on imagine que nblevels<=MAX_LEVEL
	SkipList *d=malloc(sizeof(SkipList));
	d->nblevels=nblevels;
	d->size=0;
	d->rand=rng_initialize(0,nblevels);
	d->sentinel=malloc(sizeof(Noeud));
	d->sentinel->level=nblevels;
	d->sentinel->succ=calloc(nblevels,sizeof(Noeud*));
	d->sentinel->pred=calloc(nblevels,sizeof(Noeud*));
	for (int i=0;i<nblevels;i++){
		//successeurs sont reste de la liste, commence vide donc fin de liste d->sentinel pour chaque
		d->sentinel->succ[i]=d->sentinel;
		//Les predecesseurs ne devront jamais être definis, ils sont NULLifiés içi seulement pour securité
		d->sentinel->pred[i]=d->sentinel;
	}
	return d;
}

void skiplist_delete(SkipList** d) {
	Noeud* curseur=(*d)->sentinel->succ[0];//commence par liberer la tête, finit avec sentinel
	for (unsigned int i=0;i<(*d)->size;i++){
		curseur=curseur->succ[0];
		free(curseur->pred[0]);
	}
	free(curseur);
	free(*d);
	*d=NULL;
}

SkipList* skiplist_insert(SkipList* d, int value) {
	Noeud *new=malloc(sizeof(Noeud));
	new->key=value;
	new->level=rng_get_value(&(d->rand))+1;
	new->pred=calloc(new->level,sizeof(Noeud*));
	new->succ=calloc(new->level,sizeof(Noeud*));
	//on suit chaque level du SkipList un à la fois
	int i=d->nblevels-1;
	Noeud* curseur=d->sentinel;
	
	while (i>=0){
		if (curseur->succ[i]->key>value||curseur->succ[i]==d->sentinel){
			if (i<new->level){
				new->pred[i]=curseur;
				new->succ[i]=curseur->succ[i];
			}
			//mets à jour seulement les pointeurs de new, pas les pointeurs des voisins.
			//On ne sait pas encore si la valeur est présente
			i--;
		} else {
			curseur=curseur->succ[i];
		}
	}
	if (curseur->key==value&&curseur!=d->sentinel){
		//curseur est à présent la derniére position ou pourrait être la valeur
		//si la valeur est déja présente, code ne fait rien et supprime
		//verifie que ce n'est pas la sentinel car le noeud sentinel compte 0 comme sa valeur
		free(new);
	} else {
		for (int j=0;j<new->level;j++){
			//sinon mets à jour chaque voisin un par un
			new->pred[j]->succ[j]=new;
			new->succ[j]->pred[j]=new;
		}
		//size ne change que si les changements sont validés
		d->size++;
	}
	return d;
}

SkipList* skiplist_remove(SkipList* d, int value){
	Noeud* curseur=d->sentinel;
	int i=d->nblevels-1;
	while (i>=0){
		//si l'element est présent fini une fois qu'il l'atteint
		//sinon, fini une fois que le curseur atteint la fin verticalement (i=0) ou horizontalement (succ=d->sentinel)
		if (curseur->succ[i]==d->sentinel || curseur->succ[i]->key>value){
			i--;
		} else {
			curseur=curseur->succ[i];
		}
	}
	if (curseur->key==value){
		for (int j=0;j<curseur->level;j++){
			curseur->pred[j]->succ[j]=curseur->succ[j];
			curseur->succ[j]->pred[j]=curseur->pred[j];
		}
		free(curseur);
		d->size--;
	}
	return d;
}

unsigned int skiplist_size(const SkipList* d){
	return d->size;
}

bool skiplist_search(const SkipList* d, int value, unsigned int *nb_operations){
	Noeud* curseur=d->sentinel;
	bool present=false;
	int i=d->nblevels-1;
	unsigned int nb=1;
	while (i>=0 && !present){
		//si l'element est présent fini une fois qu'il l'atteint
		//sinon, fini une fois que le curseur atteint la fin verticalement (i=0) ou horizontalement (succ=d->sentinel)
		if (curseur->succ[i]==d->sentinel || curseur->succ[i]->key>value){
			i--;
		} else {
			curseur=curseur->succ[i];
			present=(curseur->key==value);
			nb++;
		}
	}
	if (nb_operations!=NULL) *nb_operations=nb;
	return (curseur->key==value);
}

int skiplist_at(const SkipList* d, unsigned int i){
	assert (d->size>i);
	Noeud* curseur=d->sentinel;
	//comme il commence à sentinel et pas la première valeur, il y a un passage de plus que le for typique à faire.
	if (d->size-i>=i){
		curseur=curseur->succ[0];	//commencer à la tête de la liste
		for (unsigned int p=0;p<i;p++){
			curseur=curseur->succ[0];
		}
	} else {
		curseur=curseur->pred[0]; //commencer à la queue de la liste
		for (unsigned int p=d->size-1;p>i;p--){
			curseur=curseur->pred[0];
		}
	}
	return curseur->key;
}

void map_auxiliaire(const SkipList* d, ScanOperator f, void *user_data, IteratorDirection w){
	SkipListIterator *it=skiplist_iterator_create(d,w);
	it=skiplist_iterator_begin(it);
	while ((!skiplist_iterator_end(it))){
		f(skiplist_iterator_value(it),user_data);
		it=skiplist_iterator_next(it);
	}
}
//map front to back -> parcours croissant
void skiplist_map(const SkipList* d, ScanOperator f, void *user_data){
	map_auxiliaire(d,f,user_data,FORWARD_ITERATOR);
}
//map back to front -> parcours décroissant
void skiplist_map_reverse(const SkipList* d, ScanOperator f, void *user_data){
	map_auxiliaire(d,f,user_data,BACKWARD_ITERATOR);
}

struct s_SkipListIterator {
	Noeud* curseur;
	const SkipList* collection;
	IteratorDirection direction;
};

SkipListIterator* skiplist_iterator_create(const SkipList* d, IteratorDirection w){
	SkipListIterator* it=malloc(sizeof(SkipListIterator));
	it->collection=d;
	it->direction=w;
	return it;
}

void skiplist_iterator_delete(SkipListIterator** it){
	free(*it);
	*it=NULL;
}

SkipListIterator* skiplist_iterator_begin(SkipListIterator* it){
	switch(it->direction){
		case FORWARD_ITERATOR:
		it->curseur=it->collection->sentinel->succ[0];
		break;
		case BACKWARD_ITERATOR:
		it->curseur=it->collection->sentinel->pred[0];
		break;
	}
	return it;
}

bool skiplist_iterator_end(SkipListIterator* it){
	switch(it->direction){
		case FORWARD_ITERATOR:
		return (it->curseur==it->collection->sentinel->pred[0]);
		case BACKWARD_ITERATOR:
		return (it->curseur==it->collection->sentinel->succ[0]);
	}
	return -1;
}

SkipListIterator* skiplist_iterator_next(SkipListIterator* it){
	switch(it->direction){
		case FORWARD_ITERATOR:
		it->curseur=it->curseur->succ[0];
		break;
		case BACKWARD_ITERATOR:
		it->curseur=it->curseur->pred[0];
		break;
	}
	return it;
}


int skiplist_iterator_value(SkipListIterator* it){
	return it->curseur->key;
}
