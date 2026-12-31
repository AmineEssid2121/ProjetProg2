// Application locale : le navigateur affiche la carte, le programme C gère les listes.
#ifdef CARTE
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <shellapi.h>
#include <bcrypt.h>
#define strnicmp _strnicmp
typedef SOCKET Prise;
#define fermer closesocket
#else
#include <arpa/inet.h>
#include <sys/select.h>
#include <unistd.h>
#include <signal.h>
#include <strings.h>
#define strnicmp strncasecmp
typedef int Prise;
#define INVALID_SOCKET (-1)
#define fermer close
#endif
#include <limits.h>
#include <errno.h>
#include <time.h>
#include <math.h>
#include <stdarg.h>
#include "the_head_of_the_project.h"

static listeZone zones;
static listecam camions;
static listeCont conteneurs;
static listeh historique;
static int nz,nc,collecte,version,fin;
static char cle[49],hote[64];
static time_t activite;

typedef struct repere {
    char type;
    int id,x,y;
    struct repere *suivant;
} Repere;
static Repere *plan;

static void liberer(void){
    while(zones.debut){
        noeudsZone *n=zones.debut;
        zones.debut=n->suivantZ;
        free(n);
    }
    while(conteneurs.debut){
        noeudsCont *n=conteneurs.debut;
        conteneurs.debut=n->suivantZ;
        free(n);
    }
    while(camions.debut){
        noeudsCam *n=camions.debut;
        camions.debut=n->suivantCa;
        free(n);
    }
    while(historique.debut){
        noeudsHist *n=historique.debut;
        historique.debut=n->suivantH;
        free(n);
    }
    while(plan){
        Repere *n=plan;
        plan=n->suivant;
        free(n);
    }
    nz=nc=collecte=0;
}
static noeudsZone **zone(int id){
    noeudsZone **p=&zones.debut;
    while(*p && (*p)->ElementZone.id_zone!=id)p=&(*p)->suivantZ;
    return p;
}
static noeudsCont **bac(int id){
    noeudsCont **p=&conteneurs.debut;
    while(*p && (*p)->ElementCont.id_cont!=id)p=&(*p)->suivantZ;
    return p;
}
static noeudsCam **camion(int id){
    noeudsCam **p=&camions.debut;
    while(*p && (*p)->ElementCam.id_cam!=id)p=&(*p)->suivantCa;
    return p;
}
static int existe(char k,int id){
    if(k=='z')return *zone(id)!=NULL;
    if(k=='c')return *bac(id)!=NULL;
    return k=='t' && *camion(id)!=NULL;
}
static int placer(char k,int id,int x,int y){
    Repere *r=plan;
    while(r && (r->type!=k || r->id!=id))r=r->suivant;
    if(!r){
        r=malloc(sizeof(*r));
        if(!r)return 0;
        r->suivant=plan;
        plan=r;
    }
    r->id=id;r->type=k;r->x=x;r->y=y;
    return 1;
}
static int lire(void){
    liberer();
    InitialiserListes(&zones,&conteneurs,&camions,&historique);
    if(!chargerDonnees(&zones,&conteneurs,&camions,&historique,&nz,&nc,&collecte))return 0;
    FILE *f=fopen("plan.txt","r");
    if(!f)return errno==ENOENT;
    int x,y,id,ok=1;
    char k,ligne[120];
    while(fgets(ligne,sizeof(ligne),f)){
        if(sscanf(ligne,"%c %d %d %d",&k,&id,&x,&y)!=4 || x< -1300 || x>1300 || y< -1300 || y>1300){
            ok=0;break;
        }
        if(existe(k,id) && !placer(k,id,x,y)){ok=0;break;}
    }
    if(ferror(f))ok=0;
    fclose(f);
    return ok;
}
static int ecrire(void){
    FILE *f=fopen("plan.txt.tmp","w");
    if(!f)return 0;
    for(Repere *r=plan;r;r=r->suivant)
        if(existe(r->type,r->id))fprintf(f,"%c %d %d %d\n",r->type,r->id,r->x,r->y);
    int ok=!ferror(f);
    if(fclose(f)!=0 || !ok)return 0;
    FILE *ancien=fopen("plan.txt.bak","r");
    if(ancien){fclose(ancien);return 0;}
    int avant=rename("plan.txt","plan.txt.bak")==0;
    if(!avant && errno!=ENOENT)return 0;
    if(rename("plan.txt.tmp","plan.txt")!=0){
        if(avant)rename("plan.txt.bak","plan.txt");
        return 0;
    }
    if(!sauvegarderDonnees(zones,conteneurs,camions,historique)){
        remove("plan.txt");
        if(avant)rename("plan.txt.bak","plan.txt");
        return 0;
    }
    if(avant)remove("plan.txt.bak");
    return 1;
}
static int entier(const char *s,int *n){
    char *end;
    errno=0;
    long v=strtol(s,&end,10);
    if(errno || s==end || *end || v<INT_MIN || v>INT_MAX)return 0;
    *n=(int)v;
    return 1;
}
static int volume(const char *s,float *v){
    char *end;
    errno=0;
    *v=strtof(s,&end);
    return !errno && end!=s && !*end && isfinite(*v) && *v>=0 && *v<=1e9f;
}
static const char *modifier(char *texte){
    char *v[13];
    int n=0,id,rev;
    const char *invalide="Saisie invalide.",*memoire="Memoire insuffisante.";
    if(strpbrk(texte,"\t\r"))return invalide;
    for(char *s=strtok(texte,"\n");s;s=strtok(NULL,"\n")){
        if(n>=13)return invalide;
        v[n++]=s;
    }
    if(n<4 || !entier(v[0],&rev) || !entier(v[3],&id) || strlen(v[2])!=1)return invalide;
    if(rev!=version)return "Une autre fenetre a modifie les donnees. Actualisez la page.";
    char k=*v[2];
    if(!strchr("zct",k))return invalide;
    int ajout=!strcmp(v[1],"add");
    if(ajout==existe(k,id))return ajout?"Identifiant deja utilise.":"Element introuvable.";
    if(!strcmp(v[1],"delete")){
        if(k=='z'){
            noeudsZone **p=zone(id),*a=*p;
            supprimerconteneurparzone(&conteneurs,id,&nc);
            supprimerCamionsParZone(&camions,id);
            *p=a->suivantZ;free(a);nz--;
        }else if(k=='t'){
            noeudsCam **p=camion(id),*a=*p;
            *p=a->suivantCa;free(a);
        }else{
            noeudsCont **p=bac(id),*a=*p;
            *p=a->suivantZ;free(a);nc--;
        }
        return NULL;
    }
    if(!strcmp(v[1],"collect") && k=='c'){
        int tid;
        if(n!=5 || !entier(v[4],&tid) || !*camion(tid))return invalide;
        Conteneur *c=&(*bac(id))->ElementCont;
        Camion *t=&(*camion(tid))->ElementCam;
        if(!c->etat || c->val_occup_cont<=0 || !t->etat_dispo ||
           t->max_occup_cam-t->val_occup_cam<c->val_occup_cont)return "Collecte impossible.";
        if(collecte==INT_MAX || !enregitrement_historrique_collecte(&historique,id,tid,
           &collecte,c->val_occup_cont,c->id_zone))return "Historique indisponible.";
        t->val_occup_cam+=c->val_occup_cont;
        c->val_occup_cont=0;
        return NULL;
    }
    if(!strcmp(v[1],"unload") && k=='t'){
        Camion *t=&(*camion(id))->ElementCam;
        if(t->val_occup_cam<=0 || t->nb_rotations==INT_MAX)return invalide;
        t->val_occup_cam=0;t->etat_dispo=true;t->nb_rotations++;
        return NULL;
    }
    int x,y;
    if((!ajout && strcmp(v[1],"edit")) || n<8 || !entier(v[4],&x) || !entier(v[5],&y) ||
        x< -1300 || x>1300 || y< -1300 || y>1300)return invalide;
    if(k=='z'){
        Zone z={0};
        if(n!=8 || strlen(v[6])>=sizeof(z.nom_zone) || strlen(v[7])>=sizeof(z.description))return invalide;
        z.id_zone=id;
        strcpy(z.nom_zone,v[6]);strcpy(z.description,v[7]);
        if(ajout)ajouterZoneTab(&zones,z,&nz);
        else (*zone(id))->ElementZone=z;
    }else{
        float max,occ;
        int zid,etat;
        if(n!=12 || !entier(v[7],&zid) || !*zone(zid) || !volume(v[8],&max) ||
           max<=0 || !volume(v[9],&occ) || occ>max || !entier(v[10],&etat) || (etat!=0&&etat!=1))
           return invalide;
        if(k=='c'){
            Conteneur c={0};
            if(strlen(v[6])>=sizeof(c.emplacement) || !volume(v[11],&c.val_notif_cont) ||
               c.val_notif_cont>max)return invalide;
            strcpy(c.emplacement,v[6]);c.id_cont=id;c.id_zone=zid;
            c.max_occup_cont=max;c.val_occup_cont=occ;c.etat=etat;
            if(ajout)ajouterConteneurTab(&conteneurs,c,&nc);
            else (*bac(id))->ElementCont=c;
        }else{
            Camion t={0};
            if(strlen(v[6])>=sizeof(t.matricule))return invalide;
            strcpy(t.matricule,v[6]);t.id_cam=id;t.id_zone=zid;
            t.max_occup_cam=max;t.val_occup_cam=occ;t.etat_dispo=etat;
            noeudsCam **p=camion(id);
            if(ajout){
                *p=malloc(sizeof(**p));
                if(!*p)return memoire;
                (*p)->suivantCa=NULL;
            }else t.nb_rotations=(*p)->ElementCam.nb_rotations;
            (*p)->ElementCam=t;
        }
    }
    if(!existe(k,id) || !placer(k,id,x,y))return memoire;
    return NULL;
}

