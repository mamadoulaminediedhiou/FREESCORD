#include <unistd.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "list/list.h"
#include <string.h>
#include "user.h"

#define PORT_FREESCORD 4321

int tube[2];
/** Gérer toutes les communications avec le client renseigné dans
 * user, qui doit être l'adresse d'une struct user */
void *handle_client(void *user);

/** Créer et configurer une socket d'écoute sur le port donné en argument
 * retourne le descripteur de cette socket, ou -1 en cas d'erreur */
int create_listening_sock(uint16_t port);

int main(int argc, char *argv[])
{
	
	int sock= create_listening_sock(PORT_FREESCORD);
	if(sock<0){
		perror("create_listening_sock");
		exit(2);
	} 
	
	/**
	 * Boucle principale du serveur.
	 * -accepte les connexions entrantes.
	 * -crée un thread pour chaque client
	 **/
	while(1){

		/*Accept un nouveau client*/
		struct user *user=user_accept(sock);
		pthread_t t;
		pthread_create(&t,NULL,handle_client,user);

		/*Le thraed est detaché pour liberer automatiquement ses ressources*/
		pthread_detach(t);
	}

	return 0;
}
/**
 * Fonction exécutée par un thread pour gerer un client.
 * Elle lit les données envoyés par le clien et les renvoie
 * Chaque client est pris en charge indépendamment
 * La connexion est fermée lorsque le client se deconnecte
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
		write(use->sock,buffer,n);
		write(1,buffer,n);
	}
	/*Fin de communication le client s'est deconnecté*/
	close(use->sock);
	user_free(use);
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
