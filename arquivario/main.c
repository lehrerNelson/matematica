#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/file.h>
static void field(const char*b,const char*k,char*o,size_t n){o[0]=0;char p[64];snprintf(p,sizeof p,"%s=",k);const char*s=strstr(b,p);if(!s)return;s+=strlen(p);size_t i=0;while(s[i]&&s[i]!='&'&&s[i]!=' '&&s[i]!='\r'&&s[i]!='\n'&&i<n-1){o[i]=s[i]=='+'?' ':s[i];i++;}o[i]=0;}
int main(void){int srv=socket(AF_INET,SOCK_STREAM,0),on=1;setsockopt(srv,SOL_SOCKET,SO_REUSEADDR,&on,sizeof on);
struct sockaddr_in a={0};a.sin_family=AF_INET;a.sin_addr.s_addr=INADDR_ANY;a.sin_port=htons(8082);
if(bind(srv,(struct sockaddr*)&a,sizeof a)||listen(srv,16))return 1;
for(;;){int c=accept(srv,NULL,NULL);if(c<0)continue;char buf[8192]={0};recv(c,buf,sizeof buf-1,0);
char nome[128],sob[128],idade[16],email[256];field(buf,"nome",nome,sizeof nome);field(buf,"sobrenome",sob,sizeof sob);field(buf,"idade",idade,sizeof idade);field(buf,"email",email,sizeof email);
FILE*f=fopen("/dados/cadastros.txt","a+");int seq=1;if(f){flock(fileno(f),LOCK_EX);char line[1024];rewind(f);while(fgets(line,sizeof line,f))seq++;
fprintf(f,"%04d-a\t%s\t%s\t%s\t%s\tpendente\n",seq,nome,sob,idade,email);fflush(f);fsync(fileno(f));flock(fileno(f),LOCK_UN);fclose(f);}
char out[256];snprintf(out,sizeof out,"HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nAccess-Control-Allow-Origin: *\r\n\r\n%04d-a\n",seq);send(c,out,strlen(out),0);close(c);}}
