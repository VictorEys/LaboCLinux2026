#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/shm.h>
#include <signal.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <mysql.h>
#include <cerrno>
#include "protocole.h" // contient la cle et la structure d'un message

int idQ;

ARTICLE articles[10];
int nbArticles = 0;

int fdWpipe;
int pidClient;

void requeteACCESBD(MESSAGE *m, MESSAGE* reponse);
void requeteACCESBDSansRep(MESSAGE *m);

void handlerSIGPIPE(int sig);
void handlerSIGALRM(int sig);
void handlerSIGTERM(int sig);

int main(int argc,char* argv[])
{
  // Masquage de SIGINT
  sigset_t mask;
  sigaddset(&mask,SIGINT);
  sigprocmask(SIG_SETMASK,&mask,NULL);

  // Armement des signaux
  // TO DO
  signal(SIGALRM, handlerSIGALRM);
  signal(SIGPIPE, handlerSIGPIPE);
  signal(SIGTERM, handlerSIGTERM);

  // Recuperation de l'identifiant de la file de messages
  fprintf(stderr,"(CADDIE %d) Recuperation de l'id de la file de messages\n",getpid());
  if ((idQ = msgget(CLE,0)) == -1)
  {
    perror("(CADDIE) Erreur de msgget");
    exit(1);
  }


  MESSAGE m;
  MESSAGE reponse;
  
  char requete[200];
  char newUser[20];
  MYSQL_RES  *resultat;
  MYSQL_ROW  Tuple;

  // Récupération descripteur écriture du pipe
  fdWpipe = atoi(argv[1]);

  while(1)
  {
    alarm(10);

    if (msgrcv(idQ,&m,sizeof(MESSAGE)-sizeof(long),getpid(),0) == -1)
    {
      if(errno == EINTR)
        continue;

      perror("(Caddie) Erreur de msgrcv");
      close(fdWpipe);
      exit(1);
    }

    alarm(0);

    switch(m.requete)
    {
      case LOGIN :    // TO DO
                      fprintf(stderr,"(CADDIE %d) Requete LOGIN reçue de %d\n",getpid(),m.expediteur);
                      pidClient = m.expediteur;
                      break;

      case LOGOUT :   // TO DO
                      fprintf(stderr,"(CADDIE %d) Requete LOGOUT reçue de %d\n",getpid(),m.expediteur);

                      m.requete = CANCEL;

                      for(int i=0; i < nbArticles; i++)
                      {
                        m.data1 = articles[i].id;
                        sprintf(m.data2, "%d", articles[i].stock);
                        requeteACCESBDSansRep(&m);
                      }

                      // On vide le panier
                      nbArticles = 0;

                      close(fdWpipe);
                      exit(0);
                      break;

      case CONSULT :  // TO DO
                      fprintf(stderr,"(CADDIE %d) Requete CONSULT reçue de %d\n",getpid(),m.expediteur);

                      requeteACCESBD(&m, &reponse);

                      //retourner les données avec msgsnd direct au client
                      if(reponse.data1 != -1)
                      {
                        reponse.expediteur = getpid();
                        reponse.type = pidClient;
                        while(msgsnd(idQ, &reponse, sizeof(MESSAGE) - sizeof(long), 0) == -1)
                        {
                          if(errno == EINTR)
                          {
                            continue;
                          }

                          perror("Erreur de 'msgsnd' Caddie");
                          close(fdWpipe);
                          exit(1);
                        }
                        kill(pidClient, SIGUSR1);
                      }
                      
                      break;

      case ACHAT :    // TO DO
                      fprintf(stderr,"(CADDIE %d) Requete ACHAT reçue de %d\n",getpid(),m.expediteur);

                      requeteACCESBD(&m, &reponse);

                      if(atoi(reponse.data3) != 0)
                      {
                        articles[nbArticles].id = reponse.data1;
                        strcpy(articles[nbArticles].intitule, reponse.data2);
                        articles[nbArticles].prix = reponse.data5;
                        articles[nbArticles].stock = atoi(reponse.data3);
                        strcpy(articles[nbArticles].image, reponse.data4);

                        nbArticles++;
                      }

                      //retourner les données avec msgsnd direct au client
                      reponse.expediteur = getpid();
                      reponse.type = pidClient;
                      while(msgsnd(idQ, &reponse, sizeof(MESSAGE) - sizeof(long), 0) == -1)
                      {
                        if(errno == EINTR)
                        {
                          continue;
                        }

                        perror("Erreur de 'msgsnd' Caddie");
                        close(fdWpipe);
                        exit(1);
                      }
                      kill(pidClient, SIGUSR1);

                      break;

      case CADDIE :   // TO DO
                      fprintf(stderr,"(CADDIE %d) Requete CADDIE reçue de %d\n",getpid(),m.expediteur);

                      reponse.expediteur = getpid();
                      reponse.type = pidClient;
                      reponse.requete = CADDIE;

                      for(int i = 0; i < nbArticles; i++)
                      {
                        reponse.data1 = articles[i].stock;
                        strcpy(reponse.data2, articles[i].intitule);
                        reponse.data5 = articles[i].prix;

                        while(msgsnd(idQ, &reponse, sizeof(MESSAGE) - sizeof(long), 0) == -1)
                        {
                          if(errno == EINTR)
                          {
                            continue;
                          }

                          perror("Erreur de 'msgsnd' Caddie");
                          close(fdWpipe);
                          exit(1);
                        }
                        kill(pidClient, SIGUSR1);
                      }

                      break;

      case CANCEL :   // TO DO
                    {
                      fprintf(stderr,"(CADDIE %d) Requete CANCEL reçue de %d\n",getpid(),m.expediteur);

                      // on transmet la requete à AccesBD
                      int indice = m.data1;
                      sprintf(m.data2, "%d", articles[indice].stock);
                      m.data1 = articles[indice].id;

                      requeteACCESBDSansRep(&m);

                      // Suppression de l'aricle du panier

                      
                      for(int i = indice; i<nbArticles - 1; i++)
                      {
                        articles[i] = articles[i+1];
                      }
                      
                      nbArticles--;

                      break;
                    }

      case CANCEL_ALL : // TO DO
                      fprintf(stderr,"(CADDIE %d) Requete CANCEL_ALL reçue de %d\n",getpid(),m.expediteur);

                      // On envoie a AccesBD autant de requeres CANCEL qu'il y a d'articles dans le panier
                      m.requete = CANCEL;

                      for(int i=0; i < nbArticles; i++)
                      {
                        m.data1 = articles[i].id;
                        sprintf(m.data2, "%d", articles[i].stock);
                        requeteACCESBDSansRep(&m);
                      }

                      // On vide le panier
                      nbArticles = 0;
                      break;

      case PAYER :    // TO DO
                      fprintf(stderr,"(CADDIE %d) Requete PAYER reçue de %d\n",getpid(),m.expediteur);

                      // On vide le panier
                      nbArticles = 0;
                      break;
    }
  }
}


