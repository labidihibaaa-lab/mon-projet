#include <errno.h>
#include <float.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FICHIER_STOCK "stock.txt"
#define NOMBRE_MAX_ARTICLES 1000
#define TAILLE_NOM 100
#define TAILLE_SAISIE 256

/* La structure Article regroupe les informations d'un article. */
typedef struct {
    int id;
    char nom[TAILLE_NOM];
    int quantite;
    double prix;
} Article;

/*
 * Lit une ligne au clavier.
 * La fonction retourne 1 si une ligne a été lue, et 0 si le programme
 * reçoit la fin de l'entrée (EOF).
 */
int lire_ligne(char message[], char texte[], int taille)
{
    while (1) {
        int longueur;
        int caractere;

        printf("%s", message);

        if (fgets(texte, taille, stdin) == NULL) {
            return 0;
        }

        longueur = (int)strlen(texte);
        if (longueur > 0 && texte[longueur - 1] == '\n') {
            texte[longueur - 1] = '\0';
            return 1;
        }

        if (feof(stdin)) {
            return 1;
        }

        /* On vide le reste d'une ligne trop longue avant de recommencer. */
        while ((caractere = getchar()) != '\n' && caractere != EOF) {
        }
        printf("Saisie trop longue. Veuillez recommencer.\n");
    }
}

/* Lit un entier positif ou nul et recommence si la saisie est invalide. */
int lire_entier(char message[], int *valeur)
{
    char texte[TAILLE_SAISIE];
    char *fin;
    long nombre;

    while (1) {
        if (lire_ligne(message, texte, TAILLE_SAISIE) == 0) {
            return 0;
        }

        errno = 0;
        nombre = strtol(texte, &fin, 10);

        if (errno == 0 && fin != texte && *fin == '\0' &&
            nombre >= 0 && nombre <= INT_MAX) {
            *valeur = (int)nombre;
            return 1;
        }

        printf("Veuillez saisir un nombre entier valide.\n");
    }
}

/* Lit un prix positif ou nul et recommence si la saisie est invalide. */
int lire_prix(char message[], double *valeur)
{
    char texte[TAILLE_SAISIE];
    char *fin;
    double nombre;

    while (1) {
        if (lire_ligne(message, texte, TAILLE_SAISIE) == 0) {
            return 0;
        }

        errno = 0;
        nombre = strtod(texte, &fin);

        if (errno == 0 && fin != texte && *fin == '\0' &&
            nombre >= 0.0 && nombre <= DBL_MAX) {
            *valeur = nombre;
            return 1;
        }

        printf("Veuillez saisir un prix valide et positif ou nul.\n");
    }
}

/*
 * Charge les articles depuis le fichier texte.
 * Chaque ligne du fichier suit le format : id,nom,quantite,prix
 */
int charger_articles(Article articles[], int *nombre_articles)
{
    FILE *fichier;
    char ligne[TAILLE_SAISIE];

    *nombre_articles = 0;
    fichier = fopen(FICHIER_STOCK, "r");

    if (fichier == NULL) {
        if (errno == ENOENT) {
            return 1;
        }
        perror("Impossible d'ouvrir le fichier de stock");
        return 0;
    }

    while (fgets(ligne, TAILLE_SAISIE, fichier) != NULL) {
        Article article;
        char caractere_supplementaire;
        int champs_lus;
        int i;

        champs_lus = sscanf(ligne, "%d,%99[^,],%d,%lf %c",
                            &article.id, article.nom, &article.quantite,
                            &article.prix, &caractere_supplementaire);

        if (champs_lus != 4 || article.id <= 0 ||
            article.quantite < 0 ||
            !(article.prix >= 0.0 && article.prix <= DBL_MAX) ||
            *nombre_articles >= NOMBRE_MAX_ARTICLES) {
            printf("Erreur : une ligne du fichier %s est invalide.\n",
                   FICHIER_STOCK);
            fclose(fichier);
            return 0;
        }

        for (i = 0; i < *nombre_articles; i++) {
            if (articles[i].id == article.id) {
                printf("Erreur : deux articles ont le même identifiant.\n");
                fclose(fichier);
                return 0;
            }
        }

        articles[*nombre_articles] = article;
        *nombre_articles = *nombre_articles + 1;
    }

    if (ferror(fichier)) {
        perror("Erreur lors de la lecture du fichier de stock");
        fclose(fichier);
        return 0;
    }

    if (fclose(fichier) != 0) {
        perror("Erreur lors de la fermeture du fichier de stock");
        return 0;
    }

    return 1;
}

/* Enregistre tous les articles dans le fichier texte. */
int enregistrer_articles(Article articles[], int nombre_articles)
{
    FILE *fichier;
    int i;

    fichier = fopen(FICHIER_STOCK, "w");
    if (fichier == NULL) {
        perror("Impossible d'enregistrer le fichier de stock");
        return 0;
    }

    for (i = 0; i < nombre_articles; i++) {
        if (fprintf(fichier, "%d,%s,%d,%.2f\n",
                    articles[i].id, articles[i].nom,
                    articles[i].quantite, articles[i].prix) < 0) {
            perror("Erreur lors de l'écriture du fichier de stock");
            fclose(fichier);
            return 0;
        }
    }

    if (fclose(fichier) != 0) {
        perror("Erreur lors de la fermeture du fichier de stock");
        return 0;
    }

    return 1;
}

/* Cherche un article à partir de son identifiant. */
int chercher_article(Article articles[], int nombre_articles, int id)
{
    int i;

    for (i = 0; i < nombre_articles; i++) {
        if (articles[i].id == id) {
            return i;
        }
    }

    return -1;
}

