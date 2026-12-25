#include "windowclient.h"
#include "ui_windowclient.h"
#include <QMessageBox>
#include <string>
using namespace std;

#include "protocole.h"

#include <sys/types.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/shm.h>
#include <signal.h>

extern WindowClient *w;

int idQ = -1, idShm;
bool logged;
char* pShm;
ARTICLE articleEnCours;
float totalCaddie = 0.0;

void handlerSIGUSR1(int sig);
void handlerSIGUSR2(int sig);

#define REPERTOIRE_IMAGES "images/"

WindowClient::WindowClient(QWidget *parent) : QMainWindow(parent), ui(new Ui::WindowClient)
{
    ui->setupUi(this);

    // Configuration de la table du panier (ne pas modifer)
    ui->tableWidgetPanier->setColumnCount(3);
    ui->tableWidgetPanier->setRowCount(0);
    QStringList labelsTablePanier;
    labelsTablePanier << "Article" << "Prix à l'unité" << "Quantité";
    ui->tableWidgetPanier->setHorizontalHeaderLabels(labelsTablePanier);
    ui->tableWidgetPanier->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableWidgetPanier->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidgetPanier->horizontalHeader()->setVisible(true);
    ui->tableWidgetPanier->horizontalHeader()->setDefaultSectionSize(160);
    ui->tableWidgetPanier->horizontalHeader()->setStretchLastSection(true);
    ui->tableWidgetPanier->verticalHeader()->setVisible(false);
    ui->tableWidgetPanier->horizontalHeader()->setStyleSheet("background-color: lightyellow");

    
    // Recuperation de l'identifiant de la file de messages
    MESSAGE mConnec;
    fprintf(stderr,"(CLIENT %d) Recuperation de l'id de la file de messages\n",getpid());
    // TO DO
    while(idQ == -1)
    {
        idQ = msgget(CLE, 0);
        fprintf(stderr, "Recherche Serveur...\n");
        sleep(1);
    }
    fprintf(stderr, "Connexion établie.\n");

    

    // Recuperation de l'identifiant de la mémoire partagée
    fprintf(stderr,"(CLIENT %d) Recuperation de l'id de la mémoire partagée\n",getpid());
    // TO DO
    if((idShm = shmget(CLE, sizeof(char) * 52, 0600)) == -1)
    {
        perror("(Publicite) Erreur de shmget");
        exit(1);
    }

    // Attachement à la mémoire partagée
    // TO DO
    if((pShm = (char *)shmat(idShm, NULL, 0)) == (char * ) -1) // a supprimer et remplacer par ce qu'il faut
    {
        perror("(Publicite) Erreur de shmat");
        exit(1);
    }

    // Armement des signaux
    // TO DO
    signal(SIGUSR1, handlerSIGUSR1);
    signal(SIGUSR2, handlerSIGUSR2);


    // Envoi d'une requete de connexion au serveur
    // TO DO

    mConnec.type = 1;
    mConnec.expediteur = getpid();
    mConnec.requete = CONNECT;
    while(msgsnd(idQ, &mConnec, sizeof(MESSAGE)- sizeof(long), 0) == -1)
    {
        if(errno == EINTR)
        {
            perror("Erreur de 'msgsnd' Client. Nouvel tentative...");
        }
        else
        {
            exit(1);
        }
    }
}

