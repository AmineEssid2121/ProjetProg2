#include "the_head_of_the_project.h"
#include <string.h>
#include <time.h>
#include <errno.h>

// ==========================================
// MENU PRINCIPAL
// ==========================================

void afficherMenuPrincipal(void) {
    printf("\n" COLOR_CYAN "===== MENU PRINCIPAL GESTION DE LA COLLECTE DE DECHETS =====" COLOR_RESET "\n");
    printf("1. Gestion des zones et conteneurs\n");
    printf("2. Gestion des camions de collecte\n");
    printf("3. Operations de collecte et vidage\n");
    printf("4. Statistiques et alertes\n");
    printf("0. Quitter\n");
    printf("-----------------------------------------------------------------\n");
    printf("Votre choix : ");
}

void InitialiserListes(listeZone *LZ, listeCont *LC, listecam *LCa, listeh *LH) {
    LZ->debut = NULL;

    LC->debut = NULL;

    LCa->debut = NULL;

    LH->debut = NULL;

}

void gererMenuPrincipal(void) {
    listeZone LZ;
    int nb_zones = 0;

    listeCont LC;
    int nb_cont = 0;

    listecam LCa;

    listeh LH;
    int id_coll = 0;

    InitialiserListes(&LZ, &LC, &LCa, &LH);

    int choix = -1;
    if (!chargerDonnees(&LZ, &LC, &LCa, &LH, &nb_zones, &nb_cont, &id_coll)) {
        printf(COLOR_RED "Chargement impossible. Les fichiers restent inchanges.\n" COLOR_RESET);
        choix = 0;
    }

    while (choix != 0) {
        afficherMenuPrincipal();

        if (scanf("%d", &choix) != 1) {
            printf(COLOR_RED "Erreur : Veuillez entrer un nombre valide !\n" COLOR_RESET);
            while (getchar() != '\n');
            continue;
        }

        switch (choix) {
            case 1:
                menuGestionZonesConteneurs(&LZ, &nb_zones, &LC, &nb_cont, &LCa);
                break;
            case 2:
                menuGestionCamions(&LCa, LZ);
                break;
            case 3:
                menuOperations_De_Collecte_Et_Vidage(&LC, &LCa, &LH, &id_coll);
                break;
            case 4:
                menuStatistiquesAlertes(LZ, LC, LCa, LH, nb_cont);
                break;
            case 0:
                if (!sauvegarderDonnees(LZ, LC, LCa, LH)) {
                    printf(COLOR_RED "Echec de sauvegarde. Verifiez les fichiers puis reessayez.\n" COLOR_RESET);
                    choix = -1;
                    break;
                }
                printf(COLOR_GREEN "\nSauvegarde des donnees et fermeture de l'application. Au revoir !\n" COLOR_RESET);
                break;
            default:
                printf(COLOR_RED "\nChoix invalide ! Veuillez choisir une option entre 0 et 4.\n" COLOR_RESET);
        }
    }
    // Liberation des listes avant de quitter!
    while (LZ.debut != NULL) {
        noeudsZone *p = LZ.debut;
        LZ.debut = LZ.debut->suivantZ;
        free(p);
    }

    while (LC.debut != NULL) {
        noeudsCont *p = LC.debut;
        LC.debut = LC.debut->suivantZ;
        free(p);
    }

    while (LCa.debut != NULL) {
        noeudsCam *p = LCa.debut;
        LCa.debut = LCa.debut->suivantCa;
        free(p);
    }

    while (LH.debut != NULL) {
        noeudsHist *p = LH.debut;
        LH.debut = LH.debut->suivantH;
        free(p);
    }

}

// ==========================================
// CHOIX 1 : GESTION DES ZONES ET CONTENEURS
// ==========================================

void menuGestionZonesConteneurs(listeZone *LZ, int *nb_zones, listeCont *LC, int *nb_cont, listecam *LCa) {
    int choix = -1;

    while (choix != 0) {
        printf("\n" COLOR_CYAN "--- GESTION DES ZONES ET CONTENEURS ---" COLOR_RESET "\n");
        printf("1. Ajouter une zone\n");
        printf("2. Afficher la liste des zones\n");
        printf("3. Ajouter un conteneur\n");
        printf("4. Modifier les informations d'un conteneur\n");
        printf("5. Afficher tous les conteneurs (avec alertes)\n");
        printf("6. Afficher les conteneurs filtres par zone\n");
        printf("7. Signaler une panne / Reactiver un conteneur\n");
        printf("8. Supprimer un conteneur\n");
        printf("9. Supprimer une zone\n");
        printf("0. Retour au menu principal\n");
        printf("-----------------------------------------\n");
        printf("Votre choix : ");

        if (scanf("%d", &choix) != 1) {
            printf(COLOR_RED "Saisie invalide.\n" COLOR_RESET);
            while (getchar() != '\n');
            continue;
        }

        switch (choix) {
            case 1:
                ajouterZone(LZ, nb_zones);
                break;
            case 2:
                afficherZones(*LZ, *nb_zones);
                break;
            case 3:
                ajouterConteneur(LC, nb_cont, *LZ, *nb_zones);
                break;
            case 4:
                modifierConteneur(*LC, *nb_cont);
                break;
            case 5:
                afficherConteneurs(*LC, *nb_cont);
                break;
            case 6:
                afficherConteneursParZone(*LC, *nb_cont, *LZ, *nb_zones);
                break;
            case 7:
                changerEtatConteneur(*LC, *nb_cont);
                break;
            case 8:
                supprimerConteneur(LC,nb_cont);
                break;
            case 9:
                supprimerZone(LZ, nb_zones, LC, LCa, nb_cont);
                break;
            case 0:
                printf("Retour au menu principal...\n");
                break;
            default:
                printf(COLOR_RED "Option invalide ! (0 a 9)\n" COLOR_RESET);
        }
    }
}

void ajouterZoneTab(listeZone *LZ, Zone nouvelle_zone, int *n) {
    noeudsZone *p = malloc(sizeof(noeudsZone));
    if (p == NULL) {
        printf(COLOR_RED "Erreur d'allocation de memoire !\n" COLOR_RESET);
        return;
    }
    p->ElementZone = nouvelle_zone;
    p->suivantZ = NULL;
    // Insertion en fin de liste avec simple chainage
    if (LZ->debut == NULL) {
        LZ->debut = p;
    } else {
        noeudsZone *dernier = LZ->debut;
        while (dernier->suivantZ != NULL) {
            dernier = dernier->suivantZ;
        }
        dernier->suivantZ = p;
    }
    (*n)++;
    printf(COLOR_GREEN "Zone ajoutee avec succes !\n" COLOR_RESET);
}

void ajouterZone(listeZone *LZ, int *n) {
    Zone nouvelle_zone;
    int c;

    printf("Choisir l'id de la zone : ");

    if (scanf("%d", &nouvelle_zone.id_zone) != 1 || getchar() != '\n') {
        printf(COLOR_RED "Erreur : L'ID doit etre un entier !\n" COLOR_RESET);
        while ((c = getchar()) != '\n' && c != EOF);
        return;
    }

    for (noeudsZone *p = LZ->debut; p != NULL; p = p->suivantZ) {
        if (p->ElementZone.id_zone == nouvelle_zone.id_zone) {
            printf(COLOR_RED "Erreur : Une zone avec cet ID existe deja !\n" COLOR_RESET);
            return;
        }
    }

    printf("Choisir le nom de la zone : ");
    scanf(" %49[^\n]", nouvelle_zone.nom_zone);
    printf("Choisir la description de la zone : ");
    scanf(" %99[^\n]", nouvelle_zone.description);

    ajouterZoneTab(LZ, nouvelle_zone, n);
}
void afficherZones(listeZone LZ, int nbrZ) {
    if (nbrZ == 0) {
        printf(COLOR_RED "\nAucune zone enregistree pour le moment.\n" COLOR_RESET);
        return;
    }

    printf("\n" COLOR_CYAN "--- LISTE DES ZONES (%d) ---" COLOR_RESET "\n", nbrZ);
    for (noeudsZone *p = LZ.debut; p != NULL; p = p->suivantZ) {
        printf("ID: %d | Nom: %s | Description: %s\n",
               p->ElementZone.id_zone,
               p->ElementZone.nom_zone,
               p->ElementZone.description);
    }
    printf("-----------------------------\n");
}

void ajouterConteneurTab(listeCont *LC, Conteneur nouveau_cont, int *nb_c) {
    noeudsCont *p = malloc(sizeof(noeudsCont));
    if (p == NULL) {
        printf(COLOR_RED "Erreur d'allocation de memoire !\n" COLOR_RESET);
        return;
    }
    p->ElementCont = nouveau_cont;
    p->suivantZ = NULL;
    // Insertion en fin de liste avec simple chainage
    if (LC->debut == NULL) {
        LC->debut = p;
    } else {
        noeudsCont *dernier = LC->debut;
        while (dernier->suivantZ != NULL) {
            dernier = dernier->suivantZ;
        }
        dernier->suivantZ = p;
    }
    (*nb_c)++;
    printf(COLOR_GREEN "Conteneur ajoute avec succes !\n" COLOR_RESET);
}

