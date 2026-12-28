/* Rock Ritmo: jogo de ritmo original. Notas coloridas F1-F5 sincronizadas
   ao rock livre sintetizado na pagina (140 BPM). Niveis: 0 facil,
   1 normal, 2 dificil; comeco mais leve em todos. Sem assets copiados. */
#define MAXN 160
static double nt[MAXN]; static int nl[MAXN], ns[MAXN], n;
static double t, janela, perfeito;
static int score, combo, maxcombo, hits, misses, state, judge, prevkeys, nivel;
static double judget;
static double dabs(double x){ return x<0?-x:x; }
void init(int lv){
  static const int pat[16]={0,2,4,2,1,3,4,3,0,1,2,3,4,3,2,1};
  double beat=60.0/140.0; n=0; t=0; score=0; combo=0; maxcombo=0;
  hits=0; misses=0; state=0; judge=0; judget=-9; prevkeys=0;
  nivel=lv<0?0:lv>2?2:lv;
  janela=nivel==0?0.24:nivel==1?0.17:0.12;
  perfeito=nivel==0?0.10:nivel==1?0.07:0.05;
  for(int bar=0;bar<8;bar++){
    /* comeco facil: primeiros compassos so nos tempos fortes */
    int passo=(nivel==0&&bar<4)?2:(nivel==1&&bar<2)?2:1;
    for(int i=0;i<8;i+=passo){
      int k=bar*8+i;
      nt[n]=2.0+(bar*4+i*0.5)*beat;
      nl[n]=pat[(k*5+bar)%16];
      ns[n]=0; n++;
    }
    if(nivel==2&&bar>=4){ /* dificil: notas extras no contratempo */
      for(int i=0;i<8;i+=2){
        nt[n]=2.0+(bar*4+i*0.5+0.25)*beat;
        nl[n]=pat[(bar*8+i+7)%16];
        ns[n]=0; n++;
      }
    }
  }
  /* ordena por tempo (extras do dificil) */
  for(int a=0;a<n;a++)for(int b=a+1;b<n;b++)if(nt[b]<nt[a]){
    double tt=nt[a];nt[a]=nt[b];nt[b]=tt;
    int tl=nl[a];nl[a]=nl[b];nl[b]=tl;
  }
}
void step(double dt,int keys){
  if(state) return;
  t+=dt;
  int pressed=keys & ~prevkeys; prevkeys=keys;
  for(int lane=0;lane<5;lane++){
    if(pressed & (1<<lane)){
      int best=-1; double bd=9;
      for(int i=0;i<n;i++) if(ns[i]==0 && nl[i]==lane){
        double d=dabs(nt[i]-t); if(d<bd){bd=d;best=i;}
      }
      if(best>=0 && bd<janela){
        ns[best]=1; hits++; combo++; if(combo>maxcombo)maxcombo=combo;
        judge=bd<perfeito?1:2; judget=t;
        score+=(judge==1?300:100)*(1+combo/10);
      } else { combo=0; judge=3; judget=t; }
    }
  }
  for(int i=0;i<n;i++) if(ns[i]==0 && t>nt[i]+janela){
    ns[i]=2; misses++; combo=0; judge=3; judget=t;
  }
  if(t>nt[n-1]+1.2) state=1;
}
int note_count(void){return n;}
int note_lane(int i){return nl[i];}
double note_time(int i){return nt[i];}
int note_state(int i){return ns[i];}
double get_time(void){return t;}
int get_score(void){return score;}
int get_combo(void){return combo;}
int get_maxcombo(void){return maxcombo;}
int get_hits(void){return hits;}
int get_misses(void){return misses;}
int get_state(void){return state;}
int get_judge(void){return judge;}
double get_judget(void){return judget;}
int get_nivel(void){return nivel;}
