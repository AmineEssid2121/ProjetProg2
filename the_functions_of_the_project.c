#include "the_head_of_the_project.h"
#include <string.h>
#include <time.h>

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
    LZ->fin = NULL;
    LC->debut = NULL;
    LC->fin = NULL;
    LCa->debut = NULL;
    LCa->fin = NULL;
    LH->debut = NULL;
    LH->fin = NULL;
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

    while (choix != 0) {
        afficherMenuPrincipal();

        if (scanf("%d", &choix) != 1) {
            printf(COLOR_RED "Erreur : Veuillez entrer un nombre valide !\n" COLOR_RESET);
            while (getchar() != '\n');
            continue;
        }

        switch (choix) {
            case 1:
                menuGestionZonesConteneurs(&LZ, &nb_zones, &LC, &nb_cont);
                break;
            case 2:
                menuGestionCamions(&LCa, LZ);
                break;
            case 3:
                menuOperations_De_Collecte_Et_Vidage(&LC, &LCa, &LH, &id_coll);
                break;
            case 4:
                menuStatistiquesAlertes();
                break;
            case 0:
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
    LZ.fin = NULL;
    while (LC.debut != NULL) {
        noeudsCont *p = LC.debut;
        LC.debut = LC.debut->suivantZ;
        free(p);
    }
    LC.fin = NULL;
    while (LCa.debut != NULL) {
        noeudsCam *p = LCa.debut;
        LCa.debut = LCa.debut->suivantCa;
        free(p);
    }
    LCa.fin = NULL;
    while (LH.debut != NULL) {
        noeudsHist *p = LH.debut;
        LH.debut = LH.debut->suivantH;
        free(p);
    }
    LH.fin = NULL;
}

// ==========================================
// CHOIX 1 : GESTION DES ZONES ET CONTENEURS
// ==========================================

void menuGestionZonesConteneurs(listeZone *LZ, int *nb_zones, listeCont *LC, int *nb_cont) {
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
            case 0:
                printf("Retour au menu principal...\n");
                break;
            default:
                printf(COLOR_RED "Option invalide ! (0 a 7)\n" COLOR_RESET);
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
    p->precedentZ = NULL;
    // Insertion en fin de liste avec double chainage
    if (LZ->debut == NULL) {
        LZ->debut = p;
        LZ->fin = p;
    } else {
        LZ->fin->suivantZ = p;
        p->precedentZ = LZ->fin;
        LZ->fin = p;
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
    p->precedentZ = NULL;
    // Insertion en fin de liste avec double chainage
    if (LC->debut == NULL) {
        LC->debut = p;
        LC->fin = p;
    } else {
        LC->fin->suivantZ = p;
        p->precedentZ = LC->fin;
        LC->fin = p;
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
    nouv->precedentCa=NULL;
    // verifier si la liste des camions est vide
     if(l->debut==NULL)
     {
         l->debut=nouv;
         l->fin=nouv;
     }
    // ajouter le camion a la fin
    else
    {  nouv->precedentCa=l->fin;
        l->fin->suivantCa=nouv;
        l->fin=nouv;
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
                if (!enregitrement_historrique_collecte(listhis, id_c, id_cm, id_coll, val_oc_con))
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

int enregitrement_historrique_collecte(listeh*listhis, int id_c, int id_cm, int *id_coll, float val_oc_con) {
    noeudsHist*h,*parc,*pres;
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

    snprintf(h->ElementHis.date_hr_collecte.ch_date, sizeof(h->ElementHis.date_hr_collecte.ch_date),
             "Date : %02d/%02d/%04d\nHeure : %02d:%02d:%02d\n",
             instant->tm_mday, instant->tm_mon + 1, instant->tm_year + 1900,
             instant->tm_hour, instant->tm_min, instant->tm_sec);
    if(listhis->debut==NULL){
        h->suivantH=NULL;
        h->precedentH=NULL;
        listhis->debut=h;
        listhis->fin=h;
    }

    else{
        while(parc->suivantH!=NULL){
            parc=parc->suivantH;
        }
        pres=parc;
        parc->suivantH=h;
        h->suivantH=NULL;
        h->precedentH=pres;
        listhis->fin=h;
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

void menuStatistiquesAlertes(void) {
    printf(COLOR_CYAN "\n[Sous-menu : Statistiques et alertes]\n" COLOR_RESET);
}
