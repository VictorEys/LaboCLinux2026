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

MYSQL* connexion;

int main(int argc,char* argv[])
{
  // Masquage de SIGINT
  sigset_t mask;
  sigaddset(&mask,SIGINT);
  sigprocmask(SIG_SETMASK,&mask,NULL);

  // Recuperation de l'identifiant de la file de messages
  fprintf(stderr,"(ACCESBD %d) Recuperation de l'id de la file de messages\n",getpid());
  if ((idQ = msgget(CLE,0)) == -1)
  {
    perror("(ACCESBD) Erreur de msgget");
    exit(1);
  }

  // Récupération descripteur lecture du pipe
  int fdRpipe = atoi(argv[1]);

  // Connexion à la base de donnée
  // TO DO
  connexion = mysql_init(NULL);
  if (mysql_real_connect(connexion,"localhost","Student","PassStudent1_","PourStudent",0,0,0) == NULL)
  {
    fprintf(stderr,"(SERVEUR) Erreur de connexion à la base de données...\n");
    exit(1);  
  }

  MESSAGE m;

  while(1)
  {
    // Lecture d'une requete sur le pipe
    // TO DO
    int ret;

    if((ret = read(fdRpipe, &m, sizeof(MESSAGE))) < 0)
    {
      perror("Erreur de Read");
      close(fdRpipe);
      mysql_close(connexion);
      exit(1);
    }
    else
    {
      if(ret == 0)
      {
        close(fdRpipe);
        mysql_close(connexion);
        fprintf(stderr,"(ACCES BD) Fin du pipe\n");
        exit(0);
      }
    }

    switch(m.requete)
    {
      case CONSULT :  // TO DO
                    {
                      fprintf(stderr,"(ACCESBD %d) Requete CONSULT reçue de %d\n",getpid(),m.expediteur);
                      // Acces BD
                      char requeteSQL[250];

                      sprintf(requeteSQL,
                              "SELECT id, intitule, prix, stock, image "
                              "FROM UNIX_FINAL WHERE id = %d", m.data1);

                      if(mysql_query(connexion, requeteSQL) != 0)
                      {
                          fprintf(stderr, "Erreur SQL : %s\n", mysql_error(connexion));
                          close(fdRpipe);
                          mysql_close(connexion);
                          exit(1);
                      }


                      MYSQL_RES *resultat = mysql_store_result(connexion);
                      if(resultat == NULL)
                      {
                          fprintf(stderr, "Erreur mysql_store_result : %s\n", mysql_error(connexion));
                          close(fdRpipe);
                          mysql_close(connexion);
                          exit(1);
                      }

                      MYSQL_ROW ligne = mysql_fetch_row(resultat);

                      // Preparation de la reponse
                      m.type = m.expediteur;
                      m.expediteur = getpid();
                      m.requete = CONSULT;
                      if(ligne == NULL)
                      {
                        m.data1 = -1;
                      }
                      else
                      {
                        m.data1 = atoi(ligne[0]);
                        strcpy(m.data2, ligne[1]);
                        strcpy(m.data3, ligne[3]);
                        strcpy(m.data4, ligne[4]);
                        m.data5 = atof(ligne[2]);
                      }

                      mysql_free_result(resultat);

                      // Envoi de la reponse au bon caddie
                      while(msgsnd(idQ, &m, sizeof(MESSAGE) - sizeof(long), 0) == -1)
                      {
                        if(errno == EINTR)
                        {
                          continue;
                        }

                        perror("Erreur de 'msgsnd' ACCESBD");
                        close(fdRpipe);
                        mysql_close(connexion);
                        exit(1);
                      }

                      break;
                    }

      case ACHAT :    
                    {// TO DO
                      fprintf(stderr,"(ACCESBD %d) Requete ACHAT reçue de %d\n",getpid(),m.expediteur);
                      // Acces BD
                      char requeteSQL[250];
                      sprintf(requeteSQL,
                              "SELECT id, intitule, prix, stock, image "
                              "FROM UNIX_FINAL WHERE id = %d", m.data1);

                      if(mysql_query(connexion, requeteSQL) != 0)
                      {
                        fprintf(stderr, "Erreur SQL : %s\n", mysql_error(connexion));
                        close(fdRpipe);
                        mysql_close(connexion);
                        exit(1);
                      }

                      MYSQL_RES *resultat = mysql_store_result(connexion);
                      if(resultat == NULL)
                      {
                          fprintf(stderr, "Erreur mysql_store_result : %s\n", mysql_error(connexion));
                          close(fdRpipe);
                          mysql_close(connexion);
                          exit(1);
                      }

                      MYSQL_ROW ligne = mysql_fetch_row(resultat);
                      if(ligne == NULL)
                      {
                        fprintf(stderr, "Article Inexistant");
                        strcpy(m.data3, "0");
                        mysql_free_result(resultat);
                      }
                      else
                      {
                        if(atoi(ligne[3]) >= atoi(m.data2))
                        {
                          sprintf(requeteSQL, "UPDATE UNIX_FINAL SET stock = stock - %d WHERE id = %d", atoi(m.data2), m.data1);

                          if(mysql_query(connexion, requeteSQL) != 0)
                          {
                            fprintf(stderr, "(ACCES BD) Erreur UPDATE");
                            mysql_free_result(resultat);
                            close(fdRpipe);
                            mysql_close(connexion);
                            exit(1);
                          }

                          strcpy(m.data3, m.data2);
                        }
                        else
                        {
                          strcpy(m.data3, "0");
                        }

                        strcpy(m.data2, ligne[1]);
                        strcpy(m.data4, ligne[4]);
                        m.data5 = atof(ligne[2]);
                      }
                      mysql_free_result(resultat);

                      // Finalisation et envoi de la reponse

                      m.type = m.expediteur;
                      m.expediteur = getpid();
                      while(msgsnd(idQ, &m, sizeof(MESSAGE) - sizeof(long), 0) == -1)
                      {
                        if(errno == EINTR)
                        {
                          continue;
                        }

                        perror("Erreur de 'msgsnd' ACCESBD");
                        close(fdRpipe);
                        mysql_close(connexion);
                        exit(1);
                      }

                      break;
                    }

      case CANCEL :   
                    {
                      // TO DO
                      fprintf(stderr,"(ACCESBD %d) Requete CANCEL reçue de %d\n",getpid(),m.expediteur);

                      // Acces BD
                      char requeteSQL[250];
                      
                      sprintf(requeteSQL, "UPDATE UNIX_FINAL SET stock = stock + %d WHERE id = %d", atoi(m.data2), m.data1);
                      if(mysql_query(connexion, requeteSQL) != 0)
                      {
                        fprintf(stderr, "(ACCES BD) Erreur UPDATE");
                        close(fdRpipe);
                        mysql_close(connexion);
                        exit(1);
                      }
                      // Mise à jour du stock en BD
                      break;
                    }

    }
  }
}
