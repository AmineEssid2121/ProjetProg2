#ifdef INTERFACE
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <stdarg.h>
#include <windows.h>
#include <commctrl.h>
#include <limits.h>
#include <math.h>
#include <errno.h>
#include "the_head_of_the_project.h"

static listeZone LZ;
static listeCont LC;
static listecam LCa;
static listeh LH;
static int nb_zones, nb_cont, id_coll;

enum { ALERTES, ZONES, CONTENEURS, CAMIONS, HISTORIQUE, STATS };
enum { AJOUT = 20, MODIF, SUPPR, VIDER, DECHARGER, BASCULE, SAUVER, FILTRE, RECHERCHE };
static const char *titres[] = {"Alertes", "Zones", "Conteneurs", "Camions", "Historique", "Statistiques"};
static HWND fen, tableau, filtre, recherche, actions[7], nav[6], vide, champs[7];
static HFONT normal, gras, grand;
static int page, parCamion, modification, attente;
static void *choisi;
static HINSTANCE instance;
static HBRUSH fond, blanc;
#define VERT RGB(0,114,95)
#define NUIT RGB(19,48,55)
#define ENCRE RGB(24,50,59)
#define GRIS RGB(80,103,112)
#define CLAIR RGB(242,246,246)
#define BLANC RGB(255,255,255)

static void erreur(HWND parent, const char *msg) {
    MessageBox(parent, msg, "Collecte", MB_OK | MB_ICONWARNING);
}

static HWND controle(HWND parent, const char *type, const char *txt, DWORD style,
                     int id, int x, int y, int w, int h) {
    HWND c = CreateWindowEx(0,type,txt,WS_CHILD|WS_VISIBLE|style,x,y,w,h,
                            parent,(HMENU)(INT_PTR)id,instance,NULL);
    SendMessage(c,WM_SETFONT,(WPARAM)normal,TRUE);
    return c;
}

static void texte(HDC dc, HFONT police, COLORREF couleur, RECT r, const char *s) {
    SelectObject(dc,police);
    SetTextColor(dc,couleur);
    SetBkMode(dc,TRANSPARENT);
    DrawText(dc,s,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS);
}

static void cadre(HDC dc, RECT r, COLORREF couleur, int rayon) {
    HBRUSH b = CreateSolidBrush(couleur);
    HGDIOBJ ancien = SelectObject(dc,b), pen = SelectObject(dc,GetStockObject(NULL_PEN));
    RoundRect(dc,r.left,r.top,r.right,r.bottom,rayon,rayon);
    SelectObject(dc,pen);
    SelectObject(dc,ancien);
    DeleteObject(b);
}

static void bouton(DRAWITEMSTRUCT *d) {
    int id = d->CtlID;
    int menu = id >= 100 && id < 106;
    int actif = menu ? id == 100+page : id == AJOUT || id == VIDER || id == DECHARGER;
    char s[100];
    GetWindowText(d->hwndItem,s,sizeof(s));
    RECT r = d->rcItem;
    cadre(d->hDC,r,menu ? NUIT : CLAIR,0);
    cadre(d->hDC,r,(d->itemState & ODS_SELECTED) ? GRIS :
          actif ? VERT : menu ? NUIT : RGB(222,234,233),10);
    r.left += 13;
    texte(d->hDC,gras,actif || menu ? BLANC : id == SUPPR ? RGB(170,44,43) : ENCRE,r,s);
    if (d->itemState & ODS_FOCUS) DrawFocusRect(d->hDC,&r);
}

static int alerte(Conteneur c) {
    return c.val_occup_cont >= c.val_notif_cont || c.val_occup_cont >= c.max_occup_cont;
}

