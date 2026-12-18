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
#include <cerrno>
#include "protocole.h" // contient la cle et la structure d'un message

int idQ, idShm;
char *pShm;
void handlerSIGUSR1(int sig);
int fd;

int main()
{
  // Armement des signaux
  // TO DO

  // Masquage des signaux
  sigset_t mask;
  sigfillset(&mask);
  sigdelset(&mask,SIGUSR1);
  sigdelset(&mask, SIGINT);
  sigprocmask(SIG_SETMASK,&mask,NULL);

  // Recuperation de l'identifiant de la file de messages
  fprintf(stderr,"(PUBLICITE %d) Recuperation de l'id de la file de messages\n",getpid());
  if ((idQ = msgget(CLE,0)) == -1)
  {
    perror("(PUBLICITE) Erreur de msgget");
    exit(1);
  }

  // Recuperation de l'identifiant de la mémoire partagée
  if((idShm = shmget(CLE, sizeof(char) * 52, 0600)) == -1)
  {
    perror("(Publicite) Erreur de shmget");
    exit(1);
  }

  // Attachement à la mémoire partagée
  if((pShm = (char *)shmat(idShm, NULL, 0)) == (char * ) -1) 
  {
    perror("(Publicite) Erreur de shmat");
    exit(1);
  }


  // Mise en place de la publicité en mémoire partagée
  char pub[51];
  strcpy(pub,"Bienvenue sur le site du Maraicher en ligne !");

  for (int i=0 ; i<=50 ; i++) pShm[i] = ' ';
  pShm[51] = '\0';
  int indDebut = 25 - strlen(pub)/2;
  for (int i=0 ; i<strlen(pub) ; i++) pShm[indDebut + i] = pub[i];

  while(1)
  {
    // Envoi d'une requete UPDATE_PUB au serveur
    MESSAGE mUpPub;
    char tmp;

    mUpPub.type = 1;
    mUpPub.expediteur = getpid();
    mUpPub.requete = UPDATE_PUB;
    while(msgsnd(idQ, &mUpPub, sizeof(MESSAGE) - sizeof(long), 0) == -1)
    {
      if(errno == EINTR)
      {
        perror("(Publicite) Erreur de msgsnd");
      }
      else
      {
        exit(1);
      }
    }

    sleep(1); 

    // Decallage vers la gauche
    tmp = pShm[0];
    for(int i = 1; i <= 50; i++)
    {
      pShm[i - 1] = pShm[i];
    }
    pShm[50] = tmp;
  }
}

void handlerSIGUSR1(int sig)
{
  fprintf(stderr,"(PUBLICITE %d) Nouvelle publicite !\n",getpid());

  // Lecture message NEW_PUB

  // Mise en place de la publicité en mémoire partagée
}