void ajouterConteneur(listeCont *LC, int *nb_c, listeZone LZ, int nb_z) {
    if (nb_z == 0) {
        printf(COLOR_RED "\nImpossible : Vous devez d'abord ajouter au moins une zone !\n" COLOR_RESET);
        return;
    }

    Conteneur nouveau_cont;
    int c;

    printf("\n--- AJOUT D'UN CONTENEUR ---\n");
    printf("ID du conteneur : ");

    if (scanf("%d", &nouveau_cont.id_cont) != 1 || getchar() != '\n') {
        printf(COLOR_RED "Erreur : L'ID doit etre un entier !\n" COLOR_RESET);
        while ((c = getchar()) != '\n' && c != EOF);
        return;
    }

    for (noeudsCont *p = LC->debut; p != NULL; p = p->suivantZ) {
        if (p->ElementCont.id_cont == nouveau_cont.id_cont) {
            printf(COLOR_RED "Erreur : Un conteneur avec cet ID existe deja !\n" COLOR_RESET);
            return;
        }
    }

    afficherZones(LZ, nb_z);
    printf("ID de la zone d'affectation : ");

    if (scanf("%d", &nouveau_cont.id_zone) != 1 || getchar() != '\n') {
        printf(COLOR_RED "Erreur : L'ID doit etre un entier !\n" COLOR_RESET);
        while ((c = getchar()) != '\n' && c != EOF);
        return;
    }

    bool zone_existe = false;
    for (noeudsZone *z = LZ.debut; z != NULL; z = z->suivantZ) {
        if (z->ElementZone.id_zone == nouveau_cont.id_zone) {
            zone_existe = true;
            break;
        }
    }

    if (!zone_existe) {
        printf(COLOR_RED "Erreur : Cette zone n'existe pas !\n" COLOR_RESET);
        return;
    }

    printf("Emplacement precis (ex: Avenue Habib Bourguiba) : ");
    scanf(" %99[^\n]", nouveau_cont.emplacement);

    do {
        printf("Capacite maximale (en Litres) : ");
        scanf("%f", &nouveau_cont.max_occup_cont);
        if (nouveau_cont.max_occup_cont <= 0) {
            printf(COLOR_RED "Erreur : La capacite maximale doit etre superieure a 0 !\n" COLOR_RESET);
        }
    } while (nouveau_cont.max_occup_cont <= 0);

    do {
        printf("Seuil d'alerte de remplissage (en Litres) : ");
        scanf("%f", &nouveau_cont.val_notif_cont);
        if (nouveau_cont.val_notif_cont < 0 || nouveau_cont.val_notif_cont > nouveau_cont.max_occup_cont) {
            printf(COLOR_RED "Erreur : Le seuil doit etre compris entre 0 et %.1f L !\n" COLOR_RESET, nouveau_cont.max_occup_cont);
        }
    } while (nouveau_cont.val_notif_cont < 0 || nouveau_cont.val_notif_cont > nouveau_cont.max_occup_cont);

    do {
        printf("Niveau d'occupation actuel (en Litres) : ");
        scanf("%f", &nouveau_cont.val_occup_cont);
        if (nouveau_cont.val_occup_cont < 0 || nouveau_cont.val_occup_cont > nouveau_cont.max_occup_cont) {
            printf(COLOR_RED "Erreur : L'occupation doit etre comprise entre 0 et %.1f L !\n" COLOR_RESET, nouveau_cont.max_occup_cont);
        }
    } while (nouveau_cont.val_occup_cont < 0 || nouveau_cont.val_occup_cont > nouveau_cont.max_occup_cont);

    nouveau_cont.etat = true;

    ajouterConteneurTab(LC, nouveau_cont, nb_c);
}
void modifierConteneur(listeCont LC, int nb_c) {
    if (nb_c == 0) {
        printf(COLOR_RED "\nAucun conteneur enregistre a modifier.\n" COLOR_RESET);
        return;
    }

    int id;
    afficherConteneurs(LC, nb_c);
    printf(COLOR_CYAN "\nEntrez l'ID du conteneur a modifier : " COLOR_RESET);
    scanf("%d", &id);

    for (noeudsCont *p = LC.debut; p != NULL; p = p->suivantZ) {
        if (p->ElementCont.id_cont == id) {
            printf("\n--- MODIFICATION DU CONTENEUR ID %d ---\n", id);

            printf("Nouvel emplacement (actuel : %s) : ", p->ElementCont.emplacement);
            scanf(" %99[^\n]", p->ElementCont.emplacement);

            do {
                printf("Nouvelle capacite maximale en L (actuelle : %.1f) : ", p->ElementCont.max_occup_cont);
                scanf("%f", &p->ElementCont.max_occup_cont);
                if (p->ElementCont.max_occup_cont <= 0) {
                    printf(COLOR_RED "Erreur : La capacite maximale doit etre superieure a 0 !\n" COLOR_RESET);
                }
            } while (p->ElementCont.max_occup_cont <= 0);

            do {
                printf("Nouveau seuil d'alerte en L (actuel : %.1f) : ", p->ElementCont.val_notif_cont);
                scanf("%f", &p->ElementCont.val_notif_cont);
                if (p->ElementCont.val_notif_cont < 0 || p->ElementCont.val_notif_cont > p->ElementCont.max_occup_cont) {
                    printf(COLOR_RED "Erreur : Le seuil doit etre compris entre 0 et %.1f L !\n" COLOR_RESET, p->ElementCont.max_occup_cont);
                }
            } while (p->ElementCont.val_notif_cont < 0 || p->ElementCont.val_notif_cont > p->ElementCont.max_occup_cont);

            do {
                printf("Nouveau niveau d'occupation actuel en L (actuel : %.1f) : ", p->ElementCont.val_occup_cont);
                scanf("%f", &p->ElementCont.val_occup_cont);
                if (p->ElementCont.val_occup_cont < 0 || p->ElementCont.val_occup_cont > p->ElementCont.max_occup_cont) {
                    printf(COLOR_RED "Erreur : L'occupation doit etre comprise entre 0 et %.1f L !\n" COLOR_RESET, p->ElementCont.max_occup_cont);
                }
            } while (p->ElementCont.val_occup_cont < 0 || p->ElementCont.val_occup_cont > p->ElementCont.max_occup_cont);

            printf(COLOR_GREEN "Conteneur ID %d modifie avec succes !\n" COLOR_RESET, id);
            return;
        }
    }
    printf(COLOR_RED "Erreur : Aucun conteneur trouve avec l'ID %d.\n" COLOR_RESET, id);
}

void afficherConteneurs(listeCont LC, int nb_c) {
    if (nb_c == 0) {
        printf(COLOR_RED "\nAucun conteneur enregistre.\n" COLOR_RESET);
        return;
    }

    printf("\n==================== LISTE DES CONTENEURS (%d) ====================\n", nb_c);
    for (noeudsCont *p = LC.debut; p != NULL; p = p->suivantZ) {
        float taux = (p->ElementCont.val_occup_cont / p->ElementCont.max_occup_cont) * 100.0;

        printf("ID: %d | Zone: %d | Lieu: %s | Remplissage: %.1f/%.1f L (%.0f%%) | Etat: %s",
               p->ElementCont.id_cont,
               p->ElementCont.id_zone,
               p->ElementCont.emplacement,
               p->ElementCont.val_occup_cont,
               p->ElementCont.max_occup_cont,
               taux,
               p->ElementCont.etat ? "Actif" : "En panne");

        if (p->ElementCont.val_occup_cont >= p->ElementCont.val_notif_cont) {
            printf(COLOR_RED "  [ALERTE : VIDAGE REQUIS !]\n" COLOR_RESET);
        } else {
            printf(COLOR_GREEN "  [OK]\n" COLOR_RESET);
        }
    }
    printf("===================================================================\n");
}

void afficherConteneursParZone(listeCont LC, int nb_c, listeZone LZ, int nb_z) {
    if (nb_c == 0 || nb_z == 0) {
        printf(COLOR_RED "\nDonnees insuffisantes pour filtrer (verifiez vos zones et conteneurs).\n" COLOR_RESET);
        return;
    }

    afficherZones(LZ, nb_z);
    int id_z;
    printf("\nEntrez l'ID de la zone a filtrer : ");
    scanf("%d", &id_z);

    int trouve = 0;
    printf("\n--- CONTENEURS DE LA ZONE %d ---\n", id_z);
    for (noeudsCont *p = LC.debut; p != NULL; p = p->suivantZ) {
        if (p->ElementCont.id_zone == id_z) {
            printf("ID: %d | Lieu: %s | Occupation: %.1f/%.1f L | Etat: %s",
                   p->ElementCont.id_cont,
                   p->ElementCont.emplacement,
                   p->ElementCont.val_occup_cont,
                   p->ElementCont.max_occup_cont,
                   p->ElementCont.etat ? "Actif" : "En panne");

            if (p->ElementCont.val_occup_cont >= p->ElementCont.val_notif_cont) {
                printf(COLOR_RED " [ALERTE SATURATION]\n" COLOR_RESET);
            } else {
                printf(COLOR_GREEN " [OK]\n" COLOR_RESET);
            }
            trouve++;
        }
    }

    if (trouve == 0) {
        printf("Aucun conteneur trouve dans cette zone.\n");
    }
}