/* Calcule le prochain identifiant disponible. */
int prochain_id(Article articles[], int nombre_articles)
{
    int plus_grand_id = 0;
    int i;

    for (i = 0; i < nombre_articles; i++) {
        if (articles[i].id > plus_grand_id) {
            plus_grand_id = articles[i].id;
        }
    }

    if (plus_grand_id == INT_MAX) {
        return -1;
    }

    return plus_grand_id + 1;
}

/* Affiche une ligne contenant les informations d'un article. */
void afficher_article(Article article)
{
    printf("%-6d %-30s %-10d %.2f\n",
           article.id, article.nom, article.quantite, article.prix);
}

/* Affiche la liste de tous les articles. */
void afficher_stock(Article articles[], int nombre_articles)
{
    int i;

    if (nombre_articles == 0) {
        printf("Le stock est vide.\n");
        return;
    }

    printf("%-6s %-30s %-10s %s\n",
           "ID", "Nom", "Quantite", "Prix");

    for (i = 0; i < nombre_articles; i++) {
        afficher_article(articles[i]);
    }
}

/* Demande les informations et ajoute un article au stock. */
int ajouter_article(Article articles[], int *nombre_articles)
{
    Article article;

    if (*nombre_articles >= NOMBRE_MAX_ARTICLES) {
        printf("La limite de %d articles est atteinte.\n",
               NOMBRE_MAX_ARTICLES);
        return 1;
    }

    if (lire_ligne("Nom de l'article : ",
                   article.nom, TAILLE_NOM) == 0) {
        return 0;
    }

    if (article.nom[0] == '\0' || strchr(article.nom, ',') != NULL) {
        printf("Le nom ne doit pas être vide ni contenir une virgule.\n");
        return 1;
    }

    article.id = prochain_id(articles, *nombre_articles);
    if (article.id == -1) {
        printf("Impossible de générer un nouvel identifiant.\n");
        return 1;
    }

    if (lire_entier("Quantité : ", &article.quantite) == 0) {
        return 0;
    }

    if (lire_prix("Prix : ", &article.prix) == 0) {
        return 0;
    }

    articles[*nombre_articles] = article;
    *nombre_articles = *nombre_articles + 1;

    if (enregistrer_articles(articles, *nombre_articles) == 1) {
        printf("Article ajouté avec l'identifiant %d.\n", article.id);
    }

    return 1;
}

/* Modifie la quantité d'un article existant. */
int modifier_quantite(Article articles[], int nombre_articles)
{
    int id;
    int nouvelle_quantite;
    int position;

    if (lire_entier("Identifiant de l'article : ", &id) == 0) {
        return 0;
    }

    position = chercher_article(articles, nombre_articles, id);
    if (position == -1) {
        printf("Aucun article avec cet identifiant.\n");
        return 1;
    }

    if (lire_entier("Nouvelle quantité : ", &nouvelle_quantite) == 0) {
        return 0;
    }

    articles[position].quantite = nouvelle_quantite;

    if (enregistrer_articles(articles, nombre_articles) == 1) {
        printf("Quantité mise à jour.\n");
    }

    return 1;
}

/* Supprime un article du tableau et met à jour le fichier. */
int supprimer_article(Article articles[], int *nombre_articles)
{
    int id;
    int position;
    int i;

    if (lire_entier("Identifiant de l'article à supprimer : ", &id) == 0) {
        return 0;
    }

    position = chercher_article(articles, *nombre_articles, id);
    if (position == -1) {
        printf("Aucun article avec cet identifiant.\n");
        return 1;
    }

    for (i = position; i < *nombre_articles - 1; i++) {
        articles[i] = articles[i + 1];
    }

    *nombre_articles = *nombre_articles - 1;

    if (enregistrer_articles(articles, *nombre_articles) == 1) {
        printf("Article supprimé.\n");
    }

    return 1;
}

int main(void)
{
    Article articles[NOMBRE_MAX_ARTICLES];
    int nombre_articles;
    int choix;
    int id;
    int position;

    while (1) {
        printf("\n=== Gestion de stock ===\n");
        printf("1. Ajouter un article\n");
        printf("2. Afficher le stock\n");
        printf("3. Rechercher un article\n");
        printf("4. Modifier une quantité\n");
        printf("5. Supprimer un article\n");
        printf("0. Quitter\n");

        if (lire_entier("Votre choix : ", &choix) == 0) {
            printf("\nFin du programme.\n");
            return 0;
        }

        if (choix == 0) {
            return 0;
        }

        if (charger_articles(articles, &nombre_articles) == 0) {
            return 1;
        }

        switch (choix) {
        case 1:
            if (ajouter_article(articles, &nombre_articles) == 0) {
                return 0;
            }
            break;

        case 2:
            afficher_stock(articles, nombre_articles);
            break;

        case 3:
            if (lire_entier("Identifiant de l'article : ", &id) == 0) {
                return 0;
            }

            position = chercher_article(articles, nombre_articles, id);
            if (position == -1) {
                printf("Aucun article avec cet identifiant.\n");
            } else {
                printf("%-6s %-30s %-10s %s\n",
                       "ID", "Nom", "Quantite", "Prix");
                afficher_article(articles[position]);
            }
            break;

        case 4:
            if (modifier_quantite(articles, nombre_articles) == 0) {
                return 0;
            }
            break;

        case 5:
            if (supprimer_article(articles, &nombre_articles) == 0) {
                return 0;
            }
            break;

        default:
            printf("Choix invalide.\n");
        }
    }
}
