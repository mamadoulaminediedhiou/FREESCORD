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
#include"buffer/buffer.h"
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

/**
 * Thread de diffusion
 * Role
 * LIre les messages depuis le pipe (tube[0])
 * Envoyez chaque message à tous les clients connectés
 * 
 * Ce thread est unique pour éviter les conflits d'écrire
 **/
void *repeater(void *arg);

/** Créer et configurer une socket d'écoute sur le port donné en argument
 * retourne le descripteur de cette socket, ou -1 en cas d'erreur */
int create_listening_sock(uint16_t port);

/**
 * Verifie si le pseudonyme de l'utilisateur existe deja ou pas
 * Stratégie:
 * On compare le pseudonyme de l'utilisateur qui vient juste
 * de se connecter  avec les pseudonyme des utilisateurs deja connecté
 * Si un utilisateur a deja choisie ce pseudonyme,alors c'est vrai et on renvoie true (1) sinon false (0)
 * @param nick le pseudonyme de l'user quivient juste de se connecter
 * @requires nick!=NULL
 * @return 1 si aucun user n'as choisie ce pseudonyme, 0 sinon
 **/
int nickname_exists(char *nick);

/**
 * Verifie si le pseudonyme de l'utilisateur est valide ou pas
 * Un pseudonyme est valide s'il n'est pas vide et qu'il ne contienne pas
 * plus de 16 caractere
 * @param nick le pseudonyme a verifier s'il est valide ou pas
 **/
 int nickname_valid(char *nick);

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
		char mes[]="Bienvenue sur FreeScord\r\n"
					"-----------------------\r\n"
					"\tVous êtes connecté au serveur de discussion.\r\n"
					"\tEnvoyez vos messages pour discutez avec les autres utilisateurs.\r\n"
					"\tTous les messages reçus des autres utilisateurs\r\n"
					"\tseront affichés sous la forme:\r\n"
					"\t👁️‍🗨️️👁️‍🗨️ ️<message>\r\n"
					"\tUtiliser Ctrl-D pour quitter.\r\n"
					"\r\n";

		
		write(user->sock,mes,strlen(mes));
		pthread_t t;
		pthread_create(&t,NULL,handle_client,user);

		/*Le thraed est detaché pour liberer automatiquement ses ressources*/
		pthread_detach(t);
		
		
	}

	return 0;
}
/**
 * Premierer etape
 * Le client doit choisir un pseudonyme valide
 * Le serveur attent une comma,nde de la forme:
 * nickname pseudo
 * 
 * reponse possible:
 * 0:pseudo accepté
 * 1:pseudo deja utilisé
 * 2:pseudo invalide
 * 3:commande invalide
 **/
void *handle_client(void *user)
{
	struct user *use=user;
	char line[1024];
	
	ssize_t n;
	
	/*choix du nickname*/
	
	while(1){
		char mm[]="Entrez votre nickname:\n";
		write(use->sock,mm,sizeof(mm));
		n=read(use->sock,line,sizeof(line)-1);
		if(n<=0){
			close(use->sock);
			user_free(use);
			return NULL;
		}
		
		line[n]='\0';
		line[strcspn(line,"\r\n")]='\0';
		/*verification de la commande*/
		if(strncmp(line,"nickname ",9)!=0){
			char rep[]="3 commande invalide\r\n";
			write(use->sock,rep,strlen(rep));
			continue;
		}
		char *nick=line+9;
		nick[strcspn(nick,"\r\n")]='\0';
		if(!nickname_valid(nick)){
			char rep[]="2 nickname interdit\r\n";
			write(use->sock,rep,strlen(rep));
			continue;
		}
		pthread_mutex_lock(&mutex);
		if(nickname_exists(nick)){
			pthread_mutex_unlock(&mutex);
			char rep[]="1 nickname deja pris\r\n";
			write(use->sock,rep,strlen(rep));
			continue;
		}
		strcpy(use->nickname,nick);
		list_add(users,use);
		pthread_mutex_unlock(&mutex);
		char rep[]="0 bienvenue\r\n";
		write(use->sock,rep,strlen(rep));
		break;

	}
	/**
	 * Boucle de communication avec le client
	 * On lit ce que le client envoie et on lui renvoie
	**/
	while((n=read(use->sock,line,sizeof(line)-1))>0){
		line[n]='\0';
		char msg[1200];
		snprintf(msg,sizeof(msg),"%d|%s: %s",use->sock,use->nickname,line);
		write(tube[1],msg,strlen(msg));
		//write(1,msg,sizeof(msg));
	}
	
		//write(1,buffer,n);
		
	/*Fin de communication le client s'est deconnecté*/
	close(use->sock);
	list_remove_element(users,use);
	user_free(use);
	return NULL;
}
/**
 * Format des messages dans le pipe:
 * 
 * 	sock|nickname:message
 * 	exempe:5|massy:bonjour
 * Le thread repeater extrait:
 * -le socket epediteur
 * -le message
 * 
 * puis affiche le message à tous les clients
 * sauf l'expediteur.
 **/
void *repeater(void *arg){
	char buffer[1024];
	ssize_t n;
	while((n=read(tube[0],buffer,sizeof(buffer)))>0){
		buffer[n]='\0';
		int send;
		char *msg=strchr(buffer,'|');
		if(msg==NULL) continue;
		*msg='\0';
		send=atoi(buffer);
		msg++;
		pthread_mutex_lock(&mutex);
		/*ENvoie de chaque message a tous les clients*/
		for(struct node *s=users->first;s!=NULL;s=s->next){
			struct user *u=s->elt;
			if(u->sock!=send){
				write(u->sock,msg,strlen(msg));
			}
			
			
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

int nickname_exists(char *nick){
	for(struct node *n=users->first;n!=NULL;n=n->next){
		struct user *u=n->elt;
		if(strcmp(u->nickname,nick)==0) return 1;
	}
	return 0;
}

int nickname_valid(char *nick){
	if(strlen(nick)==0 || strlen(nick)>=16) return 0;
	if(strchr(nick,':')!=NULL) return 0;
	return 1;
}
