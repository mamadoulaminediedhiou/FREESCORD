#include "user.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include<netinet/in.h>
#include <sys/socket.h>

/** accepter une connection TCP depuis la socket d'écoute sl et retourner un
 * pointeur vers un struct user, dynamiquement alloué et convenablement
 * initialisé */
struct user *user_accept(int sl)
{
	struct user *res=malloc(sizeof(struct user));
	if(res==NULL){
		perror("malloc");
		exit(2);
	}

	
	res->address=malloc(sizeof(struct sockaddr_in));
	if(res->address==NULL){
		perror("sockaddr_in");
		exit(2);
	}
	res->addr_len=sizeof(struct sockaddr_in);
	res->sock=accept(sl,res->address,&res->addr_len);
	res->nickname=malloc(100);
	return res;

}

/** libérer toute la mémoire associée à user */
void user_free(struct user *user)
{
	if(user!=NULL){
		if(user->sock>=0) close(user->sock);
		if(user->address!=NULL) free(user->address);
		free(user);
	}
}
		