void changerEtatConteneur(listeCont LC, int nb_c) {
    if (nb_c == 0) {
        printf(COLOR_RED "\nAucun conteneur disponible.\n" COLOR_RESET);
        return;
    }

    int id;
    printf("\nEntrez l'ID du conteneur a basculer (Actif <-> En panne) : ");
    scanf("%d", &id);

    for (noeudsCont *p = LC.debut; p != NULL; p = p->suivantZ) {
        if (p->ElementCont.id_cont == id) {
            p->ElementCont.etat = !p->ElementCont.etat;
            printf(COLOR_GREEN "Nouvel etat du conteneur %d : %s\n" COLOR_RESET,
                   id, p->ElementCont.etat ? "Actif" : "En panne");
            return;
        }
    }
    printf(COLOR_RED "Conteneur ID %d introuvable.\n" COLOR_RESET, id);
}

void supprimerConteneur(listeCont *LC,int *nb_c)
{ int id;
noeudsCont*parc;
noeudsCont*prec;
if (LC->debut==NULL)
{ printf("aucun conteneur a supprimer \n");
  return ;
}
printf("donner l'identfiant du conteneur a supprimer :");
scanf("%d",&id);
parc=LC->debut;
prec=NULL;
// recherche du conteneur
while(parc!=NULL &&parc->ElementCont.id_cont!=id)
{ prec=parc;
 parc=parc->suivantZ;

}
if(parc==NULL)
{
    printf(COLOR_RED"conteneur introuvables !\n" COLOR_RESET);
    return;
}
// suppression du premier element
if(prec==NULL)
{
  LC->debut =parc->suivantZ;
}
else{prec->suivantZ=parc->suivantZ;}
free(parc);
if(nb_c!=NULL){(*nb_c)--;}
printf(COLOR_GREEN"conteneur supprime avec sucees !\n"COLOR_RESET);
}

int  afficherelemntsZones(listeCont LC,listecam LCa,int id)
{ noeudsCont*pc;
  noeudsCam*pm;
  int trouvecont=0;
  int trouvecam=0;
  printf("\n==========================================\n");
  printf(" Elements de la zone %d \n",id);
  printf("============================================\n");
// recherchedes conteneurs
printf("\n les coteneneurs associes :\n");
pc=LC.debut;
while(pc!=NULL)
{ if(pc->ElementCont.id_zone==id)
{
   printf("id conteneur :%d\n",pc->ElementCont.id_cont);
   trouvecont=1;


}
 pc=pc->suivantZ;
}
if(trouvecont==0){printf("aucun contrneur associe \n");}
// recherche des camion
printf("les camions associes:\n");
pm=LCa.debut;
while(pm!=NULL)
{ if (pm->ElementCam.id_zone==id)
   { printf("id camion :%d\n",pm->ElementCam.id_cam);
     trouvecam=1;

   }
   pm=pm->suivantCa;
}
if(trouvecam==0){printf("aucun camion  associe \n");}
printf("===========================================");
if(trouvecont==1||trouvecam==1)
    return 1;
else

    {return 0;}

}


void supprimerconteneurparzone(listeCont *LC,int id,int *nb_c)
{


    noeudsCont *parc;
    noeudsCont *prec;
     noeudsCont *sup;

    parc = LC->debut;
    prec = NULL;

 while (parc != NULL)
    {
        if (parc->ElementCont.id_zone == id)
        {  if (prec == NULL)
            {
                LC->debut = parc->suivantZ;
            }
            else
            {
                prec->suivantZ = parc->suivantZ;
            }
          sup = parc;
            parc = parc->suivantZ;

            free(sup);

            if (nb_c != NULL)
            {
                (*nb_c)--;
            }
        }
        else
        {
            prec = parc;
            parc = parc->suivantZ;
        }
    }

    printf("Les conteneurs associes a la zone %d ont ete supprimes.\n", id);
}





void supprimerZone(listeZone*LZ,int * nb_z,listeCont *LC ,listecam *LCa,int *nb_c)
{ noeudsZone*parc;
 noeudsZone*prec;
 int id;
 int choix;
 int existe ;


if(LZ->debut==NULL)
{
    printf("aucun zone a supprimer\n");
    return;
}
 printf("donner l'identifiant de  zone a supprimer\n");
 scanf("%d",&id);
 parc=LZ->debut;
 prec=NULL;
 while(parc!=NULL&&parc->ElementZone.id_zone!=id)
 { prec=parc;
  parc=parc->suivantZ;

 }
  if(parc==NULL)
{
    printf(COLOR_RED"Zone introuvables !\n" COLOR_RESET);
    return;
}
// afficher les elments associes

existe =afficherelemntsZones(*LC,*LCa,id);
if(existe==1){
printf("\n confirmer la suppression ?\n");
printf("1.oui \n");
printf("2.non \n");
printf("votre choix :");
scanf("%d",&choix);
if(choix !=1)
{
    printf("suppression annulee.\n");
    return;
}
supprimerconteneurparzone(LC,id,nb_c);
supprimerCamionsParZone(LCa,  id);
}
if(prec ==NULL)
{
    LZ->debut=parc->suivantZ;
}
else{prec->suivantZ=parc->suivantZ;}
free(parc);
if(nb_z!=NULL){(*nb_z)--;}
printf(COLOR_GREEN"zone supprime avec sucees !\n"COLOR_RESET);
}

// ==========================================
// CHOIX 2 : GESTION DES CAMIONS DE COLLECTE
// ==========================================

void menuGestionCamions(listecam*l, listeZone iz) {
    int choix;

    do {
        printf(COLOR_CYAN);
        printf("\n=============================================\n");
        printf("             GESTION DES CAMIONS\n");
        printf("=============================================\n");
        printf(COLOR_RESET);

        printf(COLOR_YELLOW);
        printf("\n");
        printf("       1. Ajouter un camion\n");
        printf("       2. Modifier un camion\n");
        printf("       3. Afficher les camions et taux\n");
        printf("       4. Supprimer un camion\n");
        printf("       0. Retour au menu principal\n");
        printf(COLOR_RESET);

        printf(COLOR_CYAN);
        printf("\n=============================================\n");
        printf(COLOR_RESET);
        printf(COLOR_GREEN);
        printf("Votre choix : ");
        printf(COLOR_RESET);

        if (scanf("%d", &choix) != 1) {
            printf(COLOR_RED "Saisie invalide.\n" COLOR_RESET);
            while (getchar() != '\n');
            choix = -1;
            continue;
        }

        switch (choix) {
            case 1:
               AjouterCamion(l,iz);
                break;
            case 2:
                ModifierCamion(l,iz);
                break;
            case 3:
                AffichierCamionettaux(*l);
                break;
            case 4:
                supprimercamion(l);
                break;
            case 0:
                printf(COLOR_GREEN "\nRetour au menu principal...\n" COLOR_RESET);
                break;
            default:
                printf(COLOR_RED "\nChoix invalide !\n" COLOR_RESET);
        }
    } while (choix != 0);
}

Camion saisirCamion(listecam l,  listeZone iz) {
    printf(COLOR_CYAN "\n===== SAISIE D'UN CAMION =====\n" COLOR_RESET);

    Camion c;
    c.id_cam = SaisirIdCamion(l);

    printf(COLOR_CYAN "Donner la matricule du camion : " COLOR_RESET);
    scanf("%19s", c.matricule);

    c.max_occup_cam = SaisirCapacite();
    c.val_occup_cam = SaisirOccupation(c.max_occup_cam);
    c.id_zone = SaisirIdzone(iz);
    c.etat_dispo = SaisirDisponibilite();
    c.nb_rotations = 0;

    return c;
}

int SaisirIdCamion(listecam l) {
    int id;
    do {
        printf(COLOR_YELLOW "\nDonner l'identifiant du camion : " COLOR_RESET);
        scanf("%d", &id);
        if (id <= 0) {
            printf(COLOR_RED "\nErreur : l'identifiant doit etre positif !\n");
            printf("Veuillez entrer un identifiant different.\n" COLOR_RESET);
        } else if (verifierIdCamion(l, id) == 0) {
            printf(COLOR_RED "\nCet identifiant existe deja !\n");
            printf("Veuillez entrer un identifiant different.\n" COLOR_RESET);
        }
    } while (id <= 0 || verifierIdCamion(l , id) == 0);

    return id;
}

float SaisirCapacite(void) {
    float capacite;
    do {
        printf(COLOR_CYAN "Donner le volume maximal du camion : " COLOR_RESET);
        scanf("%f", &capacite);
        if (capacite <= 0) {
            printf(COLOR_RED "Erreur : la capacite doit etre positive !\n");
            printf("Veuillez saisir une autre valeur.\n" COLOR_RESET);
        }
    } while (capacite <= 0);

    return capacite;
}

float SaisirOccupation(float capacite) {
    float occupation;
    do {
        printf(COLOR_CYAN "Donner l'occupation actuelle : " COLOR_RESET);
        scanf("%f", &occupation);
        if (occupation < 0 || occupation > capacite) {
            printf(COLOR_RED);
            printf("Erreur : occupation invalide !\n");
            printf("Elle doit etre comprise entre 0 et %.2f.\n", capacite);
            printf("Veuillez saisir une autre valeur.\n");
            printf(COLOR_RESET);
        }
    } while (occupation < 0 || occupation > capacite);

    return occupation;
}

