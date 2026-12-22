#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <sys/wait.h>
#include <signal.h>
#include <string.h>
#include <unistd.h>
#include <cerrno>
#include "protocole.h" // contient la cle et la structure d'un message
#include "FichierUtilisateur.h"

int idQ,idShm,idSem;
int fdPipe[2];
TAB_CONNEXIONS *tab;

void afficheTab();
void verifLogin(MESSAGE* mRecu, MESSAGE* mRep);
int isClientConnect(int pidC);

void handlerSIGINT(int sig);
void handlerSIGCHLD(int sig);

int main()
{
  // Armement des signaux
  // TO DO
  signal(SIGINT, handlerSIGINT);
  signal(SIGCHLD, handlerSIGCHLD);

  // Creation des ressources
  // Creation de la file de message
  fprintf(stderr,"(SERVEUR %d) Creation de la file de messages\n",getpid());
  if ((idQ = msgget(CLE,IPC_CREAT | IPC_EXCL | 0600)) == -1)  // CLE definie dans protocole.h
  {
    perror("(SERVEUR) Erreur de msgget");
    exit(1);
  }

  // TO BE CONTINUED

  // Creation du pipe
  // TO DO
  if(pipe(fdPipe) == -1)
  {
    perror("Erreur de pipe");
    exit(1);
  }

  // Initialisation du tableau de connexions
  tab = (TAB_CONNEXIONS*) malloc(sizeof(TAB_CONNEXIONS)); 

  for (int i=0 ; i<6 ; i++)
  {
    tab->connexions[i].pidFenetre = 0;
    strcpy(tab->connexions[i].nom,"");
    tab->connexions[i].pidCaddie = 0;
  }
  tab->pidServeur = getpid();
  tab->pidPublicite = 0;

  afficheTab();

  // Creation de la memoire partagée et du processus Publicite(étape 2)
  // TO DO
  if((idShm = shmget(CLE, sizeof(char) * 52, IPC_CREAT | IPC_EXCL | 0600)) == -1)
  {
    perror("(SERVEUR) Erreur de shmget");
    exit(1);
  }
  if((tab->pidPublicite = fork()) < 0)
  {
    fprintf(stderr, "Erreur lors du fork Publicite");
  }
  else
  {
    if(tab->pidPublicite == 0)
    {
      execl("./Publicite", "Publicite", NULL);
      perror("Erreur execl Publicite");
      exit(1);
    }
  }

  // Creation du processus AccesBD (étape 4)
  // TO DO
  if((tab->pidAccesBD = fork()) < 0)
  {
    perror("Erreur de fork AccesBD");
    exit(1);
  }
  else
  {
    if(tab->pidAccesBD == 0)
    {
      close(fdPipe[1]);
      char descripteur[10];
      sprintf(descripteur, "%d", fdPipe[0]);

      execl("./AccesBD", "AccesBD", descripteur, NULL);
      perror("Erreur execl AccesBD");
      exit(1);
    }
  }
  close(fdPipe[0]);

  MESSAGE m;
  MESSAGE reponse;

  while(1)
  {
  	fprintf(stderr,"(SERVEUR %d) Attente d'une requete...\n",getpid());
    if (msgrcv(idQ,&m,sizeof(MESSAGE)-sizeof(long),1,0) == -1)
    {
      if(errno == EINTR)
        continue;

      perror("(SERVEUR) Erreur de msgrcv");
      msgctl(idQ,IPC_RMID,NULL);
      exit(1);
    }

    switch(m.requete)
    {
      case CONNECT :  // TO DO
                      fprintf(stderr,"(SERVEUR %d) Requete CONNECT reçue de %d\n",getpid(),m.expediteur);

                      for(int i = 0; i<6; i++)
                      {
                        if (tab->connexions[i].pidFenetre == 0)
                        {
                          tab->connexions[i].pidFenetre = m.expediteur;
                          i = 6;
                        }
                      }
                      break;

      case DECONNECT : // TO DO
                      fprintf(stderr,"(SERVEUR %d) Requete DECONNECT reçue de %d\n",getpid(),m.expediteur);

                      for(int i=0; i<6; i++)
                      {
                        if(tab->connexions[i].pidFenetre == m.expediteur)
                        {
                          tab->connexions[i].pidFenetre = 0;
                          break;
                        }
                      }
                      break;
      case LOGIN :    // TO DO
                      fprintf(stderr,"(SERVEUR %d) Requete LOGIN reçue de %d : --%d--%s--%s--\n",getpid(),m.expediteur,m.data1,m.data2,m.data3);
                      
                      verifLogin(&m, &reponse);
                      if(reponse.data1 == 1)
                      {
                        int i;
                        for(i = 0; i < 6; i++)
                        {
                          if(tab->connexions[i].pidFenetre == m.expediteur)
                            break;
                        }

                        if((tab->connexions[i].pidCaddie = fork()) < 0)
                        {
                          perror("Erreur de fork caddie");
                          strcpy(tab->connexions[i].nom, "");
                          reponse.data1 = 0;
                          strcpy(reponse.data4, "Erreur de creation du cadie. Login Echoué!");
                        }
                        else
                        {
                          if(tab->connexions[i].pidCaddie == 0)
                          {
                            char descripteur[10];
                            sprintf(descripteur, "%d", fdPipe[1]);
                            execl("./Caddie", "Caddie", descripteur, NULL);

                            perror("Erreur execl Caddie");
                            exit(1);
                          }
                          else
                          {
                            reponse.type = tab->connexions[i].pidCaddie;
                            reponse.expediteur = m.expediteur;
                            reponse.requete = LOGIN;
                            while(msgsnd(idQ, &reponse, sizeof(MESSAGE) - sizeof(long), 0) == -1)
                            {
                              if(errno == EINTR)
                              {
                                continue;
                              }

                              perror("Erreur de 'msgsnd' Serveur");
                              exit(1);
                            }
                          }
                        }
                      }

                      
                      reponse.type = m.expediteur;
                      reponse.expediteur = getpid();
                      while(msgsnd(idQ, &reponse, sizeof(MESSAGE) - sizeof(long), 0) == -1)
                      {
                        if(errno == EINTR)
                        {
                          continue;
                        }

                        perror("Erreur de 'msgsnd' Serveur");
                        exit(1);
                      }


                      if(kill(m.expediteur, SIGUSR1) == -1)
                      {
                        if(errno == ESRCH)
                        {
                          fprintf(stderr, "Le client %d n'existe plus.", m.expediteur);

                          for (int i = 0; i < 6; i++)
                          {
                            if (tab->connexions[i].pidFenetre == m.expediteur)
                            {
                              tab->connexions[i].pidFenetre = 0;
                              tab->connexions[i].pidCaddie = 0;
                              strcpy(tab->connexions[i].nom, "");
                              break;
                            }
                          }
                        }
                        else
                        {
                          perror("Erreur de kill'SIGUSR1' Serveur->Client !");
                        }
                      }

                      break; 

      case LOGOUT :   // TO DO
                      fprintf(stderr,"(SERVEUR %d) Requete LOGOUT reçue de %d\n",getpid(),m.expediteur);
                      for(int i = 0; i < 6; i++)
                      {
                        if(tab->connexions[i].pidFenetre == m.expediteur)
                        {
                          m.type = tab->connexions[i].pidCaddie;
                          while(msgsnd(idQ, &m, sizeof(MESSAGE)- sizeof(long), 0) == -1)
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

                          strcpy(tab->connexions[i].nom, "");

                          break;
                        }
                      }
                      break;

      case UPDATE_PUB :  // TO DO
                      for(int i = 0; i < 6; i++)
                      {
                        if(tab->connexions[i].pidFenetre != 0)
                        {
                          kill(tab->connexions[i].pidFenetre, SIGUSR2);
                        }
                      }

                      break;

      case CONSULT :  // TO DO
                      fprintf(stderr,"(SERVEUR %d) Requete CONSULT reçue de %d\n",getpid(),m.expediteur);

                      for(int i = 0; i<6; i++)
                      {
                        if(tab->connexions[i].pidFenetre == m.expediteur)
                        {
                          m.type = tab->connexions[i].pidCaddie;
                          while(msgsnd(idQ, &m, sizeof(MESSAGE)- sizeof(long), 0) == -1)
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

                          fprintf(stderr, "(SERVEUR %d) Requete CONSULT envoyé a %d\n", getpid(), m.type);
                          break;
                        }
                      }
                      break;

      case ACHAT :    // TO DO
                      fprintf(stderr,"(SERVEUR %d) Requete ACHAT reçue de %d\n",getpid(),m.expediteur);
                      for(int i = 0; i<6; i++)
                      {
                        if(tab->connexions[i].pidFenetre == m.expediteur)
                        {
                          m.type = tab->connexions[i].pidCaddie;
                          while(msgsnd(idQ, &m, sizeof(MESSAGE)- sizeof(long), 0) == -1)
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

                          fprintf(stderr, "(SERVEUR %d) Requete CONSULT envoyé a %d\n", getpid(), m.type);
                          break;
                        }
                      }
                      break;

      case CADDIE :   // TO DO
                      fprintf(stderr,"(SERVEUR %d) Requete CADDIE reçue de %d\n",getpid(),m.expediteur);
                      break;

      case CANCEL :   // TO DO
                      fprintf(stderr,"(SERVEUR %d) Requete CANCEL reçue de %d\n",getpid(),m.expediteur);
                      break;

      case CANCEL_ALL : // TO DO
                      fprintf(stderr,"(SERVEUR %d) Requete CANCEL_ALL reçue de %d\n",getpid(),m.expediteur);
                      break;

      case PAYER : // TO DO
                      fprintf(stderr,"(SERVEUR %d) Requete PAYER reçue de %d\n",getpid(),m.expediteur);
                      break;

      case NEW_PUB :  // TO DO
                      fprintf(stderr,"(SERVEUR %d) Requete NEW_PUB reçue de %d\n",getpid(),m.expediteur);
                      break;
    }
    afficheTab();
  }
}