static int envoyer(Prise s,const char *p,int n){
    while(n>0){
        int r=send(s,p,n,0);
        if(r<=0)return 0;
        p+=r;n-=r;
    }
    return 1;
}
static void entete(Prise s,int code,const char *type){
    char buf[660];
    snprintf(buf,sizeof(buf),"HTTP/1.1 %d %s\r\nContent-Type: %s\r\nCache-Control: no-store\r\n"
      "X-Content-Type-Options: nosniff\r\nReferrer-Policy: no-referrer\r\n"
      "Content-Security-Policy: default-src 'self'; style-src 'self' 'unsafe-inline'; frame-ancestors 'none'; object-src 'none'; base-uri 'none'\r\n"
      "Connection: close\r\n\r\n",code,code==200?"OK":"Error",type);
    envoyer(s,buf,(int)strlen(buf));
}
static void message(Prise s,int code,const char *msg){
    entete(s,code,"text/plain; charset=windows-1252");
    envoyer(s,msg,(int)strlen(msg));
}
static void ligne(Prise s,const char *format,...){
    char buf[540];
    va_list args;
    va_start(args,format);
    vsnprintf(buf,sizeof(buf),format,args);
    va_end(args);
    envoyer(s,buf,(int)strlen(buf));
}
static void etat(Prise s){
    entete(s,200,"text/plain; charset=windows-1252");
    ligne(s,"r\t%d\n",version);
    for(noeudsZone *p=zones.debut;p;p=p->suivantZ){
        Zone z=p->ElementZone;
        ligne(s,"z\t%d\t%s\t%s\n",z.id_zone,z.nom_zone,z.description);
    }
    for(noeudsCont *p=conteneurs.debut;p;p=p->suivantZ){
        Conteneur c=p->ElementCont;
        ligne(s,"c\t%d\t%s\t%d\t%.9g\t%.9g\t%d\t%.9g\n",c.id_cont,c.emplacement,c.id_zone,
              c.max_occup_cont,c.val_occup_cont,c.etat,c.val_notif_cont);
    }
    for(noeudsCam *p=camions.debut;p;p=p->suivantCa){
        Camion t=p->ElementCam;
        ligne(s,"t\t%d\t%s\t%d\t%.9g\t%.9g\t%d\t%d\n",t.id_cam,t.matricule,t.id_zone,
              t.max_occup_cam,t.val_occup_cam,t.etat_dispo,t.nb_rotations);
    }
    for(noeudsHist *p=historique.debut;p;p=p->suivantH){
        Historique h=p->ElementHis;
        for(char *c=h.date_hr_collecte.ch_date;*c;c++)if(*c=='\n')*c=' ';
        ligne(s,"h\t%d\t%d\t%d\t%d\t%.9g\t%s\n",h.id_collect,h.id_cont,h.id_cam,h.id_zone,
              h.volume_collecte,h.date_hr_collecte.ch_date);
    }
    for(Repere *p=plan;p;p=p->suivant)
        if(existe(p->type,p->id))ligne(s,"p\t%d\t%c\t%d\t%d\n",p->id,p->type,p->x,p->y);
}
static void fichier(Prise s,const char *nom,const char *type){
    FILE *f=fopen(nom,"rb");
    if(!f){message(s,404,"Fichier absent.");return;}
    entete(s,200,type);
    char buf[8192];
    size_t n;
    while((n=fread(buf,1,sizeof(buf),f))>0 && envoyer(s,buf,(int)n)){}
    fclose(f);
}
static int champ(const char *buf,const char *name,char *value,int max){
    const char *p=strstr(buf,"\r\n");
    size_t n=strlen(name);
    while(p){
        p+=2;
        const char *q=strstr(p,"\r\n");
        if(!q)return 0;
        if((size_t)(q-p)>n && p[n]==':' && !strnicmp(p,name,n)){
            p+=n+1;
            while(p<q && *p==' ')p++;
            if(q-p>=max)return 0;
            memcpy(value,p,q-p);value[q-p]=0;
            return 1;
        }
        p=q;
    }
    return 0;
}
static void traiter(Prise s){
    char buf[16384],val[128],*body=NULL;
    int total=0;
    while(!body && total<14000){
        int n=recv(s,buf+total,14000-total,0);
        if(n<=0)return;
        total+=n;buf[total]=0;
        body=strstr(buf,"\r\n\r\n");
    }
    if(!body)return;
    body[2]=0;body+=4;
    if(!champ(buf,"Host",val,sizeof(val)) || strcmp(val,hote)){
        message(s,403,"Adresse refusee.");return;
    }
    if(!strncmp(buf,"GET / ",6)){fichier(s,"index.html","text/html; charset=utf-8");return;}
    if(!strncmp(buf,"GET /plan.js ",13)){fichier(s,"plan.js","text/javascript; charset=utf-8");return;}
    if(!strncmp(buf,"GET /app.js ",12)){fichier(s,"app.js","text/javascript; charset=utf-8");return;}
    if(!strncmp(buf,"GET /style.css ",15)){fichier(s,"style.css","text/css; charset=utf-8");return;}
    if(!strncmp(buf,"GET /favicon.ico ",17)){fichier(s,"collecte.ico","image/x-icon");return;}
    if(strncmp(buf,"POST /api ",10) || !champ(buf,"X-Collecte",val,sizeof(val)) || strcmp(val,cle)){
        message(s,403,"Session invalide. Relancez Collecte.");return;
    }
    int taille;
    if(!champ(buf,"Content-Length",val,sizeof(val))||!entier(val,&taille)||taille<=0||taille>1200){
        message(s,400,"Taille invalide.");return;
    }
    int lu=total-(int)(body-buf);
    while(lu<taille){
        int n=recv(s,body+lu,taille-lu,0);
        if(n<=0)return;
        lu+=n;
    }
    body[taille]=0;
    activite=time(NULL);
    if(!strcmp(body,"quit")){fin=1;message(s,200,"OK");return;}
    if(!strcmp(body,"ping")){message(s,200,"OK");return;}
    if(!lire()){message(s,500,"Sauvegarde manquante ou illisible.");return;}
    if(strcmp(body,"read")){
        const char *erreur=modifier(body);
        if(erreur){message(s,400,erreur);return;}
        if(!ecrire()){message(s,500,"Sauvegarde impossible. Verifiez les fichiers.");return;}
        version++;
    }
    etat(s);
}