int SaisirIdzone( listeZone iz) {
    int id_zone;
   // afficherZones( iz);
    do {
        printf(COLOR_CYAN "Donner l'identifiant de la zone : " COLOR_RESET);
        scanf("%d", &id_zone);
        if (id_zone <= 0) {
            printf(COLOR_RED "Erreur : identifiant de zone invalide !\n");
            printf("Veuillez saisir un autre identifiant.\n" COLOR_RESET);
        } else if (verfierZone(id_zone,  iz) == 0) {
            printf(COLOR_RED "Erreur : cette zone n'existe pas !\n");
            printf("Veuillez saisir un identifiant existant.\n" COLOR_RESET);
        }
    } while (id_zone <= 0 || verfierZone(id_zone,iz) == 0);

    return id_zone;
}

int SaisirDisponibilite(void) {
    int etat;
    do {
        printf(COLOR_CYAN "\nEtat (1 = Disponible, 0 = Non disponible) : " COLOR_RESET);
        scanf("%d", &etat);
        if (etat != 0 && etat != 1) {
            printf(COLOR_RED "Erreur : choisir uniquement 0 ou 1 !\n" COLOR_RESET);
        }
    } while (etat != 0 && etat != 1);

    return etat;
}

int AjouterCamion(listecam *l, listeZone iz) {
    noeudsCam*nouv;

    // etape 1: verifier si la liste  des zones est vide
    if(iz.debut==NULL)
    {
     printf(COLOR_RED "\nImpossible : Vous devez d'abord ajouter au moins une zone (Choix 1) !\n" COLOR_RESET);
     return 0;
    }
    // etape 2: allocation dynamique

    nouv=(noeudsCam*)malloc(sizeof(noeudsCam));
    if(nouv==NULL)
    {
        printf(COLOR_RED "Erreur d'allocation de memoire !\n" COLOR_RESET);
        return 0;
    }

    // etape 3 : saisir les information

   nouv->ElementCam= saisirCamion(*l,iz);
   // initliaser les pointeurs
    nouv->suivantCa= NULL;
    // verifier si la liste des camions est vide
     if(l->debut==NULL)
     {
         l->debut=nouv;
     }
    // ajouter le camion a la fin
    else
    {
        noeudsCam*parc=l->debut;
        while(parc->suivantCa!=NULL)
        {
            parc=parc->suivantCa;
        }
        parc->suivantCa=nouv;
    }
        printf(COLOR_GREEN "\nCamion ajoute avec succes !\n" COLOR_RESET);
    return 0;

}






void AffichierCamionettaux(listecam l) {
    float taux;
    noeudsCam*parc=l.debut;
    if (parc==NULL) {
        printf(COLOR_RED "\nAucun camion enregistre !\n" COLOR_RESET);
        return;
    }
else {
   while(parc!=NULL)
    {   if (parc->ElementCam.max_occup_cam > 0) {
            taux = ((float)parc->ElementCam.val_occup_cam / parc->ElementCam.max_occup_cam) * 100.0;
        }
        else
        {

 taux=0;
 printf(COLOR_RED "Taux de remplissage  : Impossible a calculer\n" COLOR_RESET);        }

  printf(COLOR_CYAN);
        printf("\n======================================================\n");
        printf("    INFORMATIONS DU CAMION\n");
        printf("======================================================\n");
        printf(COLOR_RESET);

        printf(COLOR_YELLOW "\n---------- Camion %d ----------\n" COLOR_RESET, parc->ElementCam.id_cam);
        printf(COLOR_YELLOW "Identifiant camion   : %d\n" COLOR_RESET, parc->ElementCam.id_cam);
        printf(COLOR_YELLOW "Matricule            : %s\n" COLOR_RESET, parc->ElementCam.matricule);
        printf(COLOR_YELLOW "Capacite maximale    : %.2f\n" COLOR_RESET,parc->ElementCam.max_occup_cam);
        printf(COLOR_YELLOW "Occupation actuelle  : %.2f\n" COLOR_RESET, parc->ElementCam.val_occup_cam);
        printf(COLOR_YELLOW "Identifiant zone     : %d\n" COLOR_RESET,parc->ElementCam.id_zone);

        if (parc->ElementCam.etat_dispo) {
            printf(COLOR_GREEN "Etat                 : Disponible\n" COLOR_RESET);
        } else {
            printf(COLOR_RED "Etat                 : Non disponible\n" COLOR_RESET);
        }

        printf(COLOR_MAGENTA "Taux de remplissage  : %.2f%%\n" COLOR_RESET, taux);
        printf(COLOR_CYAN "-----------------------------------------------------------\n" COLOR_RESET);

        parc=parc->suivantCa;
    }
}
}


void ModifierCamion(listecam *l,listeZone iz) {
    int id;
    int choix;
    noeudsCam*parc;
    // verifier si la liste est vide
    if(l->debut==NULL )
    {
         printf(COLOR_RED "\nAucun camion enregistre !\n" COLOR_RESET);
        return;
    }
    //

    printf(COLOR_CYAN "\nDonner l'identifiant du camion a modifier : " COLOR_RESET);
    scanf("%d", &id);
    parc = rechercherCamion(*l, id);

    if (parc == NULL) {
        printf(COLOR_RED "\nCamion introuvable !\n" COLOR_RESET);
        return;
    }

    printf(COLOR_YELLOW);
    printf("\n============================\n");
    printf("   MODIFICATION CAMION\n");
    printf("============================\n");
    printf(COLOR_RESET);

    printf(COLOR_CYAN);
    printf("\n1. Modifier la capacite maximale\n");
    printf("2. Modifier les autres informations\n");
    printf("Votre choix : ");
    printf(COLOR_RESET);
    scanf("%d", &choix);

    switch (choix) {
        case 1:
            parc->ElementCam.max_occup_cam = SaisirCapacite();
             parc->ElementCam.val_occup_cam =
                SaisirOccupation(parc->ElementCam.max_occup_cam);
            printf(COLOR_GREEN "\nCapacite modifiee avec succes !\n" COLOR_RESET);
            break;
        case 2:
            printf(COLOR_CYAN "\nNouveau matricule : " COLOR_RESET);
            scanf("%19s", parc->ElementCam.matricule);
             parc->ElementCam.val_occup_cam = SaisirOccupation( parc->ElementCam.max_occup_cam);
         parc->ElementCam.id_zone = SaisirIdzone(iz);
         parc->ElementCam.etat_dispo = SaisirDisponibilite();
            printf(COLOR_GREEN "\nInformations modifiees avec succes !\n" COLOR_RESET);
            break;
        case 0:
            printf("\nRetour au menu de gestion des camions...\n");
            break;
        default:
            printf(COLOR_RED "\nChoix invalide ! Veuillez choisir 1 ou 2\n" COLOR_RESET);
    }
}


int verifierIdCamion(listecam l,  int id)
{ noeudsCam*p=l.debut;
while(p!=NULL)
{
    if(p->ElementCam.id_cam==id)
        return 0;
    p=p->suivantCa;
}
return 1;
}


noeudsCam * rechercherCamion(listecam l, int id) {
 noeudsCam*parc ;
 parc=l.debut;
 while(parc!=NULL)
 {  if(parc->ElementCam.id_cam==id)
 {
     return parc;
 }
  else
  {
      parc=parc->suivantCa;
  }
 }
 return NULL;

}

int verfierZone(int id, listeZone iz )
{
 noeudsZone*parc = iz.debut;
  while(parc!=NULL)
   { if(parc->ElementZone.id_zone==id)
      {return 1;} // zone existe}
      else
        { parc=parc->suivantZ ;}

   }
   return 0; // zone inexistante


}




void supprimercamion(listecam *LCa)
{ int id;
 noeudsCam*parc;
 noeudsCam*prec;
 if(LCa->debut ==NULL)
 { printf("aucun camion a supprimer \n");
 return;

 }
printf("donner l'identfiant de camion a supprimer\n");
scanf("%d",&id);
parc=LCa->debut;
prec=NULL;
while(parc!=NULL&& parc->ElementCam.id_cam!=id   )
{ prec  =parc;
  parc=parc->suivantCa;

}

if(parc==NULL)
{
    printf(COLOR_RED"camion introuvable !\n"COLOR_RESET);
    return;
}
if(prec == NULL)
{
    LCa->debut = parc->suivantCa;
}
else
{
    prec->suivantCa = parc->suivantCa;
}
free(parc);
printf(COLOR_GREEN"camion supprime avec sucess !\n"COLOR_RESET);
}

void supprimerCamionsParZone(listecam *LCa, int id)
{
    noeudsCam *parc;
    noeudsCam *prec;

    parc = LCa->debut;
    prec = NULL;

    while (parc != NULL)
    {
        if (parc->ElementCam.id_zone == id)
        {
            // Suppression du premier element
            if (prec == NULL)
            {
                LCa->debut = parc->suivantCa;
            }
            else
            {
                prec->suivantCa = parc->suivantCa;
            }

            noeudsCam *sup = parc;
            parc = parc->suivantCa;

            free(sup);
        }
        else
        {
            prec = parc;
            parc = parc->suivantCa;
        }
    }

    printf("Les camions associes a la zone %d ont ete supprimes.\n", id);
}

