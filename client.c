#include <unistd.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <poll.h>
#include <string.h>
#include "buffer/buffer.h"
#include "utils.h"

#define PORT_FREESCORD 4321

/**
 * Client TCP interactif (chat)
 * Fonctionnement:
 * SE connecter à un serveur
 * Utilise poll() pour surveiller:
 * -entrée clavier
 * message du serveur
 * Envoie les message tapés
 * Affiche les message reçus
 * INterface:
 * 💬️ :saisie utilisateur
 * 👁️ :message reçu
 **/



/** se connecter au serveur TCP d'adresse donnée en argument sous forme de
 * chaîne de caractère et au port donné en argument
 * retourne le descripteur de fichier de la socket obtenue ou -1 en cas
 * d'erreur. */
int connect_serveur_tcp(char *adresse, uint16_t port);

/**
 * Boucle principal
 * poll() attend:
 * -une entré clavier
 * -un message serveur
 * 
 * si clavier:
 * ->lire et envoyer au serveur
 * -si serveur:
 * ->lire et afficher
 **/
int main(int argc, char *argv[])
{
	if(argc<2){
		perror("argc");
		exit(2);
	}
	
	int sock=connect_serveur_tcp(argv[1],PORT_FREESCORD);
	if(sock<0) exit(1);
	char line[1024];
	//printf("Connecté au serveur.Tapez vos messages:\n");

	struct pollfd fds[2];
	fds[0].fd=0;
	fds[0].events=POLLIN;
	fds[1].fd=sock;
	fds[1].events=POLLIN;
	/**
	 * Boucle principale
	 * lit une entrée utilisateur
	 * l'envoie au serveur
	 * lit la reponse du serveur
	 * puis l'affiche
	 **/
	buffer *b=buff_create(sock,1024);
	
	while(1){
		  
		if(buff_ready(b)){
			if(buff_fgets_crlf(b,line,sizeof(line))!=NULL){
				printf("👁️‍🗨️️👁️‍🗨️️ %s",line);
				fflush(stdout);
				continue;
			}

		}
		ssize_t n;
		int ret;
		if((ret=poll(fds,2,-1))<0){
			perror("poll");
			break;
		}
		
		
		/**Envoie au serveur */
		
		if(fds[0].revents & POLLIN){
			printf("💬️💬️");
			fflush(stdout);
			
			if((n=read(0,line,sizeof(line)))<=0){
				char c[]="s'est deconnecté\n";
				write(sock,c,strlen(c));
				break;
			}
			write(sock,line,n);
		}
		
		if(fds[1].revents & POLLIN){
			
			if((n=read(sock,line,sizeof(line)-1))>0){
				line[n]='\0';
				printf("\r👁️‍🗨️️👁️‍🗨️ %s\n",line);
				//fflush(stdout);
				printf("💬️💬️ ");
				fflush(stdout);
				
			}
			else{
				printf("Serveur deconnecté");
				break;
			}
		}
			
			
	}
	buff_free(b);
	close(sock);
	return 0;
}

/**
 * Etablit une coonextion TCP avec un serveur
 * @param adress adresse IP du serveur 
 * @param port port du serveur
 * @return descripteur du socket connecté,ou -1 en cas d'erreur
 **/
int connect_serveur_tcp(char *adresse, uint16_t port){
	int sock=socket(AF_INET,SOCK_STREAM,0);
	if(sock<0) return -1;

	/*structure contenant l'adresse du serveur*/
	struct sockaddr_in sa={
		.sin_family=AF_INET,
		.sin_port=htons(port)
	};
	/*Conversion de l'adress Ip en texte bianire*/
	if(inet_pton(AF_INET,adresse,&sa.sin_addr)!=1) return -1;

	/*Connexion au serveur*/
	if(connect(sock,(struct sockaddr *)&sa,sizeof(sa))<0) return -1;
	return sock;
}
	
