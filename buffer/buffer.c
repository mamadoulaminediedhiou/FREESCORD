#include "buffer.h"
#include<stdio.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

/**
 * Structure representant un buffer de lecture
 * 
 * ce buffer permet de lire efficament depuis un descripteur de fichier
 * en evitant les appels systeme read() trop frequents
 * 
 * le principe:
 * On lit un bloc de donnée depuis le fichier dans data
 * on consomme les carcteres un par un avec buff_fgetc()
 * Quant le buffer est vide ,on recharge avec read()
 **/
struct buffer {
	int fd;     	/*descripteur de fichier*/
	size_t buffsz; 	/*TAille maximale du buffer*/
	char *data;		/*zone memoire contenant les données*/
	size_t len;  	/*Nombre d'octet disponible dans data*/
	size_t pos;  	/*POsition actuelle de lecture dans data.indice du prochain caractere a lire*/
	int eof;		/*indique si la fin du fichier a été atteinte. 1=atteinte,0 pas encore */
};

/**
 * Créer un buffer de taille buffsz pour les lectures
 *associées au fichier fd
 **/
buffer *buff_create(int fd, size_t buffsz)
{
	buffer *res=malloc(sizeof(buffer));
	if(!res){
		perror("malloc");
		exit(2);
	}
	res->data=malloc(buffsz);
		if(!res->data){
		perror("malloc");
		exit(2);
	}
	res->fd=fd;
	res->len=0;
	res->pos=0;
	res->buffsz=buffsz;
	res->eof=0;
	return res;
}

/**
 *  Retourner le prochain caractère à lire ou EOF (-1) si la fin
 * du fichier est atteinte.
 *
 * Cette fonction appellera l'appel système read si tous les octets
 * du buffer ont déjà été consommés 
 **/
int buff_getc(buffer *b)
{
	if(b==NULL || b->fd<0) return EOF;
	if(b->pos>=b->len){
		ssize_t n=read(b->fd,b->data,b->buffsz);
		if(n<=0) {
			b->eof=1;
			return EOF;
		}
		b->len=n;
		b->pos=0;
		
	}
	return (unsigned char)b->data[b->pos++];
}
	
/** 
 * Remettre le caractère c dans le buffer.
 * Le résultat n'est garanti que pour un seul caractère.
 * retourne le caractère c.
 **/
int buff_ungetc(buffer *b, int c)
{
	if(b==NULL || b->pos==0) return EOF;
	b->data[--(b->pos)]=c;
	return c;
}

/** Libérer le buffer buff et toute la mémoire associée. */
void buff_free(buffer *b)
{
	if(b!=NULL){
		free(b->data);
		free(b);
		b=NULL;
	}
}

/** Retourner 1 si la lecture a atteint la fin du fichier, 0 sinon */
int buff_eof(const buffer *buff)
{
	return buff->eof;

}

/** Retourner 1 si des octets sont disponibles dans le buffer sans lecture du
 * fichier */
int buff_ready(const buffer *buff)
{
	return (buff->pos<buff->len);
}

/** 
 * Lire au plus size - 1 caractère dans le buffer b et les stocker dans le
 * tableau dest qui devrait pouvoir contenir au moins size octets.
 * La lecture s'arrête après une fin de fichier ou le caractère de fin de ligne
 * '\n'. Si une fin de ligne '\n' est lue, elle est stocké dans dest. Retourne
 * buf en cas de succès, NULL en cas d'erreur, ou si la fin du fichier est
 * atteinte sans que des caractères aient été lus. 
 **/
char *buff_fgets(buffer *b, char *dest, size_t size)
{
	if(b==NULL || dest==NULL || size==0) return NULL;
	int c;
	int i=0;
	while(i<size){
		c=buff_getc(b);
		/*si la fin de fichier est atteinte*/
		if(c==EOF) {
			/*si aucun octet est lue*/
			if(i==0) return NULL;
			break;
		}
		/*si la fin d'une ligne est atteinte,on arrete la lecture*/
		if(c=='\n'){
			dest[i++]=c;
			break;

		}
		dest[i++]=c;
	}
	dest[i]='\0';
	return dest;

}

/**
 * Lire au plus size - 1 caractère dans le buffer b et les stocker dans le
 * tableau dest qui devrait pouvoir contenir au moins size octets.
 * La lecture s'arrête après une fin de fichier ou les deux caractères '\r'
 * suivi de '\n'. Si une fin de ligne "\r\n" est lue, elle est stocké dans dest.
 * Retourne buf en cas de succès, NULL en cas d'erreur, ou si la fin du fichier
 * est atteinte sans que des caractères aient été lus.
 **/
char *buff_fgets_crlf(buffer *b, char *dest, size_t size)
{
	if(b==NULL || dest==NULL || size<0) return NULL;
	int i=0;
	int c;
	while(i<size-1){
		c=buff_getc(b);
		if(c==EOF){
			if(i==0) return NULL;
			break;
		}
		dest[i++]=c;
		if(c=='\r' ){
			int next=buff_getc(b);
			if(next=='\n'){
				dest[i++]=next;
				break;
			}
			else{
				buff_ungetc(b,next);
			}
		}
	}
	dest[i]='\0';
	return dest;
}
	