static void accueil(HDC dc) {
    RECT r;
    GetClientRect(fen,&r);
    int largeur = r.right;
    FillRect(dc,&r,fond);
    r.right=196;
    cadre(dc,r,NUIT,0);
    texte(dc,grand,BLANC,(RECT){21,20,190,60},"Collecte");
    texte(dc,normal,RGB(144,213,196),(RECT){22,58,195,84},"Gestion des déchets");
    texte(dc,gras,BLANC,(RECT){22,r.bottom-54,190,r.bottom-22},"ENIT   /   1A TEL");
    texte(dc,grand,ENCRE,(RECT){222,12,540,60},titres[page]);
    texte(dc,normal,attente ? RGB(185,64,30) : VERT,
          (RECT){largeur-370,20,largeur-156,54},attente ? "Sauvegarde en attente" : "Données à jour");

    int urgents=0, libres=0, total=0;
    float volume=0;
    for (noeudsCont *p=LC.debut;p;p=p->suivantZ) urgents+=alerte(p->ElementCont);
    for (noeudsCam *p=LCa.debut;p;p=p->suivantCa) {
        total++;
        libres+=p->ElementCam.etat_dispo;
    }
    for (noeudsHist *p=LH.debut;p;p=p->suivantH) volume+=p->ElementHis.volume_collecte;
    const char *labels[]={"Conteneurs","En alerte","Camions disponibles","Volume collecté"};
    char valeurs[4][64];
    sprintf(valeurs[0],"%d",nb_cont);
    sprintf(valeurs[1],"%d",urgents);
    sprintf(valeurs[2],"%d / %d",libres,total);
    snprintf(valeurs[3],64,"%.1f L",volume);
    int w=(largeur-232)/4;
    for(int i=0;i<4;i++) {
        int x=222+i*w;
        COLORREF couleur = i==1 && urgents ? RGB(174,69,20) : VERT;
        cadre(dc,(RECT){x,71,x+w-12,157},BLANC,14);
        cadre(dc,(RECT){x+12,87,x+17,141},couleur,4);
        texte(dc,normal,GRIS,(RECT){x+27,79,x+w-15,106},labels[i]);
        texte(dc,grand,couleur,(RECT){x+26,104,x+w-14,148},valeurs[i]);
    }
    const char *aide[]={"Priorité aux conteneurs les plus remplis","Liste des zones",
        "Conteneurs par taux de remplissage décroissant","Flotte de collecte",
        "Collectes les plus récentes en premier",parCamion?"Bilan par camion":"Bilan par zone"};
    texte(dc,gras,ENCRE,(RECT){223,218,largeur-20,255},aide[page]);
}

static void option(HWND liste, const char *s, int id) {
    int i=(int)SendMessage(liste,CB_ADDSTRING,0,(LPARAM)s);
    SendMessage(liste,CB_SETITEMDATA,i,id);
}

static int identifiant(HWND liste) {
    int i=(int)SendMessage(liste,CB_GETCURSEL,0,0);
    return (int)SendMessage(liste,CB_GETITEMDATA,i,0);
}

static void zones(HWND liste, int id, int toutes) {
    char s[100];
    SendMessage(liste,CB_RESETCONTENT,0,0);
    if(toutes) option(liste,"Toutes les zones",0);
    int choix=0, i=toutes;
    for(noeudsZone *p=LZ.debut;p;p=p->suivantZ,i++) {
        Zone z=p->ElementZone;
        sprintf(s,"%d - %s",z.id_zone,z.nom_zone);
        option(liste,s,z.id_zone);
        if(!toutes && z.id_zone==id) choix=i;
    }
    SendMessage(liste,CB_SETCURSEL,choix,0);
}

static char *nomZone(int id) {
    for(noeudsZone *p=LZ.debut;p;p=p->suivantZ)
        if(p->ElementZone.id_zone==id) return p->ElementZone.nom_zone;
    return "Zone supprimée";
}

// Une ligne garde l'adresse de son noeud, même après filtrage.
static void ligne(void *noeud, int zone, const char *format, ...) {
    char s[640], mot[100];
    if(SendMessage(filtre,CB_GETCURSEL,0,0)>0 && zone!=identifiant(filtre)) return;
    va_list args;
    va_start(args,format);
    vsnprintf(s,sizeof(s),format,args);
    va_end(args);
    GetWindowText(recherche,mot,sizeof(mot));
    if(*mot) {
        char copie[640];
        strcpy(copie,s);
        if(!strstr(CharLower(copie),CharLower(mot))) return;
    }
    LVITEM item={0};
    item.mask=LVIF_TEXT|LVIF_PARAM;
    item.iItem=ListView_GetItemCount(tableau);
    item.lParam=(LPARAM)noeud;
    char *debut=s;
    for(int col=0;debut;col++) {
        char *suite=strchr(debut,'\t');
        if(suite) *suite++=0;
        item.pszText=debut;
        if(!col) ListView_InsertItem(tableau,&item);
        else ListView_SetItemText(tableau,item.iItem,col,debut);
        debut=suite;
    }
}

