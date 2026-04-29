#include <string.h>
char *crlf_to_lf(char *line_with_crlf)
{
	if(line_with_crlf==NULL) return NULL;
	int i=0;
    while(line_with_crlf[i]!='\r' && line_with_crlf[i]!='\0'){
        i++;
    }
	line_with_crlf[i]='\0';
    return line_with_crlf;

}

char *lf_to_crlf(char *line_with_lf)
{
	if(line_with_lf==NULL) return NULL;
	int i=0;
	while(line_with_lf[i]!='\n' && line_with_lf[i]!='\0'){
		i++;

	}
	line_with_lf[i++]='\r';
	line_with_lf[i++]='\n';
	line_with_lf[i]='\0';
	/* pour éviter les warnings de variable non utilisée */
	return line_with_lf;
}