void afficheTab()
{
  fprintf(stderr,"Pid Serveur   : %d\n",tab->pidServeur);
  fprintf(stderr,"Pid Publicite : %d\n",tab->pidPublicite);
  fprintf(stderr,"Pid AccesBD   : %d\n",tab->pidAccesBD);
  for (int i=0 ; i<6 ; i++)
    fprintf(stderr,"%6d -%20s- %6d\n",tab->connexions[i].pidFenetre,
                                                      tab->connexions[i].nom,
                                                      tab->connexions[i].pidCaddie);
  fprintf(stderr,"\n");
}


void verifLogin(MESSAGE* m, MESSAGE* reponse){
  if(isClientConnect(m->expediteur) == -1)
  {
    reponse->data1 = 2;
    strcpy(reponse->data4, "Erreur: Serveur saturé !");
  }
  else
  {
    int presence;
    if((presence = estPresent(m->data2)) > 0)
    {
      if(m->data1 == 1)
      {
        reponse->data1 = 0;
        strcpy(reponse->data4, "Erreur: Compte déjà existant !");
      }
      else
      {
        if(verifieMotDePasse(presence, m->data3) != 1)
        {
          reponse->data1 = 0;
          strcpy(reponse->data4, "Erreur: Mot de passe Incorrect !");
        }
        else
        {
          reponse->data1 = 1;
          strcpy(reponse->data4, "Login validé.");

          for(int i = 0; i < 6; i++)
          {
            if(tab->connexions[i].pidFenetre == m->expediteur)
            {
              strcpy(tab->connexions[i].nom, m->data2);
              i = 6;
            }
          }
        }
      }
    }
    else
    {
      if(m->data1 == 1)
      {
        ajouteUtilisateur(m->data2, m->data3);
        reponse->data1 = 1;
        strcpy(reponse->data4, "Client ajouté.");

        for(int i = 0; i < 6; i++)
        {
          if(tab->connexions[i].pidFenetre == m->expediteur)
          {
            strcpy(tab->connexions[i].nom, m->data2);
            i = 6;
          }
        }
      }
      else
      {
        reponse->data1 = 0;
        strcpy(reponse->data4, "Erreur: Compte Inexistant !");
      }
    }
  }
}