static void afficher(void) {
    SendMessage(tableau,WM_SETREDRAW,FALSE,0);
    ListView_DeleteAllItems(tableau);
    if(page==ZONES || (page==STATS && !parCamion)) {
        for(noeudsZone *p=LZ.debut;p;p=p->suivantZ) {
            Zone z=p->ElementZone;
            int n=0;
            float occ=0,cap=0,volume=0;
            for(noeudsCont *q=LC.debut;q;q=q->suivantZ)
                if(q->ElementCont.id_zone==z.id_zone) {
                    n++;
                    occ+=q->ElementCont.val_occup_cont;
                    cap+=q->ElementCont.max_occup_cont;
                }
            for(noeudsHist *h=LH.debut;h;h=h->suivantH)
                if(h->ElementHis.id_zone==z.id_zone) volume+=h->ElementHis.volume_collecte;
            if(page==ZONES)
                ligne(p,z.id_zone,"%d\t%s\t%s\t%d",z.id_zone,z.nom_zone,z.description,n);
            else ligne(p,z.id_zone,"%d\t%s\t%d\t%.1f / %.1f L\t%.1f %%\t%.1f L",
                       z.id_zone,z.nom_zone,n,occ,cap,cap>0?100*occ/cap:0,volume);
        }
    } else if(page==CONTENEURS || page==ALERTES) {
        for(noeudsCont *p=LC.debut;p;p=p->suivantZ) {
            Conteneur c=p->ElementCont;
            if(page==ALERTES && !alerte(c)) continue;
            const char *etat=!c.etat?"En panne":c.val_occup_cont>=c.max_occup_cont?
                "Saturé":alerte(c)?"Alerte":"Actif";
            ligne(p,c.id_zone,"%d\t%s\t%s\t%.1f / %.1f L\t%.1f %%\t%.1f L\t%s",
                  c.id_cont,c.emplacement,nomZone(c.id_zone),c.val_occup_cont,c.max_occup_cont,
                  tauxRemplissageConteneur(c),c.val_notif_cont,etat);
        }
    } else if(page==CAMIONS || page==STATS) {
        for(noeudsCam *p=LCa.debut;p;p=p->suivantCa) {
            Camion c=p->ElementCam;
            if(page==CAMIONS)
                ligne(p,c.id_zone,"%d\t%s\t%s\t%.1f / %.1f L\t%.1f %%\t%s\t%d",c.id_cam,
                      c.matricule,nomZone(c.id_zone),c.val_occup_cam,c.max_occup_cam,
                      c.max_occup_cam>0?100*c.val_occup_cam/c.max_occup_cam:0,
                      c.etat_dispo?"Disponible":"Indisponible",c.nb_rotations);
            else {
                int n=0;
                float v=0;
                for(noeudsHist *h=LH.debut;h;h=h->suivantH)
                    if(h->ElementHis.id_cam==c.id_cam) {
                        v+=h->ElementHis.volume_collecte;
                        n++;
                    }
                ligne(p,c.id_zone,"%d\t%s\t%d\t%.1f L\t%d",c.id_cam,c.matricule,n,v,c.nb_rotations);
            }
        }
    } else {
        for(noeudsHist *p=LH.debut;p;p=p->suivantH) {
            Historique h=p->ElementHis;
            char date[100];
            strcpy(date,h.date_hr_collecte.ch_date);
            for(char *q=date;*q;q++) if(*q=='\n') *q=' ';
            ligne(p,h.id_zone,"%d\t%s\t%d\t%d\t%d\t%.1f L",h.id_collect,date,h.id_cont,h.id_cam,h.id_zone,h.volume_collecte);
        }
    }
    SendMessage(tableau,WM_SETREDRAW,TRUE,0);
    InvalidateRect(tableau,NULL,TRUE);
    SetWindowText(vide,GetWindowTextLength(recherche) || SendMessage(filtre,CB_GETCURSEL,0,0)>0 ?
        "Aucun résultat pour ce filtre." : !LZ.debut && !LH.debut ?
        "Commencez par ajouter une zone dans le menu Zones." :
        page==ALERTES ? "Aucun conteneur en alerte." : "Aucun élément à afficher.");
    ShowWindow(vide,ListView_GetItemCount(tableau)?SW_HIDE:SW_SHOW);
    InvalidateRect(fen,NULL,FALSE);
}

static void sauvegarder(void) {
    attente=!sauvegarderDonnees(LZ,LC,LCa,LH);
    InvalidateRect(fen,NULL,FALSE);
    if(attente) erreur(fen,"Écriture impossible. Vérifiez les droits du dossier et les fichiers .bak.");
}

static int entier(HWND champ, int *v) {
    char s[50], *fin;
    GetWindowText(champ,s,sizeof(s));
    errno=0;
    long n=strtol(s,&fin,10);
    if(fin==s || *fin || errno || n<INT_MIN || n>INT_MAX) return 0;
    *v=(int)n;
    return 1;
}

static int volume(HWND champ, float *v) {
    char s[50], *fin;
    GetWindowText(champ,s,sizeof(s));
    char *virgule=strchr(s,',');
    if(virgule) *virgule='.';
    errno=0;
    *v=strtof(s,&fin);
    return fin!=s && !*fin && !errno && isfinite(*v) && *v>=0;
}

static int saisie(HWND champ, char *s, int taille) {
    GetWindowText(champ,s,taille);
    return s[strspn(s," ")]!=0 && !strpbrk(s,"\t\r\n");
}