void requeteACCESBD(MESSAGE *m, MESSAGE* reponse)
{
  m->expediteur = getpid();
  int ret;
  while((ret = write(fdWpipe, m, sizeof(MESSAGE))) == -1)
  {
      if(errno == EINTR)
          continue;

      perror("(CADDIE) Erreur de write");
      close(fdWpipe);
      exit(1);
  }

  if(ret != sizeof(MESSAGE))
  {
      fprintf(stderr, "(CADDIE %d) Ecriture incomplete dans le pipe\n", getpid());
      close(fdWpipe);
      exit(1);
  }



  while(msgrcv(idQ,reponse,sizeof(MESSAGE)-sizeof(long),getpid(),0) == -1)
  {
    if(errno == EINTR)
      continue;

    perror("(Caddie) Erreur de msgrcv");
    close(fdWpipe);
    exit(1);
  }
}


void requeteACCESBDSansRep(MESSAGE *m)
{
  m->expediteur = getpid();
  int ret;
  while((ret = write(fdWpipe, m, sizeof(MESSAGE))) == -1)
  {
      if(errno == EINTR)
          continue;

      perror("(CADDIE) Erreur de write");
      close(fdWpipe);
      exit(1);
  }

  if(ret != sizeof(MESSAGE))
  {
      fprintf(stderr, "(CADDIE %d) Ecriture incomplete dans le pipe\n", getpid());
      close(fdWpipe);
      exit(1);
  }
}



void handlerSIGALRM(int sig)
{
  fprintf(stderr,"(CADDIE %d) Time Out !!!\n",getpid());

  // Annulation du caddie et mise à jour de la BD
  // On envoie a AccesBD autant de requetes CANCEL qu'il y a d'articles dans le panier
  MESSAGE m;
  m.requete = CANCEL;

  for(int i=0; i < nbArticles; i++)
  {
    m.data1 = articles[i].id;
    sprintf(m.data2, "%d", articles[i].stock);
    requeteACCESBDSansRep(&m);
  }

  // Envoi d'un Time Out au client (s'il existe toujours)
  if(kill(pidClient, 0) == 0)
  {
    m.type = pidClient;
    m.requete = TIME_OUT;
    strcpy(m.data2, "");
    while(msgsnd(idQ, &m, sizeof(MESSAGE) - sizeof(long), 0) == -1)
    {
      if(errno == EINTR)
      {
        continue;
      }

      perror("Erreur de 'msgsnd' Caddie");
      close(fdWpipe);
      exit(1);
    }

    kill(pidClient, SIGUSR1);
  }
  exit(0);
}


void handlerSIGPIPE(int sig)
{
  fprintf(stderr, "Erreur : Acces BD plus en écoute sur le pipe\n");
  exit(1);
}

void handlerSIGTERM(int sig)
{
  exit(1);
}