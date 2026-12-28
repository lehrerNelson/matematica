/* Rock Ritmo: jogo de ritmo original. Notas coloridas F1-F5 sincronizadas
   ao rock livre sintetizado na pagina (140 BPM). Sem assets copiados. */
#define MAXN 128
static double nt[MAXN]; static int nl[MAXN], ns[MAXN], n;
static double t; static int score, combo, maxcombo, hits, misses, state, judge, prevkeys;
static double judget;
static double dabs(double x){ return x<0?-x:x; }
void init(void){
  static const int pat[16]={0,2,4,2,1,3,4,3,0,1,2,3,4,3,2,1};
  double beat=60.0/140.0; n=0; t=0; score=0; combo=0; maxcombo=0;
  hits=0; misses=0; state=0; judge=0; judget=-9; prevkeys=0;
  for(int bar=0;bar<8;bar++){
    for(int i=0;i<8;i++){
      int k=bar*8+i;
      nt[n]=2.0+(bar*4+i*0.5)*beat;
      nl[n]=pat[(k*5+bar)%16];
      ns[n]=0; n++;
    }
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
      if(best>=0 && bd<0.16){
        ns[best]=1; hits++; combo++; if(combo>maxcombo)maxcombo=combo;
        judge=bd<0.07?1:2; judget=t;
        score+=(judge==1?300:100)*(1+combo/10);
      } else { combo=0; judge=3; judget=t; }
    }
  }
  for(int i=0;i<n;i++) if(ns[i]==0 && t>nt[i]+0.16){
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