WindowClient::~WindowClient()
{
    delete ui;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////////
///// Fonctions utiles : ne pas modifier /////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void WindowClient::setNom(const char* Text)
{
  if (strlen(Text) == 0 )
  {
    ui->lineEditNom->clear();
    return;
  }
  ui->lineEditNom->setText(Text);
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
const char* WindowClient::getNom()
{
  strcpy(nom,ui->lineEditNom->text().toStdString().c_str());
  return nom;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void WindowClient::setMotDePasse(const char* Text)
{
  if (strlen(Text) == 0 )
  {
    ui->lineEditMotDePasse->clear();
    return;
  }
  ui->lineEditMotDePasse->setText(Text);
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
const char* WindowClient::getMotDePasse()
{
  strcpy(motDePasse,ui->lineEditMotDePasse->text().toStdString().c_str());
  return motDePasse;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void WindowClient::setPublicite(const char* Text)
{
  if (strlen(Text) == 0 )
  {
    ui->lineEditPublicite->clear();
    return;
  }
  ui->lineEditPublicite->setText(Text);
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void WindowClient::setImage(const char* image)
{
  // Met à jour l'image
  char cheminComplet[80];
  snprintf(cheminComplet,
           sizeof(cheminComplet),
           "%s%s",
           REPERTOIRE_IMAGES,
           image);

  QLabel *label = new QLabel;
  label->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
  label->setScaledContents(true);

  QPixmap pixmap(cheminComplet);

  if (pixmap.isNull())
    return;

  label->setPixmap(pixmap);
  label->resize(pixmap.size());

  ui->scrollArea->setWidget(label);
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
int WindowClient::isNouveauClientChecked()
{
  if (ui->checkBoxNouveauClient->isChecked()) return 1;
  return 0;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void WindowClient::setArticle(const char* intitule,float prix,int stock,const char* image)
{
  ui->lineEditArticle->setText(intitule);
  if (prix >= 0.0)
  {
    char Prix[20];
    sprintf(Prix,"%.2f",prix);
    ui->lineEditPrixUnitaire->setText(Prix);
  }
  else ui->lineEditPrixUnitaire->clear();
  if (stock >= 0)
  {
    char Stock[20];
    sprintf(Stock,"%d",stock);
    ui->lineEditStock->setText(Stock);
  }
  else ui->lineEditStock->clear();
  setImage(image);
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
int WindowClient::getQuantite()
{
  return ui->spinBoxQuantite->value();
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void WindowClient::setTotal(float total)
{
  if (total >= 0.0)
  {
    char Total[20];
    sprintf(Total,"%.2f",total);
    ui->lineEditTotal->setText(Total);
  }
  else ui->lineEditTotal->clear();
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void WindowClient::loginOK()
{
  ui->pushButtonLogin->setEnabled(false);
  ui->pushButtonLogout->setEnabled(true);
  ui->lineEditNom->setReadOnly(true);
  ui->lineEditMotDePasse->setReadOnly(true);
  ui->checkBoxNouveauClient->setEnabled(false);

  ui->spinBoxQuantite->setEnabled(true);
  ui->pushButtonPrecedent->setEnabled(true);
  ui->pushButtonSuivant->setEnabled(true);
  ui->pushButtonAcheter->setEnabled(true);
  ui->pushButtonSupprimer->setEnabled(true);
  ui->pushButtonViderPanier->setEnabled(true);
  ui->pushButtonPayer->setEnabled(true);
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void WindowClient::logoutOK()
{
  ui->pushButtonLogin->setEnabled(true);
  ui->pushButtonLogout->setEnabled(false);
  ui->lineEditNom->setReadOnly(false);
  ui->lineEditMotDePasse->setReadOnly(false);
  ui->checkBoxNouveauClient->setEnabled(true);

  ui->spinBoxQuantite->setEnabled(false);
  ui->pushButtonPrecedent->setEnabled(false);
  ui->pushButtonSuivant->setEnabled(false);
  ui->pushButtonAcheter->setEnabled(false);
  ui->pushButtonSupprimer->setEnabled(false);
  ui->pushButtonViderPanier->setEnabled(false);
  ui->pushButtonPayer->setEnabled(false);

  setNom("");
  setMotDePasse("");
  ui->checkBoxNouveauClient->setCheckState(Qt::CheckState::Unchecked);

  setArticle("",-1.0,-1,"");

  w->videTablePanier();
  totalCaddie = 0.0;
  w->setTotal(-1.0);
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////////
///// Fonctions utiles Table du panier (ne pas modifier) /////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void WindowClient::ajouteArticleTablePanier(const char* article,float prix,int quantite)
{
    char Prix[20],Quantite[20];

    sprintf(Prix,"%.2f",prix);
    sprintf(Quantite,"%d",quantite);

    // Ajout possible
    int nbLignes = ui->tableWidgetPanier->rowCount();
    nbLignes++;
    ui->tableWidgetPanier->setRowCount(nbLignes);
    ui->tableWidgetPanier->setRowHeight(nbLignes-1,10);

    QTableWidgetItem *item = new QTableWidgetItem;
    item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
    item->setTextAlignment(Qt::AlignCenter);
    item->setText(article);
    ui->tableWidgetPanier->setItem(nbLignes-1,0,item);

    item = new QTableWidgetItem;
    item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
    item->setTextAlignment(Qt::AlignCenter);
    item->setText(Prix);
    ui->tableWidgetPanier->setItem(nbLignes-1,1,item);

    item = new QTableWidgetItem;
    item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
    item->setTextAlignment(Qt::AlignCenter);
    item->setText(Quantite);
    ui->tableWidgetPanier->setItem(nbLignes-1,2,item);
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void WindowClient::videTablePanier()
{
    ui->tableWidgetPanier->setRowCount(0);
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
int WindowClient::getIndiceArticleSelectionne()
{
    QModelIndexList liste = ui->tableWidgetPanier->selectionModel()->selectedRows();
    if (liste.size() == 0) return -1;
    QModelIndex index = liste.at(0);
    int indice = index.row();
    return indice;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////////
///// Fonctions permettant d'afficher des boites de dialogue (ne pas modifier ////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void WindowClient::dialogueMessage(const char* titre,const char* message)
{
   QMessageBox::information(this,titre,message);
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void WindowClient::dialogueErreur(const char* titre,const char* message)
{
   QMessageBox::critical(this,titre,message);
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////// CLIC SUR LA CROIX DE LA FENETRE /////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void WindowClient::closeEvent(QCloseEvent *event)
{
  // TO DO (étape 1)
  // Envoi d'une requete DECONNECT au serveur
    MESSAGE mDeconnec;
    mDeconnec.type = 1;
    mDeconnec.expediteur = getpid();

    if(logged == true)
    {
        mDeconnec.requete = LOGOUT;
        if(msgsnd(idQ, &mDeconnec, sizeof(MESSAGE)-sizeof(long), 0) == -1)
        {
            perror("Erreur de 'msgsnd' Client");
            dialogueErreur("Erreur de communication", "Impossible de communiquer avec le serveur.");
        }
    }
        

    mDeconnec.requete = DECONNECT;
    if(msgsnd(idQ, &mDeconnec, sizeof(MESSAGE)-sizeof(long), 0) == -1)
    {
        perror("Erreur de 'msgsnd' Client");
        dialogueErreur("Erreur de communication", "Impossible de communiquer avec le serveur.");
    }

  // envoi d'un logout si logged

  // Envoi d'une requete de deconnexion au serveur

  exit(0);
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////////
///// Fonctions clics sur les boutons ////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void WindowClient::on_pushButtonLogin_clicked()
{
    // Envoi d'une requete de login au serveur
    // TO DO
    const char* nom, *mDP;
    MESSAGE mLogin;

    nom = getNom();
    if(nom[0] == '\0' || nom[0] == ' ')
    {
        dialogueErreur("Erreur Nom.", "Le nom rentré est invalide !");
        return;
    }

    mDP = getMotDePasse();
    if(mDP[0] == '\0'|| mDP[0] == ' ')
    {
        dialogueErreur("Erreur Mot De Passe.", "Le mot de passe rentré est invalide !");
        return;
    }

    mLogin.type = 1;
    mLogin.expediteur = getpid();
    mLogin.requete = LOGIN;
    mLogin.data1 = isNouveauClientChecked();
    strcpy(mLogin.data2, nom);
    strcpy(mLogin.data3, mDP);


    if(msgsnd(idQ, &mLogin, sizeof(MESSAGE) - sizeof(long), 0) == -1)
    {
        perror("Erreur de 'msgsnd' Client");
        dialogueErreur("Erreur de communication", "Impossible de communiquer avec le serveur.");
        return;
    }
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void WindowClient::on_pushButtonLogout_clicked()
{
    MESSAGE mLogout;
    // Envoi d'une requete CANCEL_ALL au serveur (au cas où le panier n'est pas vide)
    // TO DO

    // Envoi d'une requete de logout au serveur
    // TO DO
    mLogout.type = 1;
    mLogout.expediteur = getpid();
    mLogout.requete = LOGOUT;

    if(msgsnd(idQ, &mLogout, sizeof(MESSAGE) - sizeof(long), 0) == -1)
    {
        perror("Erreur de 'msgsnd' Client");
        dialogueErreur("Erreur de communication", "Impossible de communiquer avec le serveur.");
        return;
    }
    logged = false;
    logoutOK();
    dialogueMessage("Logout", "Vous avez été délogué.");
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void WindowClient::on_pushButtonSuivant_clicked()
{
    // TO DO (étape 3)
    // Envoi d'une requete CONSULT au serveur
    MESSAGE m;
    m.expediteur = getpid();
    m.type = 1;
    m.requete = CONSULT;
    m.data1 = articleEnCours.id + 1;
    if(msgsnd(idQ, &m, sizeof(MESSAGE) - sizeof(long), 0) == -1)
    {
        perror("(Client) Erreur de msgsnd");
        dialogueErreur("Erreur de communication", "Impossible de communiquer avec le serveur.");
        return;
    }
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void WindowClient::on_pushButtonPrecedent_clicked()
{
    // TO DO (étape 3)
    // Envoi d'une requete CONSULT au serveur
    MESSAGE m;
    m.expediteur = getpid();
    m.type = 1;
    m.requete = CONSULT;
    m.data1 = articleEnCours.id - 1;
    if(msgsnd(idQ, &m, sizeof(MESSAGE) - sizeof(long), 0) == -1)
    {
        perror("(Client) Erreur de msgsnd");
        dialogueErreur("Erreur de communication", "Impossible de communiquer avec le serveur.");
        return;
    }
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void WindowClient::on_pushButtonAcheter_clicked()
{
    // TO DO (étape 5)
    // Envoi d'une requete ACHAT au serveur
    MESSAGE m;
    m.type = 1;
    m.expediteur = getpid();
    m.requete = ACHAT;
    m.data1 = articleEnCours.id;
    sprintf(m.data2, "%d", getQuantite());
    if(msgsnd(idQ, &m, sizeof(MESSAGE) - sizeof(long), 0) == -1)
    {
        perror("Erreur de 'msgsnd' Client");
        dialogueErreur("Erreur de communication", "Impossible de communiquer avec le serveur.");
        return;
    }
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void WindowClient::on_pushButtonSupprimer_clicked()
{
    // TO DO (étape 6)
    // Envoi d'une requete CANCEL au serveur
    MESSAGE m;

    int indiceArticle = getIndiceArticleSelectionne();

    if(indiceArticle == -1)
    {
        dialogueErreur("Erreur delete.", "Aucun article n'a été sélectionné pour la suppression.");
    }
    else
    {
        m.type = 1;
        m.requete = CANCEL;
        m.expediteur = getpid();
        m.data1 = indiceArticle;
        if(msgsnd(idQ, &m, sizeof(MESSAGE) - sizeof(long), 0) == -1)
        {
            if(errno == EINTR)
            {
                perror("Erreur de 'msgsnd' Client");
                dialogueErreur("Erreur de communication", "Impossible de communiquer avec le serveur.");
                return;
            }
            exit(1);
        }


        // Mise à jour du caddie
        videTablePanier();
        totalCaddie = 0.0;
        setTotal(-1.0);

        // Envoi requete CADDIE au serveur

        m.requete = CADDIE;
        while(msgsnd(idQ, &m, sizeof(MESSAGE) - sizeof(long), 0) == -1)
        {
            if(errno == EINTR)
            {
                continue;
            }

            perror("Erreur de 'msgsnd' Client");
            dialogueErreur("Erreur fatale de communication", "Impossible de communiquer avec le serveur.");
            exit(1);
        }

    }
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void WindowClient::on_pushButtonViderPanier_clicked()
{
    // TO DO (étape 6)
    // Envoi d'une requete CANCEL_ALL au serveur
    MESSAGE m;

    m.type = 1;
    m.requete = CANCEL_ALL;
    m.expediteur = getpid();
    if(msgsnd(idQ, &m, sizeof(MESSAGE) - sizeof(long), 0) == -1)
    {
        if(errno == EINTR)
        {
            perror("Erreur de 'msgsnd' Client");
            dialogueErreur("Erreur de communication", "Impossible de communiquer avec le serveur.");
            return;
        }
        exit(1);
    }

    // Mise à jour du caddie
    w->videTablePanier();
    totalCaddie = 0.0;
    w->setTotal(-1.0);
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void WindowClient::on_pushButtonPayer_clicked()
{
    // TO DO (étape 7)
    // Envoi d'une requete PAYER au serveur

    char tmp[100];
    sprintf(tmp,"Merci pour votre paiement de %.2f ! Votre commande sera livrée tout prochainement.",totalCaddie);
    dialogueMessage("Payer...",tmp);

    MESSAGE m;

    m.type = 1;
    m.requete = PAYER;
    m.expediteur = getpid();
    if(msgsnd(idQ, &m, sizeof(MESSAGE) - sizeof(long), 0) == -1)
    {
        if(errno == EINTR)
        {
            perror("Erreur de 'msgsnd' Client");
            dialogueErreur("Erreur de communication", "Impossible de communiquer avec le serveur.");
            return;
        }
        exit(1);
    }

    // Mise à jour du caddie
    w->videTablePanier();
    totalCaddie = 0.0;
    w->setTotal(-1.0);

    // Envoi requete CADDIE au serveur
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////////
///// Handlers de signaux ////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////


////////////////////////////////////////////////////////////////////////////////////////////////////////////
void handlerSIGUSR1(int sig)
{
    MESSAGE m, mRequete;
  
    if (msgrcv(idQ,&m,sizeof(MESSAGE)-sizeof(long),getpid(),0) != -1)  // !!! a modifier en temps voulu !!!
    {
      switch(m.requete)
      {
        case LOGIN :
            fprintf(stderr, "SIGUSR1 reçu par le client !\n");
                    if(m.data1 == 0)
                    {
                        w->dialogueErreur("Erreur Login Au Serveur.", m.data4);
                    }
                    else 
                    {
                        if(m.data1 == 1){
                            
                            logged = true;
                            w->loginOK();
                            w->dialogueMessage("Login Validé", m.data4); 

                            mRequete.type = 1;
                            mRequete.expediteur = getpid();
                            mRequete.requete = CONSULT;
                            mRequete.data1 = 1;
                            while(msgsnd(idQ, &mRequete, sizeof(MESSAGE)- sizeof(long), 0) == -1)
                            {
                                if(errno == EINTR)
                                {
                                    perror("Erreur de 'msgsnd' Client. Nouvel tentative...");
                                }
                                else
                                {
                                    exit(1);
                                }
                            }
                        }
                        else
                        {
                            w->dialogueErreur("Erreur Serveur", m.data4);
                            exit(1);

                        }
                    }
                    break;

        case CONSULT : // TO DO (étape 3)
                    articleEnCours.id = m.data1;
                    strcpy(articleEnCours.intitule, m.data2);
                    articleEnCours.prix = m.data5;
                    articleEnCours.stock = atoi(m.data3);
                    strcpy(articleEnCours.image, m.data4);
                    w->setArticle(articleEnCours.intitule, articleEnCours.prix, articleEnCours.stock, articleEnCours.image);

                    break;

        case ACHAT : // TO DO (étape 5)
                    if(atoi(m.data3) != 0)
                    {
                        articleEnCours.stock -= atoi(m.data3);

                        w->setArticle(articleEnCours.intitule, articleEnCours.prix, articleEnCours.stock, articleEnCours.image);

                        char message[150];

                        snprintf(message, sizeof(message), "%s unité(s) de %s achetées avec succès", m.data3, articleEnCours.intitule);
                        w->dialogueMessage("Achat", message);

                        w->videTablePanier();
                        totalCaddie = 0;

                        mRequete.type = 1;
                        mRequete.expediteur = getpid();
                        mRequete.requete = CADDIE;
                        while(msgsnd(idQ, &mRequete, sizeof(MESSAGE)- sizeof(long), 0) == -1)
                        {
                            if(errno == EINTR)
                            {
                                perror("Erreur de 'msgsnd' Client. Nouvel tentative...");
                            }
                            else
                            {
                                exit(1);
                            }
                        }
                    }
                    else
                    {
                        w->dialogueErreur("Achat", "Stock insuffisant !");
                    }

                    break;

         case CADDIE : // TO DO (étape 5)

                    do
                    {
                        if(m.requete == CADDIE)
                        {
                           w->ajouteArticleTablePanier(m.data2, m.data5, m.data1);

                            totalCaddie += (m.data5 * m.data1);
                            w->setTotal(totalCaddie); 
                        }
                        

                    } while(msgrcv(idQ, &m, sizeof(MESSAGE) - sizeof(long), getpid(), IPC_NOWAIT) != -1);

                    if(errno != ENOMSG)
                        perror("(Client) Erreur de msgrcv CADDIE");

                    break;

         case TIME_OUT : // TO DO (étape 6)

                    w->logoutOK();
                    if(strcmp(m.data2, "ErreurCaddie") == 0)
                        w->dialogueErreur("Erreur", "Client déconnecté. Cause : ErreurCaddie");
                    else
                        w->dialogueErreur("Time OUT", "Client déconnecté. Cause : Inactivité");

                    break;

         case BUSY : // TO DO (étape 7)
                    break;

         default :
                    break;
      }
    }
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void handlerSIGUSR2(int sig)
{
    w->setPublicite(pShm);
}