static HWND champ(HWND d, int i, const char *nom, const char *valeur, int limite) {
    int y=22+47*i;
    controle(d,"STATIC",nom,SS_CENTERIMAGE,0,18,y,164,29);
    HWND c=controle(d,limite?"EDIT":"COMBOBOX",valeur,
        WS_TABSTOP|(limite?WS_BORDER|ES_AUTOHSCROLL:CBS_DROPDOWNLIST|WS_VSCROLL),
        200+i,186,y,268,limite?29:245);
    if(limite) SendMessage(c,EM_SETLIMITTEXT,limite,0);
    champs[i]=c;
    return c;
}

static void nombre(HWND d,int i,const char *nom,float v) {
    char s[50];
    snprintf(s,sizeof(s),"%.9g",v);
    champ(d,i,nom,s,35);
}

static void formulaire(HWND d,int mode) {
    char s[160]="";
    if(mode==VIDER) {
        Conteneur c=((noeudsCont*)choisi)->ElementCont;
        sprintf(s,"Conteneur %d   /   %.1f L à collecter",c.id_cont,c.val_occup_cont);
        controle(d,"STATIC",s,0,0,18,23,430,30);
        HWND liste=champ(d,1,"Camion disponible","",0);
        for(noeudsCam *p=LCa.debut;p;p=p->suivantCa) {
            Camion a=p->ElementCam;
            float libre=a.max_occup_cam-a.val_occup_cam;
            if(a.etat_dispo && libre>=c.val_occup_cont) {
                snprintf(s,sizeof(s),"%d - %s (%.1f L libres)",a.id_cam,a.matricule,libre);
                option(liste,s,a.id_cam);
            }
        }
        SendMessage(liste,CB_SETCURSEL,0,0);
        return;
    }
    if(modification) {
        int id=page==ZONES?((noeudsZone*)choisi)->ElementZone.id_zone:
            page==CAMIONS?((noeudsCam*)choisi)->ElementCam.id_cam:
            ((noeudsCont*)choisi)->ElementCont.id_cont;
        sprintf(s,"%d",id);
    }
    EnableWindow(champ(d,0,"Identifiant",s,11),!modification);
    if(page==ZONES) {
        Zone z={0};
        if(modification) z=((noeudsZone*)choisi)->ElementZone;
        champ(d,1,"Nom",z.nom_zone,49);
        champ(d,2,"Description",z.description,99);
        return;
    }
    int camion=page==CAMIONS;
    Camion a={0};
    Conteneur c={0};
    a.etat_dispo=c.etat=true;
    if(modification) {
        if(camion) a=((noeudsCam*)choisi)->ElementCam;
        else c=((noeudsCont*)choisi)->ElementCont;
    }
    champ(d,1,camion?"Matricule":"Emplacement",camion?a.matricule:c.emplacement,camion?19:99);
    zones(champ(d,2,"Zone","",0),camion?a.id_zone:c.id_zone,0);
    nombre(d,3,"Capacité (L)",camion?a.max_occup_cam:c.max_occup_cont);
    nombre(d,4,"Occupation (L)",camion?a.val_occup_cam:c.val_occup_cont);
    if(!camion) nombre(d,5,"Seuil d'alerte (L)",c.val_notif_cont);
    HWND etat=champ(d,camion?5:6,"État","",0);
    option(etat,camion?"Indisponible":"En panne",0);
    option(etat,camion?"Disponible":"Actif",1);
    SendMessage(etat,CB_SETCURSEL,camion?a.etat_dispo:c.etat,0);
}

