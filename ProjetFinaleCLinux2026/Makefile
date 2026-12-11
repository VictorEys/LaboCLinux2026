.SILENT:
CXX = g++
CXXFLAGS = -Wno-unused-parameter -pipe -g -std=gnu++11 -Wall -W -D_REENTRANT -fPIC
QTFLAGSGERANT = -DQT_DEPRECATED_WARNINGS -DQT_QML_DEBUG -DQT_WIDGETS_LIB -DQT_GUI_LIB -DQT_CORE_LIB -I../Administrateur -I. -isystem /usr/include/qt5 -isystem /usr/include/qt5/QtWidgets -isystem /usr/include/qt5/QtGui -isystem /usr/include/qt5/QtCore -I. -I. -I/usr/lib64/qt5/mkspecs/linux-g++
QTFLAGSCLIENT = -DQT_DEPRECATED_WARNINGS -DQT_QML_DEBUG -DQT_WIDGETS_LIB -DQT_GUI_LIB -DQT_CORE_LIB -I../UNIX_DOSSIER_FINAL -I. -isystem /usr/include/qt5 -isystem /usr/include/qt5/QtWidgets -isystem /usr/include/qt5/QtGui -isystem /usr/include/qt5/QtCore -I. -I. -I/usr/lib64/qt5/mkspecs/linux-g++
QTLIBS = /usr/lib64/libQt5Widgets.so /usr/lib64/libQt5Gui.so /usr/lib64/libQt5Core.so /usr/lib64/libGL.so
MYSQLFLAGS = -I/usr/include/mysql -m64
MYSQLLIBS = -L/usr/lib64/mysql
SYSTEMLIBS = -lpthread -lz -lm -lrt -lssl -lcrypto -ldl

all: Gerant Client Serveur CreationBD Publicite Caddie AccesBD



Gerant: maingerant.o windowgerant.o moc_windowgerant.o
	$(CXX) -Wno-unused-parameter maingerant.o windowgerant.o moc_windowgerant.o -o $@ $(QTLIBS) $(MYSQLLIBS) -lmysqlclient $(SYSTEMLIBS)

maingerant.o: maingerant.cpp windowgerant.h
	$(CXX) $(CXXFLAGS) -c maingerant.cpp -o $@ $(QTFLAGSGERANT) 

windowgerant.o: windowgerant.cpp windowgerant.h
	$(CXX) $(CXXFLAGS) -c windowgerant.cpp -o $@ $(QTFLAGSGERANT) $(MYSQLFLAGS) $(MYSQLLIBS) 

moc_windowgerant.o: moc_windowgerant.cpp windowgerant.h
	$(CXX) $(CXXFLAGS) -c moc_windowgerant.cpp -o $@ $(QTFLAGSGERANT) 




Client: mainclient.o windowclient.o moc_windowclient.o
	$(CXX) mainclient.o windowclient.o moc_windowclient.o -o $@ $(QTLIBS) -lpthread

mainclient.o: mainclient.cpp windowclient.h
	$(CXX) $(CXXFLAGS) -c mainclient.cpp -o $@ $(QTFLAGSCLIENT) 

windowclient.o: windowclient.cpp windowclient.h
	$(CXX) $(CXXFLAGS) -c windowclient.cpp -o $@ $(QTFLAGSCLIENT) 

moc_windowclient.o: moc_windowclient.cpp windowclient.h
	$(CXX) $(CXXFLAGS) -c moc_windowclient.cpp -o $@ $(QTFLAGSCLIENT) 



Serveur: Serveur.cpp FichierUtilisateur.cpp FichierUtilisateur.h protocole.h
	$(CXX) Serveur.cpp FichierUtilisateur.cpp -o $@ $(MYSQLFLAGS) $(MYSQLLIBS) -lmysqlclient 


CreationBD: CreationBD.cpp protocole.h
	$(CXX) CreationBD.cpp -o $@ $(MYSQLFLAGS) $(MYSQLLIBS) $(SYSTEMLIBS) -lmysqlclient


Publicite: Publicite.cpp protocole.h
	$(CXX) Publicite.cpp -o $@


Caddie: Caddie.cpp protocole.h
	$(CXX) Caddie.cpp -o $@ $(MYSQLFLAGS) $(MYSQLLIBS) -lmysqlclient $(SYSTEMLIBS) 


AccesBD: AccesBD.cpp protocole.h
	$(CXX) AccesBD.cpp -o $@ $(MYSQLFLAGS) $(MYSQLLIBS) -lmysqlclient $(SYSTEMLIBS) 


clean:
	rm -f *.o Gerant Client Serveur CreationBD Publicite Caddie AccesBD
