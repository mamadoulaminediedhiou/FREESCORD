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

/** se connecter au serveur TCP d'adresse donnée en argument sous forme de
 * chaîne de caractère et au port donné en argument
 * retourne le descripteur de fichier de la socket obtenue ou -1 en cas
 * d'erreur. */
int connect_serveur_tcp(char *adresse, uint16_t port);

/**
 * Programme client TCP pour freescord
 * Ce client ce connecte à un serveur ,lit les entrées utilisateur
 * depuis le terminal,les envoie au serveur,puis affiche la reponse
 **/
int main(int argc, char *argv[])
{
	if(argc<2){
		perror("argc");
		exit(2);
	}
	int sock=connect_serveur_tcp(argv[1],PORT_FREESCORD);
	if(sock<0) exit(1);
	char buffer[1024];
	printf("saisissez une ligne:\n");

	/**
	 * Boucle principale
	 * lit une entrée utilisateur
	 * l'envoie au serveur
	 * lit la reponse du serveur
	 * puis l'affiche
	 */
	while(1){
		printf("💬️💬️");
		fflush(stdout);  /*Force l'affichege immediate*/
		ssize_t n;

		/**
		 * lecture depuis l'entré standad
		 * cett condition est vrai lorsque l'utilsateur
		 * tape la commande Ctrl-D
		**/
		if((n=read(0,buffer,sizeof(buffer)))<=0){
			char c[]="l'user s'est deconnecté.";
			write(sock,c,strlen(c));
			break; 
		}
		/**Envoie au serveur */
		write(sock,buffer,n);

		/*lecture de la reponse du serveur*/
		n=read(sock,buffer,n);
		if(n<0) break;
		buffer[n]='\0';
		printf("👁️‍🗨️️👁️‍🗨️️ %s\n",buffer);

	}
	close(sock);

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
	