static const char *valider(int mode) {
    const char *doublon="Cet identifiant existe déjà.";
    const char *memoire="Mémoire insuffisante.";
    if(mode==VIDER) {
        Conteneur *c=&((noeudsCont*)choisi)->ElementCont;
        noeudsCam *p=rechercherCamion(LCa,identifiant(champs[1]));
        if(!p || !p->ElementCam.etat_dispo ||
           p->ElementCam.max_occup_cam-p->ElementCam.val_occup_cam<c->val_occup_cont)
            return "Camion indisponible ou capacité insuffisante.";
        if(id_coll==INT_MAX || !enregitrement_historrique_collecte(&LH,c->id_cont,
           p->ElementCam.id_cam,&id_coll,c->val_occup_cont,c->id_zone))
            return "Impossible de créer la collecte.";
        p->ElementCam.val_occup_cam+=c->val_occup_cont;
        c->val_occup_cont=0;
        return NULL;
    }
    int id;
    if(!entier(champs[0],&id)) return "L'identifiant doit être un entier.";
    if(page==ZONES) {
        Zone z={0};
        z.id_zone=id;
        if(!saisie(champs[1],z.nom_zone,50) || !saisie(champs[2],z.description,100))
            return "Indiquez le nom et la description.";
        if(modification) ((noeudsZone*)choisi)->ElementZone=z;
        else {
            for(noeudsZone *p=LZ.debut;p;p=p->suivantZ)
                if(p->ElementZone.id_zone==id) return doublon;
            int n=nb_zones;
            ajouterZoneTab(&LZ,z,&nb_zones);
            if(n==nb_zones) return memoire;
        }
        return NULL;
    }
    float cap,occ;
    if(!volume(champs[3],&cap) || cap<=0 || !volume(champs[4],&occ) || occ>cap)
        return "Capacité positive requise. L'occupation doit être comprise entre 0 et la capacité.";
    int zone=identifiant(champs[2]);
    if(page==CAMIONS) {
        Camion a={0};
        if(!saisie(champs[1],a.matricule,20)) return "Indiquez le matricule.";
        a.id_cam=id;
        a.id_zone=zone;
        a.max_occup_cam=cap;
        a.val_occup_cam=occ;
        a.etat_dispo=identifiant(champs[5]);
        if(modification) {
            noeudsCam *p=choisi;
            a.nb_rotations=p->ElementCam.nb_rotations;
            p->ElementCam=a;
        } else {
            noeudsCam **p=&LCa.debut;
            while(*p) {
                if((*p)->ElementCam.id_cam==id) return doublon;
                p=&(*p)->suivantCa;
            }
            *p=malloc(sizeof(noeudsCam));
            if(!*p) return memoire;
            (*p)->ElementCam=a;
            (*p)->suivantCa=NULL;
        }
    } else {
        Conteneur c={0};
        if(!saisie(champs[1],c.emplacement,100)) return "Indiquez l'emplacement.";
        if(!volume(champs[5],&c.val_notif_cont) || c.val_notif_cont>cap)
            return "Le seuil doit être compris entre 0 et la capacité.";
        c.id_cont=id;
        c.id_zone=zone;
        c.max_occup_cont=cap;
        c.val_occup_cont=occ;
        c.etat=identifiant(champs[6]);
        if(modification) ((noeudsCont*)choisi)->ElementCont=c;
        else {
            for(noeudsCont *p=LC.debut;p;p=p->suivantZ)
                if(p->ElementCont.id_cont==id) return doublon;
            int n=nb_cont;
            ajouterConteneurTab(&LC,c,&nb_cont);
            if(n==nb_cont) return memoire;
        }
    }
    return NULL;
}

static INT_PTR CALLBACK dialogue(HWND d,UINT msg,WPARAM w,LPARAM l) {
    static int mode;
    if(msg==WM_INITDIALOG) {
        mode=(int)l;
        modification=mode==MODIF;
        const char *objet=page==ZONES?"une zone":page==CAMIONS?"un camion":"un conteneur";
        char titre[80];
        sprintf(titre,"%s %s",modification?"Modifier":"Ajouter",objet);
        SetWindowText(d,mode==VIDER?"Confirmer la collecte":titre);
        int n=mode==VIDER?2:page==ZONES?3:page==CAMIONS?6:7;
        RECT r;
        GetWindowRect(fen,&r);
        int h=132+n*47;
        MoveWindow(d,(r.left+r.right-490)/2,(r.top+r.bottom-h)/2,490,h,TRUE);
        formulaire(d,mode);
        controle(d,"BUTTON","Annuler",WS_TABSTOP,IDCANCEL,190,h-93,105,34);
        controle(d,"BUTTON",mode==VIDER?"Confirmer":"Enregistrer",WS_TABSTOP|BS_DEFPUSHBUTTON,
                 IDOK,306,h-93,148,34);
        SetFocus(champs[mode==VIDER || modification ? 1:0]);
        return FALSE;
    }
    if(msg==WM_COMMAND) {
        if(LOWORD(w)==IDCANCEL) EndDialog(d,0);
        if(LOWORD(w)==IDOK) {
            const char *msgErreur=valider(mode);
            if(msgErreur) erreur(d,msgErreur);
            else EndDialog(d,1);
        }
    }
    return FALSE;
}

static int ouvrir(int mode) {
    if(mode==AJOUT && page!=ZONES && !LZ.debut) {
        erreur(fen,"Ajoutez d'abord une zone.");
        return 0;
    }
    if(mode==VIDER) {
        Conteneur c=((noeudsCont*)choisi)->ElementCont;
        if(!c.etat || c.val_occup_cont<=0) {
            erreur(fen,"Le conteneur est vide ou en panne.");
            return 0;
        }
        noeudsCam *p=LCa.debut;
        while(p && (!p->ElementCam.etat_dispo ||
              p->ElementCam.max_occup_cam-p->ElementCam.val_occup_cam<c.val_occup_cont))
            p=p->suivantCa;
        if(!p) {
            erreur(fen,"Aucun camion disponible avec assez de place.");
            return 0;
        }
    }
    struct { DLGTEMPLATE modele; WORD menu, classe, titre; } boite={0};
    boite.modele.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME;
    INT_PTR resultat=DialogBoxIndirectParam(instance,&boite.modele,fen,dialogue,mode);
    if(resultat==-1) erreur(fen,"Ouverture impossible.");
    return resultat==1;
}