int main(void){
    unsigned char alea[24];
#ifdef _WIN32
    WCHAR chemin[MAX_PATH];
    DWORD n=GetModuleFileNameW(NULL,chemin,MAX_PATH);
    if(!n || n>=MAX_PATH || !wcsrchr(chemin,L'\\'))return 1;
    wcsrchr(chemin,L'\\')[1]=0;
    if(!SetCurrentDirectoryW(chemin))return 1;
    HANDLE verrou=CreateFileA("collecte.lock",GENERIC_WRITE|DELETE,0,NULL,CREATE_NEW,FILE_FLAG_DELETE_ON_CLOSE,NULL);
    if(verrou==INVALID_HANDLE_VALUE){
        MessageBoxA(NULL,"Fermez la session en cours ou verifiez les droits du dossier.","Collecte",MB_OK);
        return 1;
    }
    WSADATA ws;
    if(WSAStartup(MAKEWORD(2,2),&ws) || BCryptGenRandom(NULL,alea,sizeof(alea),BCRYPT_USE_SYSTEM_PREFERRED_RNG))return 1;
#else
    signal(SIGPIPE,SIG_IGN);
    FILE *rnd=fopen("/dev/urandom","rb");
    if(!rnd || fread(alea,1,sizeof(alea),rnd)!=sizeof(alea))return 1;
    fclose(rnd);
#endif
    for(int i=0;i<24;i++)sprintf(cle+2*i,"%02x",alea[i]);
    Prise serveur=socket(AF_INET,SOCK_STREAM,0);
    struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
#ifdef _WIN32
    int longueur=sizeof(addr);
#else
    socklen_t longueur=sizeof(addr);
#endif
    if(serveur==INVALID_SOCKET || bind(serveur,(struct sockaddr*)&addr,sizeof(addr)) ||
       getsockname(serveur,(struct sockaddr*)&addr,&longueur) || listen(serveur,8))return 1;
    char url[160];
    snprintf(hote,sizeof(hote),"127.0.0.1:%d",ntohs(addr.sin_port));
    snprintf(url,sizeof(url),"http://%s/#%s",hote,cle);
    puts("Collecte | ENIT\nGardez cette fenetre ouverte. Pour terminer, cliquez sur Quitter dans la carte.");
    printf("%s\n",url);fflush(stdout);
#ifdef _WIN32
    ShellExecuteA(NULL,"open",url,NULL,NULL,SW_SHOWNORMAL);
#endif
    activite=time(NULL);
    while(!fin && time(NULL)-activite<1800){
        fd_set set;
        FD_ZERO(&set);FD_SET(serveur,&set);
        struct timeval wait={2,0};
        if(select((int)serveur+1,&set,NULL,NULL,&wait)<=0)continue;
        Prise s=accept(serveur,NULL,NULL);
        if(s==INVALID_SOCKET)continue;
#ifdef _WIN32
        DWORD delai=900;
#else
        struct timeval delai={0,900000};
#endif
        setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,(const char*)&delai,sizeof(delai));
        setsockopt(s,SOL_SOCKET,SO_SNDTIMEO,(const char*)&delai,sizeof(delai));
        traiter(s);fermer(s);
    }
    fermer(serveur);liberer();
#ifdef _WIN32
    WSACleanup();CloseHandle(verrou);
#endif
    return 0;
}
#endif