// ==========================================
// CHOIX 3 : OPERATIONS DE COLLECTE ET VIDAGE
// ==========================================

void menuOperations_De_Collecte_Et_Vidage(listeCont*listcon, listecam*listcam, listeh*listhis, int *id_coll) {
    int choix3 = -1;

    while (choix3 != 0) {
        printf(COLOR_CYAN "\n[Sous-menu : Operations de collecte et vidage]\n" COLOR_RESET);
        printf("1. Vider un conteneur\n");
        printf("2. Decharger un camion\n");
        printf("3. Afficher l'historique complet des operation de collecte\n");
        printf("0. Retour au menu principal\n");
        printf("Votre choix : ");

        if (scanf("%d", &choix3) != 1) {
            printf(COLOR_RED "Erreur : Veuillez entrer un nombre valide !\n" COLOR_RESET);
            while (getchar() != '\n');
            continue;
        }
        switch (choix3) {
            case 1:
                OperationVidage(listcon,listcam,listhis,id_coll);
                break;
            case 2:
                operationdecharge(listcam);
                break;
            case 3:
                affichage_historique(listhis);
                break;
            case 0:
                break;
            default:
                printf(COLOR_RED "\nChoix invalide ! Veuillez choisir une option entre 0 et 3.\n" COLOR_RESET);
        }
    }
}

void OperationVidage(listeCont*listcon,listecam*listcam,listeh*listhis, int *id_coll) {
    if (listcon->debut==NULL){
        printf(COLOR_RED"\nil y a aucun conteneur a vider\n"COLOR_RESET);
    }

    else if (listcon->debut!=NULL){ printf(COLOR_CYAN "\n=====================\n" COLOR_RESET);
    printf(COLOR_CYAN "\nvidage d'un conteneur\n" COLOR_RESET);
    printf(COLOR_CYAN "\n=====================\n" COLOR_RESET);
    Conteneur *ind_c;
    Camion *ind_cam;
    int id_c, id_cm, bool_affich_id_cam, bool_affich_id_con;
    float val_oc_con;
    char ch[100];
    printf(COLOR_CYAN "\nID des conteneurs disponibles:\n" COLOR_RESET);
    les_conteneur_disponible(listcon, &bool_affich_id_con);
    if (bool_affich_id_con == 1) {
        fonction_entree_id_conteneur(listcon, &id_c, &ind_c);
        val_oc_con = ind_c->val_occup_cont;
        printf(COLOR_ROSE "\nLes id des camions disponibles:" COLOR_RESET);
        les_camion_disponible(listcam, val_oc_con, &bool_affich_id_cam);
        if (bool_affich_id_cam == 1) {
            fonction_entree_id_camion(listcam, &id_cm, val_oc_con, &ind_cam);
            confirmation_operation_vidage(id_c, id_cm, *ind_c, ch);
            while (1) {
                if (strcmp(ch, "non") == 0) {
                    printf(COLOR_RED "operation de vidage annule" COLOR_RESET);
                    break;
                }
                if (!enregitrement_historrique_collecte(listhis, id_c, id_cm, id_coll, val_oc_con, ind_c->id_zone))
                    break;
                ind_cam->val_occup_cam += ind_c->val_occup_cont;
                ind_c->val_occup_cont = 0;
                printf(COLOR_GREEN "operation de vidage validee" COLOR_RESET);
                break;
            }
        }
    }
}
}

void les_conteneur_disponible(listeCont*listcon, int *k) {
    *k = 0;
    noeudsCont*parc;
    parc=listcon->debut;
    while (parc!=NULL) {
        if (parc->ElementCont.val_occup_cont != 0 && parc->ElementCont.etat == true) {
            printf("%i\n", parc->ElementCont.id_cont);
            *k = 1;
        }
        parc=parc->suivantZ;
    }
    if (*k == 0) {
        printf(COLOR_GREEN "Tout les conteneurs sont vide" COLOR_RESET);
    }
}

void fonction_entree_id_conteneur(listeCont*listcon, int *id_c, Conteneur **ind_c) {
    noeudsCont*parc;
    int k = 0;
    while (1) {
        parc=listcon->debut;
        printf(COLOR_ROSE "\nChoisissez l'ID du conteneur que vous souhaitez vider:" COLOR_RESET);
        if (scanf("%i", id_c) == 0) {
            printf(COLOR_RED "\nErreur : Veuillez entrer un id invalide !\n" COLOR_RESET);
            while (getchar() != '\n');
            continue;
        }
        while (parc!=NULL) {
            if ((parc->ElementCont.id_cont == *id_c) && (parc->ElementCont.etat == true) && (parc->ElementCont.val_occup_cont > 0)) {
                k = 1;
                *ind_c = &parc->ElementCont;
                break;
            }
            parc=parc->suivantZ;
        }
        if (k == 0) {
            printf(COLOR_RED "\nl'id que vous avez entree n'est pas disponible\n" COLOR_RESET);
            continue;
        }
        break;
    }
}

void les_camion_disponible(listecam*listcam, float val_oc_con, int *dispo) {
    noeudsCam*parc;
    parc=listcam->debut;
    *dispo = 0;
    while(parc!=NULL) {
        if ((parc->ElementCam.max_occup_cam - parc->ElementCam.val_occup_cam >= val_oc_con) && (parc->ElementCam.etat_dispo == 1)) {
            printf("\n%i\n", parc->ElementCam.id_cam);
            *dispo = 1;
        }
        parc=parc->suivantCa;
    }
    if (*dispo == 0) {
        printf(COLOR_RED "\nAucun camion disponible avec une capacite suffisante !\n" COLOR_RESET);
    }
}

void fonction_entree_id_camion(listecam*listcam, int *id_cm, float val_oc_con, Camion **ind_cam) {
    noeudsCam *parc;
    int  rr = 0;
    while (1) {
        parc=listcam->debut;
        printf(COLOR_ROSE "\nChoisissez l'ID du camion que vous voulez utiliser :" COLOR_RESET);
        if (scanf("%i", id_cm) == 0) {
            printf(COLOR_RED "\nErreur : Veuillez entrer un id valide!\n" COLOR_RESET);
            while (getchar() != '\n');
            continue;
        }
        while(parc!=NULL) {
            if ((parc->ElementCam.id_cam == *id_cm) && (parc->ElementCam.etat_dispo == 1) && (parc->ElementCam.max_occup_cam - parc->ElementCam.val_occup_cam >= val_oc_con)) {
                rr = 1;
                *ind_cam = &parc->ElementCam;
                break;
            }
            parc=parc->suivantCa;
        }
        if (rr == 0) {
            printf(COLOR_RED "\nl'id que vous avez entree n'est pas disponible\n" COLOR_RESET);
            continue;
        }
        break;
    }
}

void confirmation_operation_vidage( int id_c, int id_cm,Conteneur  ind_c, char ch[]) {
    printf(COLOR_YELLOW "\nVoulez vous vider le conteneur d'id :%i\nqui admet un volume de dechet egale a:%f\npar le camion d'id :%i\n" COLOR_RESET, id_c,ind_c.val_occup_cont, id_cm);
    printf(COLOR_CYAN "oui/non:" COLOR_RESET);
    scanf("%99s", ch);
    while ((strcmp(ch, "non") && strcmp(ch, "oui")) != 0) {
        while (getchar() != '\n');
        printf(COLOR_RED "\nentree: oui ou non\n" COLOR_RESET);
        printf(COLOR_YELLOW "\nVoulez vous vider le conteneur d'id :%i\nqui admet un volume de dechet egale a:%f\npar le camion d'id :%i\n" COLOR_RESET, id_c, ind_c.val_occup_cont, id_cm);
        printf(COLOR_CYAN "oui/non:" COLOR_RESET);
        scanf("%99s", ch);
    }
}

int enregitrement_historrique_collecte(listeh*listhis, int id_c, int id_cm, int *id_coll, float val_oc_con, int id_zone) {
    noeudsHist*h,*parc;
    h=malloc(sizeof(noeudsHist));
    if(h==NULL){
        printf(COLOR_RED "Erreur d'allocation de memoire !\n" COLOR_RESET);
        return 0;
    }
    parc=listhis->debut;
    time_t secondes = time(NULL);
    struct tm *instant = localtime(&secondes);
    if(instant==NULL){
        free(h);
        printf(COLOR_RED "Erreur de date et heure !\n" COLOR_RESET);
        return 0;
    }
    (*id_coll)++;
    h->ElementHis.id_collect      = *id_coll;
    h->ElementHis.id_cont         = id_c;
    h->ElementHis.id_cam          = id_cm;
    h->ElementHis.volume_collecte = val_oc_con;
    h->ElementHis.id_zone         = id_zone;

    snprintf(h->ElementHis.date_hr_collecte.ch_date, sizeof(h->ElementHis.date_hr_collecte.ch_date),
             "Date : %02d/%02d/%04d\nHeure : %02d:%02d:%02d\n",
             instant->tm_mday, instant->tm_mon + 1, instant->tm_year + 1900,
             instant->tm_hour, instant->tm_min, instant->tm_sec);
    if(listhis->debut==NULL){
        h->suivantH=NULL;
        listhis->debut=h;
    }

    else{
        while(parc->suivantH!=NULL){
            parc=parc->suivantH;
        }
        parc->suivantH=h;
        h->suivantH=NULL;
    }
    return 1;
}
void operationdecharge(listecam*listcam) {
     if (listcam->debut==NULL){
        printf(COLOR_RED"\nil y a aucun camion a decharger\n"COLOR_RESET);
    }
    if(listcam->debut!=NULL){ printf(COLOR_CYAN "\n====================\n" COLOR_RESET);
    printf(COLOR_CYAN "\ndecharge d un camion\n" COLOR_RESET);
    printf(COLOR_CYAN "\n====================\n" COLOR_RESET);
    Camion *ind_cam;
    int id_cm, bool_id_cam;
    char ch[100];
    printf("\nles camion qui peut etre decharge:\n");
    les_camion_peut_etre_vider(listcam, &bool_id_cam);
    if (bool_id_cam == 1) {
        fonction_entree_id_camion_pour_decharge(listcam, &id_cm, &ind_cam);
        confirmation_operation_decharge( id_cm, ch, *ind_cam);
        while (1) {
            if (strcmp(ch, "non") == 0) {
                printf(COLOR_RED "operation de decharge annule" COLOR_RESET);
                break;
            }
            ind_cam->val_occup_cam = 0;
            ind_cam->etat_dispo = 1;
            ind_cam->nb_rotations++;
            printf(COLOR_GREEN "operation de decharge validee" COLOR_RESET);
            break;
        }
    }
}
}

