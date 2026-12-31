Collecte des déchets | ENIT – 1A Télécommunications

Démarrage sous Windows 10 ou 11 (64 bits)
Extraire tout le dossier dans un emplacement accessible en écriture.
Ouvrir Classique.exe. La compilation est facultative.

Reprendre une sauvegarde
Fermer la console et la fenêtre graphique. Copier ensemble zones.txt,
conteneurs.txt, camions.txt et historique.txt à côté de Classique.exe.
Garder une copie des originaux. Ne pas lancer les deux versions en même temps.
Sans ces fichiers, le premier ajout initialise une nouvelle sauvegarde.
L'interface enregistre chaque modification, la console enregistre au choix 0.

Première collecte
1. Dans Zones, cliquer sur Ajouter et renseigner une zone.
2. Ajouter un conteneur actif de 100 L rempli à 85 L, seuil à 80 L.
3. Ajouter un camion disponible de capacité 500 L et d'occupation 0 L.
4. Dans Alertes, sélectionner le conteneur puis cliquer sur Collecter.
   Choisir un camion et confirmer. Vérifier Historique puis Statistiques.
5. Dans Camions, sélectionner le camion et cliquer sur Décharger.
   Le nombre de rotations augmente d'une unité.

Le champ de recherche filtre le texte des lignes. La liste à côté filtre par zone.
Double-cliquer sur une zone, un conteneur ou un camion pour le modifier.
Pour signaler une panne, modifier le champ État du conteneur.
La suppression d'une zone supprime aussi ses conteneurs et ses camions.
Éviter de réutiliser leurs identifiants car les statistiques utilisent l'historique.

Compilation de l'interface
Avec MinGW-w64 (gcc et windres dans le PATH), fermer Collecte et ouvrir Compiler_classique.bat.
Le script compile interface.c avec the_functions_of_the_project.c.
Les textes de l'interface utilisent la page de codes Windows occidentale (1252).

Compilation de la console d'origine dans PowerShell
gcc -std=c11 main.c the_functions_of_the_project.c -o Console.exe
.\Console.exe
