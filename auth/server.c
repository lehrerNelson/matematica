#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <time.h>
static void sendall(int c,const char*s){send(c,s,strlen(s),0);}
int main(void){
 int srv=socket(AF_INET,SOCK_STREAM,0),on=1;setsockopt(srv,SOL_SOCKET,SO_REUSEADDR,&on,sizeof on);
 struct sockaddr_in a={0};a.sin_family=AF_INET;a.sin_addr.s_addr=INADDR_ANY;a.sin_port=htons(8081);
 if(bind(srv,(struct sockaddr*)&a,sizeof a)||listen(srv,16)){perror("bind");return 1;}
 for(;;){int c=accept(srv,NULL,NULL);if(c<0)continue;char buf[8192]={0};recv(c,buf,sizeof buf-1,0);
  char email[256]={0};char*p=strstr(buf,"email=");
  if(p){sscanf(p+6,"%255[^& \r\n]",email);
   char code[8];snprintf(code,sizeof code,"%06d",(int)((time(NULL)*1103515245+12345)%1000000));
   char cmd[1024];snprintf(cmd,sizeof cmd,
    "printf 'Subject: Confirme seu e-mail\\n\\nSeu codigo: %s\\n' | ssmtp '%s'",code,email);
   system(cmd);
   char cmd2[1024];snprintf(cmd2,sizeof cmd2,
    "printf 'Subject: Nova inscricao no site de matematica\n\nNovo cadastro: %s\n' | ssmtp 'almeida.junior.nelson@escola.pr.gov.br'",email);
   system(cmd2);
   sendall(c,"HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nAccess-Control-Allow-Origin: *\r\n\r\ncodigo enviado\n");
  }else sendall(c,"HTTP/1.1 400 Bad Request\r\nAccess-Control-Allow-Origin: *\r\n\r\nemail ausente\n");
  close(c);}
}