void les_camion_peut_etre_vider(listecam*listcam, int *k) {
    noeudsCam*parc;
    parc=listcam->debut;
    *k = 0;
    while(parc!=NULL) {
        if (parc->ElementCam.val_occup_cam > 0) {
            printf("\nl'id:%i\n", parc->ElementCam.id_cam);
            printf("\nle valeur occupe dans le camion est :%.2f\nle valeur maximale que le camion peut l'importe:%.2f\n", parc->ElementCam.val_occup_cam, parc->ElementCam.max_occup_cam);
            *k = 1;
        }
        parc=parc->suivantCa;
    }
    if (*k == 0) {
        printf(COLOR_GREEN "tout les camions sont decharge" COLOR_RESET);
    }
}

void fonction_entree_id_camion_pour_decharge(listecam*listcam, int *id_cm, Camion **ind_cam) {
    noeudsCam*parc;
    int  rr = 0;
    while (1) {
        parc=listcam->debut;
        printf(COLOR_ROSE "\nChoisissez l'ID du camion que vous voulez :" COLOR_RESET);
        if (scanf("%i", id_cm) == 0) {
            printf(COLOR_RED "\nErreur : Veuillez entrer un id valide !\n" COLOR_RESET);
            while (getchar() != '\n');
            continue;
        }
        while(parc!=NULL) {
            if ((parc->ElementCam.id_cam == *id_cm) && (parc->ElementCam.val_occup_cam > 0)) {
                rr = 1;
                *ind_cam = &parc->ElementCam;
                break;
            }
            if ((parc->ElementCam.id_cam == *id_cm) && (parc->ElementCam.val_occup_cam == 0)) {
                printf(COLOR_GREEN "\nCe camion est deja decharge\n" COLOR_RESET);
                break;
            }
            parc=parc->suivantCa;
        }
        if (rr == 0) {
            printf(COLOR_RED "\nl'id que vous avez entree n'est pas disponible\n" COLOR_RESET);
            continue;
        }
        break;
    }
}

void confirmation_operation_decharge( int id_cm, char ch[], Camion ind_cam) {
    printf(COLOR_YELLOW "\nVoulez vous decharger le camion d'id :%i\nqui admet un volume de dechet egale a:%f\nest qui peut etre rempit jusqu a  :%f\n" COLOR_RESET, id_cm, ind_cam.val_occup_cam, ind_cam.max_occup_cam);
    printf(COLOR_CYAN "oui/non:" COLOR_RESET);
    scanf("%99s", ch);
    while ((strcmp(ch, "non") && strcmp(ch, "oui")) != 0) {
        while (getchar() != '\n');
        printf(COLOR_RED "\nentree: oui ou non\n" COLOR_RESET);
        printf(COLOR_YELLOW "\nVoulez vous decharger le camion d'id :%i\nqui admet un volume de dechet egale a:%f\nest qui peut etre rempit jusqu a  :%f\n" COLOR_RESET, id_cm, ind_cam.val_occup_cam, ind_cam.max_occup_cam);
        printf(COLOR_CYAN "oui/non:" COLOR_RESET);
        scanf("%99s", ch);
    }
}

void affichage_historique(listeh*listhis) {
    int i=1;
    noeudsHist *parc;
    parc=listhis->debut;
    if (parc==NULL) {
        printf(COLOR_RED "aucun operation de vidage a ete effectue" COLOR_RESET);
    }
    if (parc!=NULL) {
        printf(COLOR_CYAN "\n=========================================================\n" COLOR_RESET);
        printf(COLOR_CYAN "\nAffichage d'historique complet des operations de collecte\n" COLOR_RESET);
        printf(COLOR_CYAN "\n=========================================================\n" COLOR_RESET);
        while(parc!=NULL) {
            printf(COLOR_ROSE "\n===========\n" COLOR_RESET);
            printf(COLOR_ROSE "\ncollecte %i\n" COLOR_RESET, i );
            printf(COLOR_ROSE "\n===========\n" COLOR_RESET);
            printf("\nid collecte :%i\n", parc->ElementHis.id_collect);
            printf("\nid conteneur :%i\n", parc->ElementHis.id_cont);
            printf("\nvaleur occupe du conteneur :%.2f\n", parc->ElementHis.volume_collecte);
            printf("\nid camion :%i\n", parc->ElementHis.id_cam);
            printf("\n%s\n", parc->ElementHis.date_hr_collecte.ch_date);
            i++;
            parc=parc->suivantH;
        }
    }
}

// ==========================================
//            CHOIX 4
// ==========================================

// Calcul du taux de remplissage d'un conteneur
float tauxRemplissageConteneur(Conteneur c) {
    if (c.max_occup_cont <= 0)
        return 0;
    return (c.val_occup_cont / c.max_occup_cont) * 100.0f;
}

static void afficherUnConteneur(Conteneur c) {
    printf("ID: %d | Zone: %d | Lieu: %s | Remplissage: %.1f/%.1f L (%.1f%%) | Etat: %s",
           c.id_cont, c.id_zone, c.emplacement, c.val_occup_cont,
           c.max_occup_cont, tauxRemplissageConteneur(c), c.etat ? "Actif" : "En panne");
    if (c.val_occup_cont >= c.max_occup_cont)
        printf(COLOR_RED " [SATURE]\n" COLOR_RESET);
    else if (c.val_occup_cont >= c.val_notif_cont)
        printf(COLOR_YELLOW " [ALERTE]\n" COLOR_RESET);
    else
        printf("\n");
}

// Comparaison des priorites : taux decroissant, puis ID croissant
static int plusPrioritaire(Conteneur a, Conteneur b) {
    float ta = tauxRemplissageConteneur(a);
    float tb = tauxRemplissageConteneur(b);
    return ta > tb || (ta == tb && a.id_cont < b.id_cont);
}

void afficherAlertesPrioritaires(listeCont LC) {
    noeudsCont *dernier = NULL;
    noeudsCont *p, *prioritaire;
    int trouve = 0;

    printf(COLOR_CYAN "\n--- CONTENEURS PRIORITAIRES ---\n" COLOR_RESET);
    // Chercher le prochain conteneur prioritaire sans modifier la liste
    do {
        prioritaire = NULL;
        p = LC.debut;
        while (p != NULL) {
            if (p->ElementCont.val_occup_cont >= p->ElementCont.val_notif_cont ||
                p->ElementCont.val_occup_cont >= p->ElementCont.max_occup_cont) {
                if (dernier == NULL || plusPrioritaire(dernier->ElementCont, p->ElementCont)) {
                    if (prioritaire == NULL || plusPrioritaire(p->ElementCont, prioritaire->ElementCont))
                        prioritaire = p;
                }
            }
            p = p->suivantZ;
        }
        if (prioritaire != NULL) {
            afficherUnConteneur(prioritaire->ElementCont);
            dernier = prioritaire;
            trouve = 1;
        }
    } while (prioritaire != NULL);

    if (!trouve)
        printf(COLOR_GREEN "Aucun conteneur en alerte ou sature.\n" COLOR_RESET);
}

void statistiquesParZone(listeZone LZ, listeCont LC, listeh LH) {
    noeudsZone *z = LZ.debut;
    if (z == NULL) {
        printf(COLOR_RED "Aucune zone enregistree.\n" COLOR_RESET);
        return;
    }
    printf(COLOR_CYAN "\n--- STATISTIQUES PAR ZONE ---\n" COLOR_RESET);
    while (z != NULL) {
        float occupation = 0, capacite = 0, volume = 0, taux = 0;
        int nb = 0;
        noeudsCont *c = LC.debut;
        noeudsHist *h = LH.debut;

        // Somme des occupations et des capacites des conteneurs de la zone
        while (c != NULL) {
            if (c->ElementCont.id_zone == z->ElementZone.id_zone) {
                occupation += c->ElementCont.val_occup_cont;
                capacite += c->ElementCont.max_occup_cont;
                nb++;
            }
            c = c->suivantZ;
        }
        // Somme des volumes collectes dans cette zone
        while (h != NULL) {
            if (h->ElementHis.id_zone == z->ElementZone.id_zone)
                volume += h->ElementHis.volume_collecte;
            h = h->suivantH;
        }
        if (capacite > 0)
            taux = (occupation / capacite) * 100.0f;
        printf("Zone %d (%s) | Conteneurs: %d | Remplissage: %.1f/%.1f L (%.1f%%) | Volume collecte: %.1f L\n",
               z->ElementZone.id_zone, z->ElementZone.nom_zone, nb,
               occupation, capacite, taux, volume);
        z = z->suivantZ;
    }
}