int isClientConnect(int pidC){
  for(int i = 0; i < 6; i++)
  {
    if(tab->connexions[i].pidFenetre == pidC)
    return 1;
  }

  return -1;
}


void handlerSIGINT(int)
{
  int pid;
  sigset_t mask;
  sigemptyset(&mask);
  sigaddset(&mask, SIGCHLD);
  sigprocmask(SIG_BLOCK, &mask, NULL);

  for(int i = 0; i<6; i++)
  {
    if(tab->connexions[i].pidCaddie != 0)
    {
      kill(tab->connexions[i].pidCaddie, SIGTERM);
      while((pid = wait(NULL)) == -1)
      {
        if(errno == EINTR)
        {
          continue;
        }

        perror("(handlerSIGINT) Erreur de wait !");
        break;
      }
      fprintf(stderr, "Fermeture Processus caddie %d\n", tab->connexions[i].pidCaddie);
    }
  }
  close(fdPipe[1]);


  while((pid = wait(NULL)) == -1)
  {
    if(errno == EINTR)
    {
      continue;
    }

    perror("(handlerSIGINT) Erreur de wait !");
    break;
  } //att AccesBD


  kill(tab->pidPublicite, SIGTERM);
  while((pid = wait(NULL)) == -1)
  {
    if(errno == EINTR)
    {
      continue;
    }

    perror("(handlerSIGINT) Erreur de wait !");
    break;
  }
  fprintf(stderr,"Fermeture Processus Publicite\n");


  if(shmctl(idShm, IPC_RMID, NULL) == -1)
  {
    perror("Erreur de shmctl 'Arret Serveur'.");
  }



  fprintf(stderr, "Fermeture Serveur.\n");
  if((msgctl(idQ, IPC_RMID, NULL)) == -1)
  {
    perror("Erreur de msgctl 'Arret Serveur'.");
  }

  exit(0);
}


void handlerSIGCHLD(int sig){
  int pid;

  
  while((pid = wait(NULL)) == -1)
  {
    if(errno == EINTR)
    {
      continue;
    }

    perror("(handlerSIGCHLD) Erreur de wait !");
    break;
  }

  if(pid != -1)
  {
    for(int i = 0; i < 6; i++)
    {
      if(tab->connexions[i].pidCaddie == pid)
      {
        tab->connexions[i].pidCaddie = 0;
        printf("Caddie %d a été supprimé.\n", pid);
        i = 6;
      }
    }
  }
}

