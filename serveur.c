#include <unistd.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "list/list.h"
#include<poll.h>
#include <string.h>
#include "user.h"

#define PORT_FREESCORD 4321
/**
 * SErveur TCP multi-client (type chat)
 * 
 * Fonctionnement:
 * -Accept plusieur clients via des threads
 * -chaque client envoie ses messages au serveur
 * -Les messages sont écrits dans un pipe
 * UN thrad repeater lit le pipe et diffuse à tous les clients
 * concept utilisés:
 * sockets TCP
 * threads
 * -communication inter-thread via pipe
 * -structure de données (liste chainée)
 **/
int tube[2];
pthread_mutex_t mutex;
//liste des utlisateur qui sont connectés
struct list *users;
/** Gérer toutes les communications avec le client renseigné dans
 * user, qui doit être l'adresse d'une struct user */
void *handle_client(void *user);
void *repeater(void *arg);
/** Créer et configurer une socket d'écoute sur le port donné en argument
 * retourne le descripteur de cette socket, ou -1 en cas d'erreur */
int create_listening_sock(uint16_t port);

/**
 * Fonction principale du serveur
 * 
 * -Initialise le socket d'écoute
 * Initialise le pipe
 * Crée la liste des utilisateur connectés
 * lance le thread repester
 * Accepte les connexions clients en boucle
 * crée un thread par client
 **/
int main(int argc, char *argv[])
{
	
	int sock= create_listening_sock(PORT_FREESCORD);
	if(sock<0){
		perror("create_listening_sock");
		exit(2);
	} 
	if(pipe(tube)<0){
		perror("pipe");
		exit(2);
	}
	/**
	 * Creation de la liste pour les utilisateur
	 */
	users=list_create();
	pthread_t rep;
	pthread_mutex_init(&mutex,NULL);
	pthread_create(&rep,NULL,repeater,NULL);
	pthread_detach(rep);
	/**
	 * Boucle principale du serveur.
	 * -accepte les connexions entrantes.
	 * -crée un thread pour chaque client
	 **/
	while(1){

		/*Accept un nouveau client*/
		struct user *user=user_accept(sock);
		/**ajout du client a la liste des utilisateurs*/
		pthread_mutex_lock(&mutex);
		users=list_add(users,user);
		pthread_mutex_unlock(&mutex);
		
		pthread_t t;
		pthread_create(&t,NULL,handle_client,user);

		/*Le thraed est detaché pour liberer automatiquement ses ressources*/
		pthread_detach(t);
		
		
	}

	return 0;
}
/**
 * Thread associé à un client
 * 
 * Role:
 * -LIre les messages envoyés par le client
 * ecrire ces messages dans le pipe (tube[1])
 * FIn
 * ferme la connexion
 * supprime le client de la list
 **/
void *handle_client(void *user)
{
	struct user *use=user;
	char buffer[1024];
	ssize_t n;
	/**
	 * Boucle de communication avec le client
	 * On lit ce que le client envoie et on lui renvoie
	**/
	while((n=read(use->sock,buffer,sizeof(buffer)))>0){
		write(tube[1],buffer,n);
		write(1,buffer,n);
			
	}
		
	/*Fin de communication le client s'est deconnecté*/
	close(use->sock);
	list_remove_element(users,use);
	user_free(use);
	return NULL;
}
/**
 * Thread de diffusion
 * Role
 * LIre les messages depuis le pipe (tube[0])
 * Envoyez chaque message à tous les clients connectés
 * 
 * Ce thread est unique pour éviter les conflits d'écrire
 **/
void *repeater(void *arg){
	char buffer[1024];
	ssize_t n;
	while((n=read(tube[0],buffer,sizeof(buffer)))>0){
		pthread_mutex_lock(&mutex);
		/*ENvoie de chaque message a tous les clients*/
		for(struct node *s=users->first;s!=NULL;s=s->next){
			struct user *u=s->elt;
			write(u->sock,buffer,n);
			
		}
		pthread_mutex_unlock(&mutex);
		
		
	}
	return NULL;
}
int create_listening_sock(uint16_t port){
	int sock=socket(AF_INET,SOCK_STREAM,0);
	if(sock<0){
		perror("sock");
		return -1;
	}
	/**
	 * Creation de la sockaddr local
	 * -sin_family est l'adress IPV4
	 * -sin_port est le numero de prot converti en gros-boutiste (honl)
	 * -sin_addr.s_addr (adresse)  n'importe sur laquelle on reçoit
	 * du TCP sur le port 4321 (PORT_FREESCORD) 
	**/
	struct sockaddr_in sa={
		.sin_family=AF_INET,
		.sin_port=htons(port),
		.sin_addr.s_addr=htonl(INADDR_ANY)
	};

	/**
	 * faire en sorte de pouvoir réutilliser l'adresse et 
	 * le port sans attendre aprés la fin du serveur
	 **/
	int opt=1;
	setsockopt(sock,SOL_SOCKET,SO_REUSEADDR,&opt,sizeof(int));

	/**
	 * Attache le socket a la sockaddr local
	 * pour que le serveur reçoive ce qui arrive en TCP ,port 4321
	 **/
	if(bind(sock,(struct sockaddr *)&sa,sizeof(sa))<0) {
		perror("bind");
		return -1;
	}
	/**On demande au serveur de commencer a accepter des connexions */
	/*10 represente ici la longueur d'attente*/
	int l=listen(sock,10);
	if(l<0){
		perror("listen");
		return -1;
	}
	return sock;
}