void statistiquesParCamion(listecam LCa, listeh LH) {
    noeudsCam *c = LCa.debut;
    if (c == NULL) {
        printf(COLOR_RED "Aucun camion enregistre.\n" COLOR_RESET);
        return;
    }
    printf(COLOR_CYAN "\n--- STATISTIQUES PAR CAMION ---\n" COLOR_RESET);
    while (c != NULL) {
        float volume = 0;
        int nb_collectes = 0;
        noeudsHist *h = LH.debut;
        while (h != NULL) {
            if (h->ElementHis.id_cam == c->ElementCam.id_cam) {
                volume += h->ElementHis.volume_collecte;
                nb_collectes++;
            }
            h = h->suivantH;
        }
        printf("Camion %d (%s) | Volume collecte: %.1f L | Collectes: %d | Rotations: %d\n",
               c->ElementCam.id_cam, c->ElementCam.matricule, volume,
               nb_collectes, c->ElementCam.nb_rotations);
        c = c->suivantCa;
    }
}

// Tri par selection : echanger les elements, sans changer les pointeurs
void trierConteneurs(listeCont LC) {
    noeudsCont *p = LC.debut;
    while (p != NULL) {
        noeudsCont *max = p;
        noeudsCont *q = p->suivantZ;
        while (q != NULL) {
            if (plusPrioritaire(q->ElementCont, max->ElementCont))
                max = q;
            q = q->suivantZ;
        }
        if (max != p) {
            Conteneur temp = p->ElementCont;
            p->ElementCont = max->ElementCont;
            max->ElementCont = temp;
        }
        p = p->suivantZ;
    }
}

// Transformer la date JJ/MM/AAAA et l'heure en un nombre AAAAMMJJHHMMSS
static long long cleDate(Historique h) {
    int j, m, a, heure, minute, seconde;
    if (sscanf(h.date_hr_collecte.ch_date, "Date : %d/%d/%d\nHeure : %d:%d:%d",
               &j, &m, &a, &heure, &minute, &seconde) != 6)
        return 0;
    return a * 10000000000LL + m * 100000000LL + j * 1000000LL
           + heure * 10000LL + minute * 100LL + seconde;
}

void trierOperations(listeh LH) {
    noeudsHist *p = LH.debut;
    while (p != NULL) {
        noeudsHist *max = p;
        noeudsHist *q = p->suivantH;
        while (q != NULL) {
            if (cleDate(q->ElementHis) > cleDate(max->ElementHis) ||
                (cleDate(q->ElementHis) == cleDate(max->ElementHis) &&
                 q->ElementHis.id_collect > max->ElementHis.id_collect))
                max = q;
            q = q->suivantH;
        }
        if (max != p) {
            Historique temp = p->ElementHis;
            p->ElementHis = max->ElementHis;
            max->ElementHis = temp;
        }
        p = p->suivantH;
    }
}

static int lireEntierChoix4(int *valeur) {
    int resultat = scanf("%d", valeur);
    int c = getchar();
    if (resultat == 1 && (c == '\n' || c == EOF))
        return 1;
    while (c != '\n' && c != EOF)
        c = getchar();
    printf(COLOR_RED "Saisie invalide. Veuillez entrer un entier.\n" COLOR_RESET);
    return 0;
}

void menuTri(listeCont LC, int nb_c, listeh LH) {
    int choix = -1;
    while (choix != 0) {
        printf(COLOR_CYAN "\n--- TRI ---\n" COLOR_RESET);
        printf("1. Conteneurs par taux de remplissage decroissant\n");
        printf("2. Operations par date (plus recente en premier)\n");
        printf("0. Retour\nVotre choix : ");
        if (!lireEntierChoix4(&choix)) {
            if (feof(stdin)) return;
            continue;
        }
        switch (choix) {
            case 1:
                trierConteneurs(LC);
                afficherConteneurs(LC, nb_c);
                break;
            case 2:
                trierOperations(LH);
                affichage_historique(&LH);
                break;
            case 0:
                break;
            default:
                printf(COLOR_RED "Choix invalide.\n" COLOR_RESET);
        }
    }
}

void rechercherConteneurs(listeCont LC, int critere) {
    int id = 0, trouve = 0;
    char emplacement[100];
    noeudsCont *p = LC.debut;
    if (critere == 2) {
        printf("Entrez l'emplacement (ou une partie) : ");
        if (scanf(" %99[^\n]", emplacement) != 1)
            return;
        int c;
        while ((c = getchar()) != '\n' && c != EOF);
    } else {
        printf("Entrez l'ID %s : ", critere == 1 ? "du conteneur" : "de la zone");
        if (!lireEntierChoix4(&id))
            return;
    }
    while (p != NULL) {
        if ((critere == 1 && p->ElementCont.id_cont == id) ||
            (critere == 2 && strstr(p->ElementCont.emplacement, emplacement) != NULL) ||
            (critere == 3 && p->ElementCont.id_zone == id)) {
            afficherUnConteneur(p->ElementCont);
            trouve = 1;
        }
        p = p->suivantZ;
    }
    if (!trouve)
        printf(COLOR_RED "Aucun conteneur trouve.\n" COLOR_RESET);
}

void rechercherCamions(listecam LCa, int critere) {
    int id, trouve = 0;
    noeudsCam *p = LCa.debut;
    printf("Entrez l'ID %s : ", critere == 1 ? "du camion" : "de la zone");
    if (!lireEntierChoix4(&id))
        return;
    while (p != NULL) {
        if ((critere == 1 && p->ElementCam.id_cam == id) ||
            (critere == 2 && p->ElementCam.id_zone == id)) {
            printf("ID: %d | Matricule: %s | Zone: %d | Occupation: %.1f/%.1f L | Etat: %s\n",
                   p->ElementCam.id_cam, p->ElementCam.matricule, p->ElementCam.id_zone,
                   p->ElementCam.val_occup_cam, p->ElementCam.max_occup_cam,
                   p->ElementCam.etat_dispo ? "Disponible" : "Non disponible");
            trouve = 1;
        }
        p = p->suivantCa;
    }
    if (!trouve)
        printf(COLOR_RED "Aucun camion trouve.\n" COLOR_RESET);
}

void menuRecherche(listeCont LC, listecam LCa) {
    int choix = -1;
    while (choix != 0) {
        printf(COLOR_CYAN "\n--- RECHERCHE ---\n" COLOR_RESET);
        printf("1. Conteneur par ID\n2. Conteneur par emplacement\n3. Conteneurs par zone\n");
        printf("4. Camion par ID\n5. Camions par zone\n0. Retour\nVotre choix : ");
        if (!lireEntierChoix4(&choix)) {
            if (feof(stdin)) return;
            continue;
        }
        switch (choix) {
            case 1:
            case 2:
            case 3:
                rechercherConteneurs(LC, choix);
                break;
            case 4:
            case 5:
                rechercherCamions(LCa, choix - 3);
                break;
            case 0:
                break;
            default:
                printf(COLOR_RED "Choix invalide.\n" COLOR_RESET);
        }
    }
}

void menuStatistiquesAlertes(listeZone LZ, listeCont LC, listecam LCa, listeh LH, int nb_c) {
    int choix = -1;
    while (choix != 0) {
        printf(COLOR_CYAN "\n====== STATISTIQUES ET ALERTES ======\n" COLOR_RESET);
        printf("1. Liste prioritaire des conteneurs\n");
        printf("2. Statistiques par zone\n");
        printf("3. Statistiques par camion\n");
        printf("4. Tri des conteneurs et des operations\n");
        printf("5. Recherche de conteneurs et camions\n");
        printf("0. Retour au menu principal\nVotre choix : ");
        if (!lireEntierChoix4(&choix)) {
            if (feof(stdin)) return;
            continue;
        }
        switch (choix) {
            case 1:
                afficherAlertesPrioritaires(LC);
                break;
            case 2:
                statistiquesParZone(LZ, LC, LH);
                break;
            case 3:
                statistiquesParCamion(LCa, LH);
                break;
            case 4:
                menuTri(LC, nb_c, LH);
                break;
            case 5:
                menuRecherche(LC, LCa);
                break;
            case 0:
                break;
            default:
                printf(COLOR_RED "Choix invalide.\n" COLOR_RESET);
        }
    }
}

// ==========================================
// GESTION DES FICHIERS TEXTE
// ==========================================

static const char *fichiers[] = {"zones.txt", "conteneurs.txt", "camions.txt", "historique.txt"};