static int confirmer(const char *s) {
    return MessageBox(fen,s,"Confirmation",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES;
}

static int supprimer(void) {
    if(page==ZONES) {
        noeudsZone **p=&LZ.debut;
        while(*p && *p!=choisi) p=&(*p)->suivantZ;
        if(!*p) return 0;
        int id=(*p)->ElementZone.id_zone;
        char question[220];
        snprintf(question,sizeof(question),"Supprimer la zone %s ainsi que tous ses conteneurs et camions ?\nL'historique sera conservé.",(*p)->ElementZone.nom_zone);
        if(!confirmer(question)) return 0;
        supprimerconteneurparzone(&LC,id,&nb_cont);
        supprimerCamionsParZone(&LCa,id);
        *p=(*p)->suivantZ;
        nb_zones--;
    } else if(page==CONTENEURS) {
        noeudsCont **p=&LC.debut;
        while(*p && *p!=choisi) p=&(*p)->suivantZ;
        if(!*p || !confirmer("Supprimer ce conteneur ?")) return 0;
        *p=(*p)->suivantZ;
        nb_cont--;
    } else if(page==CAMIONS) {
        noeudsCam **p=&LCa.debut;
        while(*p && *p!=choisi) p=&(*p)->suivantCa;
        if(!*p || !confirmer("Supprimer ce camion ?")) return 0;
        *p=(*p)->suivantCa;
    } else return 0;
    free(choisi);
    choisi=NULL;
    return 1;
}

static void disposition(void) {
    RECT r;
    GetClientRect(fen,&r);
    int x=222;
    MoveWindow(recherche,x,175,207,32,TRUE);
    MoveWindow(filtre,x+217,175,185,280,TRUE);
    MoveWindow(actions[SAUVER-AJOUT],r.right-151,19,126,35,TRUE);
    x+=414;
    for(int i=AJOUT;i<SAUVER;i++) {
        int visible=(page>=ZONES && page<=CAMIONS && i<=SUPPR) ||
            ((page==ALERTES || page==CONTENEURS) && i==VIDER) ||
            (page==CAMIONS && i==DECHARGER) || (page==STATS && i==BASCULE);
        HWND b=actions[i-AJOUT];
        ShowWindow(b,visible?SW_SHOW:SW_HIDE);
        if(visible) {
            int w=i==BASCULE?176:i==SUPPR || i==DECHARGER?112:99;
            MoveWindow(b,x,173,w,36,TRUE);
            x+=w+6;
        }
    }
    MoveWindow(tableau,222,258,r.right-246,r.bottom-283,TRUE);
    MoveWindow(vide,235,318,r.right-275,42,TRUE);
}

static void changerPage(int n) {
    page=n;
    static const char *colonnes[][8]={
        {"ID","Emplacement","Zone","Volume","Taux","Seuil","État"},
        {"ID","Nom","Description","Conteneurs"},
        {"ID","Emplacement","Zone","Volume","Taux","Seuil","État"},
        {"ID","Matricule","Zone","Charge","Taux","État","Rotations"},
        {"ID","Date et heure","Conteneur","Camion","Zone","Volume"},
        {"ID","Zone","Conteneurs","Volume actuel","Taux","Collecté"},
        {"ID","Matricule","Collectes","Volume collecté","Rotations"}
    };
    static const int tailles[][7]={
        {64,192,144,153,90,91,105},{80,204,406,137},{64,192,144,153,90,91,105},
        {65,135,152,155,89,133,100},{65,325,115,100,88,115},
        {68,172,126,170,104,154},{80,210,155,196,160}
    };
    if(page==CONTENEURS || page==ALERTES) trierConteneurs(LC);
    if(page==HISTORIQUE) trierOperations(LH);
    int j=page==STATS && parCamion ? 6:page;
    ListView_DeleteAllItems(tableau);
    while(ListView_DeleteColumn(tableau,0)) {}
    for(int i=0;colonnes[j][i];i++) {
        LVCOLUMN col={0};
        col.mask=LVCF_WIDTH|LVCF_TEXT;
        col.pszText=(char*)colonnes[j][i];
        col.cx=tailles[j][i];
        ListView_InsertColumn(tableau,i,&col);
    }
    SetWindowText(actions[BASCULE-AJOUT],parCamion?"Voir par zone":"Voir par camion");
    SetWindowText(recherche,"");
    zones(filtre,0,1);
    for(int i=0;i<6;i++) InvalidateRect(nav[i],NULL,TRUE);
    disposition();
    afficher();
}

static void action(int id) {
    if(id==SAUVER) {
        sauvegarder();
        if(!attente) MessageBox(fen,"Données enregistrées.","Collecte",MB_OK);
        return;
    }
    if(id==BASCULE) {
        parCamion=!parCamion;
        changerPage(STATS);
        return;
    }
    if(id!=AJOUT) {
        LVITEM item={0};
        item.mask=LVIF_PARAM;
        item.iItem=ListView_GetNextItem(tableau,-1,LVNI_SELECTED);
        if(item.iItem<0 || !ListView_GetItem(tableau,&item)) {
            erreur(fen,"Sélectionnez une ligne dans la liste.");
            return;
        }
        choisi=(void*)item.lParam;
    }
    if(id==SUPPR) {
        if(!supprimer()) return;
    } else if(id==DECHARGER) {
        Camion *a=&((noeudsCam*)choisi)->ElementCam;
        if(a->val_occup_cam<=0) {
            erreur(fen,"Le camion est déjà vide.");
            return;
        }
        if(!confirmer("Décharger ce camion et compter une rotation ?")) return;
        a->val_occup_cam=0;
        a->etat_dispo=true;
        a->nb_rotations++;
    } else if(!ouvrir(id)) return;
    changerPage(page);
    sauvegarder();
}

static void initialiser(void) {
    for(int i=0;i<6;i++) {
        char s[70];
        sprintf(s,"0%d    %s",i+1,titres[i]);
        nav[i]=controle(fen,"BUTTON",s,BS_OWNERDRAW|WS_TABSTOP,100+i,10,113+i*49,176,43);
    }
    const char *noms[]={"+ Ajouter","Modifier","Supprimer","Collecter","Décharger","Par camion","Enregistrer"};
    for(int i=0;i<7;i++)
        actions[i]=controle(fen,"BUTTON",noms[i],BS_OWNERDRAW|WS_TABSTOP,AJOUT+i,0,0,1,1);
    recherche=controle(fen,"EDIT","",ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP,RECHERCHE,0,0,1,1);
    SendMessage(recherche,EM_SETLIMITTEXT,99,0);
    SendMessage(recherche,EM_SETCUEBANNER,TRUE,(LPARAM)L"Rechercher...");
    filtre=controle(fen,"COMBOBOX","",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,FILTRE,0,0,1,1);
    tableau=controle(fen,WC_LISTVIEW,"",LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS|
        LVS_NOSORTHEADER|WS_TABSTOP,400,0,0,1,1);
    ListView_SetExtendedListViewStyle(tableau,LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER|LVS_EX_LABELTIP);
    ListView_SetTextColor(tableau,ENCRE);
    HIMAGELIST hauteur=ImageList_Create(1,36,ILC_COLOR,1,1);
    ListView_SetImageList(tableau,hauteur,LVSIL_SMALL);
    vide=controle(fen,"STATIC","",SS_CENTER|SS_CENTERIMAGE,401,0,0,1,1);
    SetWindowPos(vide,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE);
    changerPage(LZ.debut?ALERTES:ZONES);
}

static LRESULT CALLBACK procedure(HWND h,UINT msg,WPARAM w,LPARAM l) {
    switch(msg) {
    case WM_CREATE:
        fen=h;
        initialiser();
        return 0;
    case WM_GETMINMAXINFO:
        ((MINMAXINFO*)l)->ptMinTrackSize=(POINT){1130,574};
        return 0;
    case WM_SIZE:
        if(tableau && w!=SIZE_MINIMIZED) disposition();
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc=BeginPaint(h,&ps);
        accueil(dc);
        EndPaint(h,&ps);
        return 0;
    }
    case WM_CTLCOLORSTATIC:
        SetTextColor((HDC)w,GRIS);
        SetBkColor((HDC)w,BLANC);
        return (LRESULT)blanc;
    case WM_DRAWITEM:
        bouton((DRAWITEMSTRUCT*)l);
        return TRUE;
    case WM_COMMAND: {
        int id=LOWORD(w);
        if(id>=100 && id<106) changerPage(id-100);
        else if(id>=AJOUT && id<=SAUVER) action(id);
        else if((id==FILTRE && HIWORD(w)==CBN_SELCHANGE) ||
                (id==RECHERCHE && HIWORD(w)==EN_CHANGE)) afficher();
        return 0;
    }
    case WM_NOTIFY: {
        NMHDR *info=(NMHDR*)l;
        if(info->hwndFrom!=tableau) break;
        if(info->code==NM_DBLCLK && ((NMITEMACTIVATE*)l)->iItem>=0 && page<=CAMIONS)
            PostMessage(h,WM_COMMAND,page==ALERTES?VIDER:MODIF,0);
        if(info->code==NM_CUSTOMDRAW) {
            NMLVCUSTOMDRAW *d=(NMLVCUSTOMDRAW*)l;
            if(d->nmcd.dwDrawStage==CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
            if(d->nmcd.dwDrawStage==CDDS_ITEMPREPAINT) {
                if(d->nmcd.dwItemSpec%2) d->clrTextBk=RGB(246,249,249);
                return CDRF_NOTIFYSUBITEMDRAW;
            }
            if(d->nmcd.dwDrawStage==(CDDS_ITEMPREPAINT|CDDS_SUBITEM) &&
               d->iSubItem==6 && (page==ALERTES || page==CONTENEURS)) {
                noeudsCont *p=(noeudsCont*)d->nmcd.lItemlParam;
                if(p) {
                    Conteneur c=p->ElementCont;
                    d->clrText=!c.etat || c.val_occup_cont>=c.max_occup_cont ?
                        RGB(175,43,41):alerte(c)?RGB(166,83,9):VERT;
                }
            }
            return CDRF_DODEFAULT;
        }
        break;
    }
    case WM_CLOSE:
        if(attente) {
            sauvegarder();
            if(attente && !confirmer("Quitter sans enregistrer les dernières modifications ?")) return 0;
        }
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(h,msg,w,l);
}

static void liberer(void) {
    while(LZ.debut) {
        noeudsZone *p=LZ.debut;
        LZ.debut=p->suivantZ;
        free(p);
    }
    while(LC.debut) {
        noeudsCont *p=LC.debut;
        LC.debut=p->suivantZ;
        free(p);
    }
    while(LCa.debut) {
        noeudsCam *p=LCa.debut;
        LCa.debut=p->suivantCa;
        free(p);
    }
    while(LH.debut) {
        noeudsHist *p=LH.debut;
        LH.debut=p->suivantH;
        free(p);
    }
}

static HFONT police(int taille,int poids) {
    return CreateFont(-taille,0,0,0,poids,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
}

int WINAPI WinMain(HINSTANCE inst,HINSTANCE prev,LPSTR ligneCmd,int mode) {
    (void)prev;
    (void)ligneCmd;
    instance=inst;
    WCHAR chemin[MAX_PATH];
    DWORD n=GetModuleFileNameW(NULL,chemin,MAX_PATH);
    if(!n || n>=MAX_PATH || !wcsrchr(chemin,L'\\')) return 1;
    wcsrchr(chemin,L'\\')[1]=0;
    if(!SetCurrentDirectoryW(chemin)) return 1;
    HANDLE verrou=CreateFileA("collecte.lock",GENERIC_WRITE|DELETE,0,NULL,CREATE_NEW,
        FILE_FLAG_DELETE_ON_CLOSE,NULL);
    if(verrou==INVALID_HANDLE_VALUE) {
        erreur(NULL,"Fermez l'autre fenêtre de Collecte ou vérifiez les droits du dossier.");
        return 1;
    }
    InitialiserListes(&LZ,&LC,&LCa,&LH);
    if(!chargerDonnees(&LZ,&LC,&LCa,&LH,&nb_zones,&nb_cont,&id_coll)) {
        erreur(NULL,"Sauvegarde incomplète ou illisible. Vérifiez les quatre fichiers texte.");
        liberer();
        CloseHandle(verrou);
        return 1;
    }
    INITCOMMONCONTROLSEX cc={sizeof(cc),ICC_LISTVIEW_CLASSES|ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&cc);
    normal=police(16,FW_NORMAL);
    gras=police(16,FW_SEMIBOLD);
    grand=police(27,FW_BOLD);
    fond=CreateSolidBrush(CLAIR);
    blanc=GetStockObject(WHITE_BRUSH);
    WNDCLASS wc={0};
    wc.lpfnWndProc=procedure;
    wc.hInstance=inst;
    wc.lpszClassName="GestionCollecte";
    wc.style=CS_HREDRAW|CS_VREDRAW;
    wc.hCursor=LoadCursor(NULL,IDC_ARROW);
    wc.hIcon=LoadIcon(inst,MAKEINTRESOURCE(1));
    RegisterClass(&wc);
    HWND h=CreateWindow(wc.lpszClassName,"Collecte des déchets",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
        CW_USEDEFAULT,CW_USEDEFAULT,1190,695,NULL,NULL,inst,NULL);
    if(!h) return 1;
    ShowWindow(h,mode);
    MSG msg;
    while(GetMessage(&msg,NULL,0,0)>0) {
        if(!IsDialogMessage(h,&msg)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    liberer();
    DeleteObject(normal);
    DeleteObject(gras);
    DeleteObject(grand);
    DeleteObject(fond);
    CloseHandle(verrou);
    return 0;
}
#endif
