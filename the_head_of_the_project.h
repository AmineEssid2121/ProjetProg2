#ifndef THE_HEAD_OF_THE_PROJECT_H
#define THE_HEAD_OF_THE_PROJECT_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

// Codes de couleurs ANSI pour les alertes dans la console
#define COLOR_RESET   "\033[0m"
#define COLOR_RED     "\033[1;31m"
#define COLOR_GREEN   "\033[1;32m"
#define COLOR_CYAN    "\033[1;36m"
#define COLOR_YELLOW  "\033[1;33m"
#define COLOR_BLUE    "\033[1;34m"
#define COLOR_MAGENTA "\033[1;35m"
#define COLOR_WHITE   "\033[1;37m"
#define COLOR_ROSE    "\033[1;38;5;213m"

#define MAX_ITEMS 50
#define MAX_CAMIONS 100
#define MAX_HISTO 100

// ==========================================
// 1. DÉFINITION DES STRUCTURES DU PROJET
// ==========================================

// Structure 1 : Zone de collecte
typedef struct {
    int id_zone;
    char nom_zone[50];
    char description[100];
} Zone;
typedef struct noeudsZone {
    Zone ElementZone;
    struct noeudsZone *suivantZ;
} noeudsZone;
typedef struct {
    noeudsZone*debut;

}listeZone;

// Structure 2 : Conteneur de déchets
typedef struct {
    int id_cont;
    char emplacement[100];
    float max_occup_cont;
    float val_notif_cont;
    float val_occup_cont;
    int id_zone;
    bool etat;
} Conteneur;
typedef struct noeudsCont {
    Conteneur ElementCont;
    struct noeudsCont *suivantZ;
} noeudsCont;
typedef struct {
    noeudsCont*debut;

}listeCont;

// Structure 3 : Camion de collecte
typedef struct {
    int id_cam;
    char matricule[20];
    float max_occup_cam;
    float val_occup_cam;
    int id_zone;
    bool etat_dispo;
    int nb_rotations; // Nombre de dechargements confirmes
} Camion;
typedef struct noeudsCam {
    Camion ElementCam;
    struct noeudsCam *suivantCa;
} noeudsCam;
typedef struct
{ noeudsCam*debut;


} listecam;

// Structure de Historique
typedef struct {
    char ch_date[100];
} ch_d;
typedef struct {
    int id_collect;
    int id_cont;
    int id_cam;
    ch_d date_hr_collecte;
    float volume_collecte;
    int id_zone; // Zone du conteneur au moment de la collecte
} Historique;
typedef struct noeudsHist {
    Historique ElementHis;
    struct noeudsHist *suivantH;
}noeudsHist;

typedef struct {
    noeudsHist*debut;

}listeh;

// ==========================================
// 2. PROTOTYPES DES FONCTIONS
// ==========================================

// Menu Principal
void afficherMenuPrincipal(void);
void gererMenuPrincipal(void);
void InitialiserListes(listeZone *LZ, listeCont *LC, listecam *LCa, listeh *LH);
void menuStatistiquesAlertes(listeZone LZ, listeCont LC, listecam LCa, listeh LH, int nb_c);

// Fichiers texte
int chargerDonnees(listeZone *LZ, listeCont *LC, listecam *LCa, listeh *LH,
                   int *nb_zones, int *nb_cont, int *id_coll);
int sauvegarderDonnees(listeZone LZ, listeCont LC, listecam LCa, listeh LH);

// Choix 1 : Gestion des zones et conteneurs
void menuGestionZonesConteneurs(listeZone *LZ, int *nb_zones, listeCont *LC, int *nb_cont, listecam *LCa);
void ajouterZoneTab(listeZone *LZ, Zone nouvelle_zone, int *n);
void ajouterZone(listeZone *LZ, int *n);
void afficherZones(listeZone LZ, int nbrZ);
void ajouterConteneurTab(listeCont *LC, Conteneur nouveau_cont, int *nb_c);
void ajouterConteneur(listeCont *LC, int *nb_c, listeZone LZ, int nb_z);
void modifierConteneur(listeCont LC, int nb_c);
void afficherConteneurs(listeCont LC, int nb_c);
void afficherConteneursParZone(listeCont LC, int nb_c, listeZone LZ, int nb_z);
void changerEtatConteneur(listeCont LC, int nb_c);

// Choix 2 : Gestion des camions de collecte
void menuGestionCamions(listecam *l,listeZone iz);
int SaisirIdCamion(listecam l);
float SaisirCapacite(void);
float SaisirOccupation(float capacite);
int SaisirIdzone(listeZone iz);
int SaisirDisponibilite(void);
Camion saisirCamion(listecam l,listeZone iz);
int AjouterCamion(listecam *l, listeZone iz);
void ModifierCamion(listecam *l, listeZone iz);
void AffichierCamionettaux(listecam l);
int verifierIdCamion(listecam l , int id);
noeudsCam* rechercherCamion(listecam l,int id);
int verfierZone(int id,listeZone iz );

// Choix 3 : Operations de collecte et vidage
void menuOperations_De_Collecte_Et_Vidage(listeCont*listcon, listecam*listcam, listeh*listhis, int *id_coll);
void OperationVidage(listeCont*listcon,listecam*listcam,listeh*listhis, int *id_coll);
void les_conteneur_disponible(listeCont*listcon, int *k);
void fonction_entree_id_conteneur(listeCont*listcon, int *id_c, Conteneur **ind_c);
void les_camion_disponible(listecam*listcam, float val_oc_con, int *dispo);
void fonction_entree_id_camion(listecam*listcam, int *id_cm, float val_oc_con, Camion **ind_cam);
void confirmation_operation_vidage(int id_c, int id_cm,Conteneur  ind_c, char ch[]);
int enregitrement_historrique_collecte(listeh*listhis, int id_c, int id_cm, int *id_coll, float val_oc_con, int id_zone);
void operationdecharge(listecam*listcam);
void les_camion_peut_etre_vider(listecam*listcam, int *k);
void fonction_entree_id_camion_pour_decharge(listecam*listcam, int *id_cm, Camion **ind_cam);
void confirmation_operation_decharge( int id_cm, char ch[], Camion ind_cam);
void affichage_historique(listeh*listhis);

// Choix 4 : Statistiques et alertes
float tauxRemplissageConteneur(Conteneur c);
void afficherAlertesPrioritaires(listeCont LC);
void statistiquesParZone(listeZone LZ, listeCont LC, listeh LH);
void statistiquesParCamion(listecam LCa, listeh LH);
void trierConteneurs(listeCont LC);
void trierOperations(listeh LH);
void menuTri(listeCont LC, int nb_c, listeh LH);
void rechercherConteneurs(listeCont LC, int critere);
void rechercherCamions(listecam LCa, int critere);
void menuRecherche(listeCont LC, listecam LCa);

void supprimerConteneur(listeCont *LC,int *nb_c);
int  afficherelemntsZones(listeCont LC,listecam LCa,int id);
void supprimerconteneurparzone(listeCont *LC,int id,int *nb_c);
void supprimerZone(listeZone*LZ,int * nb_z,listeCont *LC ,listecam *LCa,int *nb_c);
void supprimercamion(listecam *LCa);
void supprimerCamionsParZone(listecam *LCa, int id);

#endif // THE_HEAD_OF_THE_PROJECT_H