static int lireLigne(FILE *f, char ligne[], int taille) {
    if (fgets(ligne, taille, f) == NULL || strchr(ligne, '\n') == NULL)
        return 0;
    ligne[strcspn(ligne, "\r\n")] = '\0';
    return 1;
}

static int chargerZones(FILE *f, listeZone *LZ, int *nb_zones) {
    char ligne[200], reste;
    // place indique ou raccorder le prochain noeud, sans inverser la liste.
    noeudsZone **place = &LZ->debut;
    Zone z;

    while (lireLigne(f, ligne, sizeof(ligne))) {
        if (strcmp(ligne, "FIN") == 0)
            return fgetc(f) == EOF && !ferror(f);

        if (sscanf(ligne, "%d %c", &z.id_zone, &reste) != 1)
            return 0;
        if (!lireLigne(f, ligne, sizeof(ligne)) || strlen(ligne) >= sizeof(z.nom_zone))
            return 0;
        strcpy(z.nom_zone, ligne);
        if (!lireLigne(f, ligne, sizeof(ligne)) || strlen(ligne) >= sizeof(z.description))
            return 0;
        strcpy(z.description, ligne);

        *place = malloc(sizeof(noeudsZone));
        if (*place == NULL)
            return 0;
        (*place)->ElementZone = z;
        (*place)->suivantZ = NULL;
        place = &(*place)->suivantZ;
        (*nb_zones)++;
    }
    return 0;
}

static int chargerConteneurs(FILE *f, listeCont *LC, int *nb_cont) {
    char ligne[200], reste;
    noeudsCont **place = &LC->debut;
    Conteneur c;
    int etat;

    while (lireLigne(f, ligne, sizeof(ligne))) {
        if (strcmp(ligne, "FIN") == 0)
            return fgetc(f) == EOF && !ferror(f);

        if (sscanf(ligne, "%d %f %f %f %d %d %c", &c.id_cont, &c.max_occup_cont, &c.val_notif_cont,
                   &c.val_occup_cont, &c.id_zone, &etat, &reste) != 6)
            return 0;
        if (etat != 0 && etat != 1)
            return 0;
        c.etat = etat;
        if (!lireLigne(f, ligne, sizeof(ligne)) || strlen(ligne) >= sizeof(c.emplacement))
            return 0;
        strcpy(c.emplacement, ligne);

        *place = malloc(sizeof(noeudsCont));
        if (*place == NULL)
            return 0;
        (*place)->ElementCont = c;
        (*place)->suivantZ = NULL;
        place = &(*place)->suivantZ;
        (*nb_cont)++;
    }
    return 0;
}

static int chargerCamions(FILE *f, listecam *LCa) {
    char ligne[200], reste;
    noeudsCam **place = &LCa->debut;
    Camion c;
    int etat;

    while (lireLigne(f, ligne, sizeof(ligne))) {
        if (strcmp(ligne, "FIN") == 0)
            return fgetc(f) == EOF && !ferror(f);

        if (sscanf(ligne, "%d %f %f %d %d %d %c", &c.id_cam, &c.max_occup_cam, &c.val_occup_cam,
                   &c.id_zone, &etat, &c.nb_rotations, &reste) != 6)
            return 0;
        if (etat != 0 && etat != 1)
            return 0;
        c.etat_dispo = etat;
        if (!lireLigne(f, ligne, sizeof(ligne)) || strlen(ligne) >= sizeof(c.matricule))
            return 0;
        strcpy(c.matricule, ligne);

        *place = malloc(sizeof(noeudsCam));
        if (*place == NULL)
            return 0;
        (*place)->ElementCam = c;
        (*place)->suivantCa = NULL;
        place = &(*place)->suivantCa;
    }
    return 0;
}

static int chargerHistorique(FILE *f, listeh *LH, int *id_coll) {
    char ligne[200], reste;
    noeudsHist **place = &LH->debut;
    Historique h;

    while (lireLigne(f, ligne, sizeof(ligne))) {
        if (strcmp(ligne, "FIN") == 0)
            return fgetc(f) == EOF && !ferror(f);

        if (sscanf(ligne, "%d %d %d %d %f %c", &h.id_collect, &h.id_cont, &h.id_cam,
                   &h.id_zone, &h.volume_collecte, &reste) != 5)
            return 0;
        char date[40], heure[40];
        if (!lireLigne(f, date, sizeof(date)) || !lireLigne(f, heure, sizeof(heure)))
            return 0;
        snprintf(h.date_hr_collecte.ch_date, sizeof(h.date_hr_collecte.ch_date),
                 "%s\n%s\n", date, heure);
        if (cleDate(h) == 0)
            return 0;

        *place = malloc(sizeof(noeudsHist));
        if (*place == NULL)
            return 0;
        (*place)->ElementHis = h;
        (*place)->suivantH = NULL;
        place = &(*place)->suivantH;
        if (h.id_collect > *id_coll)
            *id_coll = h.id_collect;
    }
    return 0;
}

int chargerDonnees(listeZone *LZ, listeCont *LC, listecam *LCa, listeh *LH,
                   int *nb_zones, int *nb_cont, int *id_coll) {
    FILE *f;
    int absents = 0, ok = 0;

    for (int i = 0; i < 4; i++) {
        f = fopen(fichiers[i], "r");
        if (f == NULL) {
            if (errno != ENOENT) {
                perror(fichiers[i]);
                return 0;
            }
            absents++;
            continue;
        }

        switch (i) {
            case 0: ok = chargerZones(f, LZ, nb_zones); break;
            case 1: ok = chargerConteneurs(f, LC, nb_cont); break;
            case 2: ok = chargerCamions(f, LCa); break;
            case 3: ok = chargerHistorique(f, LH, id_coll); break;
        }
        fclose(f);
        if (!ok) {
            printf("Erreur de lecture de %s\n", fichiers[i]);
            return 0;
        }
    }

    // Au premier lancement, aucun des quatre fichiers n'existe.
    if (absents != 0 && absents != 4) {
        printf("Sauvegarde incomplete.\n");
        return 0;
    }
    return 1;
}

int sauvegarderDonnees(listeZone LZ, listeCont LC, listecam LCa, listeh LH) {
    FILE *f[4];
    const char *temp[] = {"zones.txt.tmp", "conteneurs.txt.tmp", "camions.txt.tmp", "historique.txt.tmp"};
    const char *ancien[] = {"zones.txt.bak", "conteneurs.txt.bak", "camions.txt.bak", "historique.txt.bak"};
    int i, ok = 1, copie[4] = {0};

    for (i = 0; i < 4; i++) {
        f[i] = fopen(ancien[i], "r");
        if (f[i] != NULL) {
            fclose(f[i]);
            printf("Copie de sauvegarde deja presente : %s\n", ancien[i]);
            return 0;
        }
    }

    for (i = 0; i < 4; i++) {
        f[i] = fopen(temp[i], "w");
        if (f[i] == NULL) {
            perror(temp[i]);
            for (int j = 0; j < i; j++)
                fclose(f[j]);
            return 0;
        }
    }

    for (noeudsZone *p = LZ.debut; p != NULL; p = p->suivantZ) {
        Zone z = p->ElementZone;
        fprintf(f[0], "%d\n%s\n%s\n", z.id_zone, z.nom_zone, z.description);
    }

    for (noeudsCont *p = LC.debut; p != NULL; p = p->suivantZ) {
        Conteneur c = p->ElementCont;
        fprintf(f[1], "%d %.9g %.9g %.9g %d %d\n%s\n", c.id_cont, c.max_occup_cont, c.val_notif_cont,
                c.val_occup_cont, c.id_zone, c.etat, c.emplacement);
    }

    for (noeudsCam *p = LCa.debut; p != NULL; p = p->suivantCa) {
        Camion c = p->ElementCam;
        fprintf(f[2], "%d %.9g %.9g %d %d %d\n%s\n", c.id_cam, c.max_occup_cam, c.val_occup_cam,
                c.id_zone, c.etat_dispo, c.nb_rotations, c.matricule);
    }

    for (noeudsHist *p = LH.debut; p != NULL; p = p->suivantH) {
        Historique h = p->ElementHis;
        fprintf(f[3], "%d %d %d %d %.9g\n%s", h.id_collect, h.id_cont, h.id_cam,
                h.id_zone, h.volume_collecte, h.date_hr_collecte.ch_date);
    }

    for (i = 0; i < 4; i++) {
        fprintf(f[i], "FIN\n");
        if (ferror(f[i]))
            ok = 0;
        if (fclose(f[i]) != 0)
            ok = 0;
    }
    if (!ok)
        return 0;

    // Garder les anciens fichiers jusqu'a la fin de la sauvegarde.
    for (i = 0; i < 4; i++) {
        if (rename(fichiers[i], ancien[i]) == 0)
            copie[i] = 1;
        else if (errno != ENOENT)
            break;
        if (rename(temp[i], fichiers[i]) != 0)
            break;
    }

    if (i < 4) {
        perror(fichiers[i]);
        for (int j = 0; j < 4; j++) {
            if (j < i)
                remove(fichiers[j]);
            if (copie[j] && rename(ancien[j], fichiers[j]) != 0)
                perror(ancien[j]);
            remove(temp[j]);
        }
        return 0;
    }
    for (i = 0; i < 4; i++)
        if (copie[i])
            remove(ancien[i]);
    return 1;
}
